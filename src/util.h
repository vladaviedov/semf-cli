#pragma once

#include <gpgme.h>
#include <stdint.h>

#ifdef __GNUC__
#define unused __attribute__((unused))
#define noreturn __attribute__((noreturn))
#else
#define unused
#define noreturn
#endif

#define print_error_gpg(x) print_error(gpgme_strerror(x))

#define max(x, y) ((x > y) ? x : y)
#define min(x, y) ((x < y) ? x : y)

typedef enum {
	result_fail = 0,
	result_ok = 1,
} result;

void init_gpg(void);
uint64_t file_copy_part(
	uint64_t start_idx, uint64_t end_idx, FILE *fp_in, FILE *fp_out);

noreturn void print_fatal(const char *format, ...);
void print_error(const char *format, ...);
void print_warning(const char *format, ...);
