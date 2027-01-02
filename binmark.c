/*

  binmark: a markup language and tool for describing binary files

  Copyright 2016 Nicholas Humfrey

*/

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>

#include "binmark.h"

/* No readahead character stored; can't use 0 (valid NUL) or -1 (EOF) */
#define NO_READAHEAD  (-2)


static int ascii_to_hex(char c)
{
    c |= 0x20;

    if (c >= '0' && c <= '9') {
        return c - '0';
    } else if (c >= 'a' && c <= 'f') {
        return (c - 'a') + 10;
    } else {
        return -1;
    }
}

/* Based on: https://en.wikipedia.org/wiki/Escape_sequences_in_C */
static int escape_to_hex(int c)
{
    switch(c) {
        case 'a':  return 0x07;
        case 'b':  return 0x08;
        case 'f':  return 0x0C;
        case 'n':  return 0x0A;
        case 'r':  return 0x0D;
        case 't':  return 0x09;
        case 'v':  return 0x0B;
        case '\\': return 0x5C;
        case '\'': return 0x27;
        case '"':  return 0x22;
        case '?':  return 0x3F;
        default:
            return -1;
    }
}

static int is_octal_digit(int c)
{
    return c >= '0' && c <= '7';
}

/* Get the next character, using the stored readahead character if there is one */
static int read_char(void* input, binmark_read_cb read_cb, int *readahead)
{
    if (*readahead != NO_READAHEAD) {
        int chr = *readahead;
        *readahead = NO_READAHEAD;
        return chr;
    } else {
        return read_cb(input);
    }
}

/* Parse an escape sequence, starting with the character after the backslash.
   Returns the byte value, or -1 if it is invalid */
static int parse_escape(int chr, void* input, binmark_read_cb read_cb, int *readahead)
{
    int num, digits;

    if (chr == EOF) {
        fprintf(stderr, "Error: missing character after escape\n");
        return -1;
    }

    if (!is_octal_digit(chr)) {
        num = escape_to_hex(chr);
        if (num < 0) {
            fprintf(stderr, "Error: invalid escape sequence '%c'\n", chr);
        }
        return num;
    }

    /* Between one and three octal digits */
    num = chr - '0';
    for (digits = 1; digits < 3; digits++) {
        int chr2 = read_char(input, read_cb, readahead);
        if (!is_octal_digit(chr2)) {
            /* Store the extra character for later */
            *readahead = chr2;
            break;
        }
        num = (num << 3) + (chr2 - '0');
    }

    if (num > 0xFF) {
        fprintf(stderr, "Error: octal escape sequence is greater than 255: \\%o\n", num);
        return -1;
    }

    return num;
}

/* Parse the eight digits of a binary byte, starting with the character after the percent sign.
   Returns the byte value, or -1 if it is invalid */
static int parse_binary(void* input, binmark_read_cb read_cb, int *readahead)
{
    int num = 0, digits = 0;

    int chr = read_cb(input);
    while (chr == '0' || chr == '1') {
        digits++;
        if (digits > 8) {
            fprintf(stderr, "Error: binary byte has more than eight digits\n");
            return -1;
        }

        num = (num << 1) + (chr - '0');
        chr = read_cb(input);
    }

    if (digits < 8) {
        if (isdigit(chr)) {
            fprintf(stderr, "Error: got non-binary digit in binary byte: '%c'\n", chr);
        } else {
            fprintf(stderr, "Error: binary byte has fewer than eight digits\n");
        }
        return -1;
    }

    /* Store the extra character for later */
    *readahead = chr;

    return num;
}

/* Parse an 8-bit decimal integer, starting with the character after the dot.
   Returns the byte value, or -1 if it is invalid */
static int parse_integer(void* input, binmark_read_cb read_cb, int *readahead)
{
    int sign = 1, num = 0;

    int chr = read_cb(input);
    if (chr == '-') {
        sign = -1;
        chr = read_cb(input);
    }

    if (!isdigit(chr)) {
        fprintf(stderr, "Error: invalid integer: %s\n", sign < 0 ? "-" : "");
        return -1;
    }

    while (isdigit(chr)) {
        num = (num * 10) + (sign * (chr - '0'));

        /* Check after every digit, so that a long integer can't overflow */
        if (num < -128 || num > 255) {
            fprintf(stderr, "Error: integer out of range: %d\n", num);
            return -1;
        }

        chr = read_cb(input);
    }

    /* Store the extra character for later */
    *readahead = chr;

    /* Negative numbers are stored as two's complement */
    return num & 0xFF;
}

int binmark_cb_to_cb(void* input, void* output, binmark_read_cb read_cb, binmark_write_cb write_cb)
{
    size_t count = 0;
    int readahead = NO_READAHEAD;

    while (1) {
        int chr = read_char(input, read_cb, &readahead);

        if (chr == EOF) {
            break;

        } else if (isspace(chr) || chr == ':' || chr == '-') {
            /* Ignore */
            continue;

        } else if (chr == '#') {
            /* Ignore the rest of the line */
            while (1) {
                int chr2 = read_cb(input);
                if (chr2 == EOF || chr2 == '\n' || chr2 == '\r')
                    break;
            }

        } else if (isxdigit(chr)) {
            int chr2 = read_cb(input);
            if (chr2 == EOF) {
                fprintf(stderr, "Error: unexpected end of input after hex digit\n");
                return -1;
            } else if (!isxdigit(chr2)) {
                fprintf(stderr, "Error: got non-hex digit after hex digit: '%c'\n", chr2);
                return -1;
            }

            if (write_cb((ascii_to_hex(chr) << 4) + ascii_to_hex(chr2), output) < 0) {
                return -1;
            }
            count++;

        } else if (chr == '%') {
            /* Binary byte */
            int num = parse_binary(input, read_cb, &readahead);
            if (num < 0) {
                return -1;
            }

            if (write_cb(num, output) < 0) {
                return -1;
            }
            count++;

        } else if (chr == '.') {
            /* 8-bit Integer */
            int num = parse_integer(input, read_cb, &readahead);
            if (num < 0) {
                return -1;
            }

            if (write_cb(num, output) < 0) {
                return -1;
            }
            count++;

        } else if (chr == '"') {
            while (1) {
                int chr2 = read_char(input, read_cb, &readahead);
                if (chr2 == EOF) {
                    fprintf(stderr, "Error: string is missing a closing quote\n");
                    return -1;
                } else if (chr2 == '"') {
                    break;
                } else if (chr2 == '\\') {
                    int chr3 = read_cb(input);
                    int escaped = parse_escape(chr3, input, read_cb, &readahead);
                    if (escaped < 0) {
                        return -1;
                    } else {
                        if (write_cb(escaped, output) < 0) {
                            return -1;
                        }
                        count++;
                    }
                } else if (chr2 > 0x7F) {
                    fprintf(stderr, "Error: non-ASCII character in string: 0x%2.2x\n", chr2);
                    return -1;
                } else {
                    if (write_cb(chr2, output) < 0) {
                        return -1;
                    }
                    count++;
                }
            }

        } else if (chr == '\\') {
            int chr2 = read_cb(input);
            int escaped = parse_escape(chr2, input, read_cb, &readahead);
            if (escaped < 0) {
                return -1;
            } else {
                if (write_cb(escaped, output) < 0) {
                    return -1;
                }
                count++;
            }

        } else {
            fprintf(stderr, "Error: unrecognised character in input: '%c'\n", chr);
            return -1;
        }
    }

    return count;
}

int binmark_stream_to_stream(FILE* input, FILE* output)
{
    /* Explicit cast to avoid compiler warning */
    binmark_read_cb read_cb = (binmark_read_cb)fgetc;
    binmark_write_cb write_cb = (binmark_write_cb)fputc;

    return binmark_cb_to_cb(input, output, read_cb, write_cb);
}

int binmark_filename_to_cb(const char* filename, void* output, binmark_write_cb write_cb)
{
    /* Explicit cast to avoid compiler warning */
    binmark_read_cb read_cb = (binmark_read_cb)fgetc;
    FILE *input = NULL;
    int len = 0;

    input = fopen(filename, "rb");
    if (!input) {
        perror("Failed to open input file");
        return -1;
    }

    len = binmark_cb_to_cb(input, output, read_cb, write_cb);

    /* fgetc() returns EOF for read errors too, for example if it is a directory */
    if (ferror(input)) {
        perror("Failed to read input file");
        len = -1;
    }

    fclose(input);
    return len;
}

int binmark_filename_to_stream(const char* filename, FILE* output)
{
    binmark_write_cb write_cb = (binmark_write_cb)fputc;

    return binmark_filename_to_cb(filename, output, write_cb);
}

struct buffer_write_struct {
    uint8_t *buffer;
    size_t buffer_used;
    size_t buffer_len;
    int overflow;
};

static int write_buffer_cb(int c, void* data)
{
    struct buffer_write_struct *bws = (struct buffer_write_struct*)data;

    if (bws->buffer_used < bws->buffer_len) {
        bws->buffer[bws->buffer_used] = c;
        bws->buffer_used++;
        return c;
    } else {
        /* Buffer isn't big enough */
        bws->overflow = 1;
        return -1;
    }
}

int binmark_filename_to_buffer(const char* filename, uint8_t *buffer, size_t buffer_len)
{
    struct buffer_write_struct bws = {NULL, 0, 0, 0};
    int len = 0;

    bws.buffer = buffer;
    bws.buffer_len = buffer_len;

    len = binmark_filename_to_cb(filename, &bws, write_buffer_cb);

    if (bws.overflow) {
        fprintf(stderr, "Error: output is too big for the buffer\n");
    }

    return len;
}


#ifdef BINMARK_TOOL

enum {
    MODE_BINARY,
    MODE_C,
    MODE_HEXSTREAM
};

static int write_hex(int c, void* output)
{
    int result = fprintf(output, "%2.2x", (uint8_t)c);
    if (result < 0) {
        return result;
    } else {
        return c;
    }
}

struct c_write_struct {
    FILE *output;
    size_t count;
};

/* Write a single byte of a C array, starting a new line every 8 bytes */
static int write_c(int c, void* data)
{
    struct c_write_struct *cws = (struct c_write_struct*)data;
    const char *separator;
    int result;

    if (cws->count == 0) {
        separator = "uint8_t buffer[] = {\n    ";
    } else if (cws->count % 8 == 0) {
        separator = ",\n    ";
    } else {
        separator = ", ";
    }

    result = fprintf(cws->output, "%s0x%2.2x", separator, (uint8_t)c);
    cws->count++;

    return result < 0 ? result : c;
}

static int filename_to_c(const char* filename, FILE* output)
{
    struct c_write_struct cws = {NULL, 0};
    int len = 0;

    cws.output = output;

    len = binmark_filename_to_cb(filename, &cws, write_c);
    if (len < 0) return len;

    if (cws.count == 0) {
        fprintf(output, "uint8_t buffer[] = {};\n");
    } else {
        fprintf(output, "\n};\n");
    }

    return len;
}

static void usage(void)
{
    fprintf(stderr, "Usage: binmark [options] file\n");
    fprintf(stderr, "Options\n");
    fprintf(stderr, "  -b  Binary output format (default)\n");
    fprintf(stderr, "  -c  C data structure format\n");
    fprintf(stderr, "  -x  Hexadecimal text stream\n");
    exit(-1);
}

int main(int argc, char **argv)
{
    int opt, mode = 0;
    int len = 0;

    /* Parse Switches */
    while ((opt = getopt(argc, argv, "bcx")) != -1) {
        switch (opt) {
        case 'b':
            mode = MODE_BINARY;
            break;
        case 'c':
            mode = MODE_C;
            break;
        case 'x':
            mode = MODE_HEXSTREAM;
            break;
        default:
            usage();
            break;
        }
    }

    argc -= optind;
    argv += optind;

    if (argc < 1) {
        fprintf(stderr, "No filename given\n");
        usage();
    } else if (argc > 1) {
        fprintf(stderr, "Only one filename can be given\n");
        usage();
    }

    if (mode == MODE_BINARY) {
        len = binmark_filename_to_stream(argv[0], stdout);

    } else if (mode == MODE_HEXSTREAM) {
        len = binmark_filename_to_cb(argv[0], stdout, write_hex);

    } else if (mode == MODE_C) {
        len = filename_to_c(argv[0], stdout);
    }

    /* Output is buffered, so some write errors only happen when it is flushed */
    if (fflush(stdout) != 0 || ferror(stdout)) {
        perror("Failed to write output");
        return EXIT_FAILURE;
    }

    if (len < 0) {
        return EXIT_FAILURE;
    }

    return 0;
}

#endif
