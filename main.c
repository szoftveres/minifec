#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "codec.h"
#include "block.h"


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


int main (int argc, char** argv) {

    signal(SIGINT, intHandler);

    int enc_blk = MAX_BLOCK_SIZE;
    int fdin = 0;
    int fdout = 1;

    int enc = optparse(argc, argv, &enc_blk);

    read_to_blocks(fdin,
                   enc_blk,
                   enc ? &enc_read : &read);

    emit_from_blocks(fdout,
                     enc ? &write : &dec_write);

    return EXIT_SUCCESS;
}



