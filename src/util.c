#define _POSIX_C_SOURCE 200809L
#include "util.h"

#include <gpgme.h>
#include <locale.h>
#include <stdarg.h>
#include <stdlib.h>

#define CMD_PREFIX "[semf-cli] "

#define FATAL_PREFIX "fatal: "
#define ERROR_PREFIX "error: "
#define WARNING_PREFIX "warn: "

void init_gpgme(void) {
  setlocale(LC_ALL, "");
  // TODO: use
  const char *gpgme_version = gpgme_check_version(NULL);
  gpgme_set_locale(NULL, LC_CTYPE, setlocale(LC_CTYPE, NULL));
  gpgme_set_locale(NULL, LC_MESSAGES, setlocale(LC_MESSAGES, NULL));
}

noreturn void print_fatal(const char *format, ...) {
  va_list args;
  va_start(args, format);

  fprintf(stderr, CMD_PREFIX);
  fprintf(stderr, FATAL_PREFIX);

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  va_end(args);
  exit(1);
}

void print_error(const char *format, ...) {
  va_list args;
  va_start(args, format);

  fprintf(stderr, CMD_PREFIX);
  fprintf(stderr, ERROR_PREFIX);

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  va_end(args);
}

void print_warning(const char *format, ...) {
  va_list args;
  va_start(args, format);

  fprintf(stderr, CMD_PREFIX);
  fprintf(stderr, WARNING_PREFIX);

  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");

  va_end(args);
}
