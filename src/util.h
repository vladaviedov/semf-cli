#pragma once

#include <gpgme.h>

#ifdef __GNUC__
#define unused __attribute__((unused))
#define noreturn __attribute__((noreturn))
#else
#define unused
#define noreturn
#endif

#define print_error_gpg(x) print_error(gpgme_strerror(x))

typedef enum {
  result_ok,
  result_fail,
} result;

void init_gpg(void);

noreturn void print_fatal(const char *format, ...);
void print_error(const char *format, ...);
void print_warning(const char *format, ...);
