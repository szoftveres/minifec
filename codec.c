#include "codec.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>


const uint8_t hamming256[256] = {
	0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
	1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
	1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
	1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
	2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
	3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
	3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
	4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8
};


//int polys[] = {79, 109}; // (7 [133o, 171o])
//#define CONSTRAINT (6)

int polys[] = {5, 7}; // GSM  [3 [5, 7]]
#define CONSTRAINT (2)


#define STATES (1 << CONSTRAINT)


#define CODING_RATE (sizeof(polys)/sizeof(polys[0]))

#define DATA_LEN (64)

#define HAMMING_DIST(a, b) ((int)hamming256[(((a) & ((1 << CODING_RATE) - 1)) ^ ((b) & ((1 << CODING_RATE) - 1)))])


int encode_bit (int bit, int* acc) {
    int out = 0;

    // stepping the bit into the acc
    *acc <<= 1;
    *acc |= (bit) ? 1 : 0;

    for (int k = 0; k != CODING_RATE; k++) {
        for (int kbit = 1; kbit != (1 << (CONSTRAINT + 1)); kbit <<= 1) {
            out ^= (polys[k] & *acc & kbit) ? (1 << k) : 0;
        }
    }
    return out;
}


static int enc_acc;

ssize_t enc_read (int fd, void* buf, size_t enc_len) {

    int eof = 0;
    ssize_t rc = 0;
    int outbit = 0;

    enc_acc = 0; // This is safe to do here since this function reads till EOF, and block will request a block size worth of data

    while (enc_len && !eof) {
        char byte;
        if (read(fd, &byte, 1) <= 0) {
            eof = 1;
            break;
        }

        for (int bit = 0; bit != 8; bit += 1) {
            int outw = encode_bit((byte & (1 << bit)), &enc_acc);

            for (int k = 0; k != CODING_RATE; k++) {
                *((char*)buf) <<= 1;
                *((char*)buf) |= (outw & (1 << k)) ? 1 : 0;
                outbit += 1;
                if (outbit == 8) {
                    outbit = 0;
                    buf += 1;
                    enc_len -= 1;
                    rc += 1;
                }
            }
        }
    }
    while (enc_len) {
        *((char*)buf) = '\0';
        buf += 1;
        enc_len -= 1;
    }
    return rc;
}


typedef struct viterbi_decoder_s {
    struct {
        int cost;
        int newcost;
        int acc;
        char data[DATA_LEN];
    } state[STATES];
} viterbi_decoder_t;


ssize_t dec_write (int out_fd, const void* buf, size_t enc_len) {

    viterbi_decoder_t decoder;

    int inbit = 0;
    int dec_len = decoded_len(enc_len);
    int ncodedbits = (dec_len * CODING_RATE * 8);

    for (int state = 0; state != STATES; state += 1) {
        decoder.state[state].cost = state ? ncodedbits : 0;
    }

    int memcpycnt = 0;

    char bytein = *((char*)buf);
    for (int byte = 0; byte != dec_len; byte += 1) {
        for (int bit = 0; bit != 8; bit += 1) {
            int in = 0;
            for (int k = 0; k != CODING_RATE; k++) {
                in |= (bytein & 0x80) ? (1 << k) : 0;
                bytein <<= 1;
                inbit += 1;
                if (inbit == 8) {
                    inbit = 0;
                    buf += 1;
                    bytein = *((char*)buf);
                }
            }

            for (int state = 0; state != STATES; state += 1) {
                decoder.state[state].newcost = ncodedbits;
            }

            for (int state = 0; state != STATES; state += 1) {

                for (int be = 0; be != 2; be++) {
                    int wrk_acc = state;
                    int out = encode_bit(be, &wrk_acc);
                    int newstate = wrk_acc & (STATES - 1);
                    int cost = decoder.state[state].cost + HAMMING_DIST(in, out);
                    if (cost <= decoder.state[newstate].cost) {
                        memcpy(decoder.state[newstate].data, decoder.state[state].data, DATA_LEN);
                        memcpycnt += 1;
                    }
                    if (cost <= decoder.state[newstate].newcost) {
                        decoder.state[newstate].data[byte] &= ~(1 << bit);
                        decoder.state[newstate].data[byte] |= be ? (1 << bit) : 0;

                        decoder.state[newstate].newcost = cost;
                    }
                }
            }
            for (int state = 0; state != STATES; state += 1) {
                decoder.state[state].cost = decoder.state[state].newcost;
            }

        }
    }

    int minpath_cost = INT_MAX;
    int minpath_i;

    for (int state = 0; state != STATES; state += 1) {
        if (decoder.state[state].cost < minpath_cost) {
            minpath_cost = decoder.state[state].cost;
            minpath_i = state;
        }
    }

    if ((dec_len > 1) && (minpath_cost > (dec_len / 2))) {
        fprintf(stderr, "Decoding ERROR (Viterbi path cost too high)\n");
    }


    write(out_fd, decoder.state[minpath_i].data, dec_len);

    return enc_len;
}




int encoded_len (int len) {
    return (len + 1) * CODING_RATE;
}


int decoded_len (int len) {
    return (len / CODING_RATE) - 0;
}


