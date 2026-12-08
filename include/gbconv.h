#ifndef GBCONV_H
#define GBCONV_H

#include <stdlib.h>
#include <stdint.h>

size_t gbconv8(const char *src, size_t srclen, char *dst, size_t dstlen);

/*
 * Return 1 if the byte range is valid UTF-8, 0 otherwise. A NUL byte
 * terminates the input early.
 */
int utf8_is_valid(const char *src, size_t srclen);

/*
 * Convert a UTF-8 string to GBK using the same lookup table as gbconv8().
 * Returns the number of GBK bytes written, or -1 if the input is invalid,
 * contains a character that cannot be represented in GBK, or does not fit
 * in dst.
 */
int utf8_to_gbk(const char *src, size_t srclen, char *dst, size_t dstlen);

#endif
