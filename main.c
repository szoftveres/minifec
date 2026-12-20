#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "codec.h"


#define MAX_BLOCK_SIZE (512)


void print_usage_and_exit (char* bin, int ret) {
    fprintf(stderr, "An error-correcting encoder/decoder tool\n");
    fprintf(stderr, "  usage: %s [-e|-d] [options]\n", bin);
    fprintf(stderr, "    -e          : encode\n");
    fprintf(stderr, "    -d          : decode\n");
    fprintf(stderr, "    [options]\n");
    fprintf(stderr, "    -h          : print this help and exit\n");
    fprintf(stderr, "    -b {block}  : encoded block (even) size (default: %i)\n", MAX_BLOCK_SIZE);
    exit(ret);
}


int optparse (int argc, char** argv, int* enc_blk) {
    int opt;
    int enc = 0;
    int dec = 0;
    while ((opt = getopt(argc, argv, "edhb:")) != -1) {
        switch (opt) {
          case 'h': print_usage_and_exit(argv[0], EXIT_SUCCESS); break;
          case 'e': enc = 1; break; // encode
          case 'd': dec = 1; break; // decode
          case 'b': *enc_blk = atoi(optarg); break; // block size
          default: print_usage_and_exit(argv[0], EXIT_FAILURE); break;
        }
    }
    if (!(enc ^ dec)) { // check if none, or both are selected
        fprintf(stderr, "specify either -d or -e\n");
        print_usage_and_exit(argv[0], EXIT_FAILURE);
    }
    if (*enc_blk % 2) {
        fprintf(stderr, "encoded block size must be even\n");
        print_usage_and_exit(argv[0], EXIT_FAILURE);
    }
    return enc;
}


/*
 * in -> encoder -> blocks -> interleaver -> out
 * in -> interleaver -> blocks -> decoder -> out
 */


void intHandler(int dummy) {
}


void block_rw (int in_fd, int out_fd, int blocksize,
               ssize_t (*reader)(int, void*, size_t),
               ssize_t (*writer)(int, const void*, size_t)) {

    int eof = 0;
    int bytes;
    char* buf = (char*)malloc(blocksize);
    if (!buf) {
        fprintf(stderr, "malloc failure\n"); exit(EXIT_FAILURE);
    }

    while (!eof) {
        bytes = 0;
        buf = malloc(blocksize);
        if (!buf) {
            fprintf(stderr, "malloc failure\n"); exit(EXIT_FAILURE);
        }

        int remaining_bytes = blocksize;
        char* bp = buf;
        int inbytes = 0;
        while (remaining_bytes) {
            int ib = reader(in_fd, bp, remaining_bytes);
            if (ib <= 0) {eof = 1; break;} // EoF or error, bail
            inbytes += ib;
            bp += ib;
            remaining_bytes -= ib;
        }
        bytes = inbytes;
        //fprintf(stderr, "in:%d\n", block->bytes);

        bp = buf;
        remaining_bytes = bytes;
        while (remaining_bytes) {
            int ob = writer(out_fd, bp, remaining_bytes);
            if (ob <= 0) {eof = 1; break;} // EoF or error, bail
            bp += ob;
            remaining_bytes -= ob;
        }
    }

    free(buf);

    return;
}


int main (int argc, char** argv) {

    signal(SIGINT, intHandler);

    int enc_blk = MAX_BLOCK_SIZE;
    int fdin = 0;
    int fdout = 1;

    int enc = optparse(argc, argv, &enc_blk);

    block_rw(fdin, fdout, enc_blk,
             enc ? &enc_read : &read,
             enc ? &write : &dec_write);

    return EXIT_SUCCESS;
}



