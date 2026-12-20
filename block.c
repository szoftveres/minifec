#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "block.h"


block_t *block_head;


void read_to_blocks (int in_fd, int blocksize, ssize_t (*reader)(int, void*, size_t)) {
    block_head = NULL;
    int eof = 0;

    block_t **bp = &block_head;

    while (!eof) {
        block_t *block = (block_t*)malloc(sizeof(block_t));
        if (!block) {
            fprintf(stderr, "malloc failure\n"); exit(EXIT_FAILURE);
        }
        block->bytes = 0;
        block->next = NULL;
        block->buf = malloc(blocksize);
        if (!block->buf) {
            fprintf(stderr, "malloc failure\n"); exit(EXIT_FAILURE);
        }

        int remaining_bytes = blocksize;
        int inbytes = 0;
        void *buf = block->buf;
        while (remaining_bytes) {
            int ib = reader(in_fd, buf, remaining_bytes);
            if (ib <= 0) {eof = 1; break;} // EoF or error, bail
            inbytes += ib;
            buf += ib;
            remaining_bytes -= ib;
        }
        block->bytes = inbytes;
        //fprintf(stderr, "in:%d\n", block->bytes);

        *bp = block;
        bp = &(block->next);
    }
    return;
}


void emit_from_blocks (int out_fd, ssize_t (*writer)(int, const void*, size_t)) {

    int eof = 0;

    block_t *block = block_head;

    while (block && !eof) {
        int remaining_bytes = block->bytes;
        void *buf = block->buf;
        while (remaining_bytes) {
            int ob = writer(out_fd, buf, remaining_bytes);
            if (ob <= 0) {eof = 1; break;} // EoF or error, bail
            buf += ob;
            remaining_bytes -= ob;
        }
        block = block->next;
    }

    return;
}

