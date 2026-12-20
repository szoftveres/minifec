#ifndef __BLOCK_H__
#define __BLOCK_H__

typedef struct block_s {
    void *buf;
    int bytes;
    struct block_s *next;
} block_t;

extern block_t *block_head;

void read_to_blocks (int in_fd, int blocksize, ssize_t (*reader)(int, void*, size_t));

void emit_from_blocks (int out_fd, ssize_t (*writer)(int, const void*, size_t));


#endif
