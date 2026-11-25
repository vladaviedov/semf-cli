#pragma once

#ifdef __GNUC__
#define unused __attribute__((unused))
#define noreturn __attribute__((noreturn))
#else
#define unused
#define noreturn
#endif

typedef enum {
  result_ok,
  result_fail,
} result;

void init_gpgme(void);
noreturn void print_fatal(const char *format, ...);
void print_error(const char *format, ...);
void print_warning(const char *format, ...);
