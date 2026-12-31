#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifndef BINMARK_H
#define BINMARK_H

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*binmark_read_cb)(void* data);

/** Write a single byte. Like fputc(), it should return a negative number if it fails,
    which stops the conversion */
typedef int (*binmark_write_cb)(int c, void* data);

/* All of these functions return the number of bytes written, or -1 if there was an error */

/** Convert binmark to binary using callbacks for reading and writing */
int binmark_cb_to_cb(void* input, void* output, binmark_read_cb read_cb, binmark_write_cb write_cb);

/** Convert binmark to binary using streams for input and output */
int binmark_stream_to_stream(FILE* input, FILE* output);

/** Convert binmark to binary using a filename for input and callback for output */
int binmark_filename_to_cb(const char* filename, void* output, binmark_write_cb write_cb);

/** Convert binmark to binary using a filename for input and stream for output */
int binmark_filename_to_stream(const char* filename, FILE* output);

/** Convert binmark to binary using a filename for input and buffer for output */
int binmark_filename_to_buffer(const char* filename, uint8_t *buffer, size_t buffer_len);

#ifdef __cplusplus
}
#endif

#endif
