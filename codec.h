#ifndef __CODEC_H__
#define __CODEC_H__

#include <stddef.h>
#include <sys/types.h>

void encode (char* original, char *encoded, int original_len);


ssize_t enc_read (int fd, void* buf, size_t enc_len);

ssize_t dec_write (int out_fd, const void* buf, size_t enc_len);

void decode (char* encoded, char *decoded, int decoded_len);

int encoded_len (int len);

int decoded_len (int len);

#endif

