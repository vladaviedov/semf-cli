/**
 * @file util.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief Utility functions.
 */
#define _POSIX_C_SOURCE 200809L
#include "util.h"

#include <assert.h>
#include <gpgme.h>
#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define CMD_PREFIX "[semf-cli] "

#define FATAL_PREFIX "fatal: "
#define ERROR_PREFIX "error: "
#define WARNING_PREFIX "warn: "
#define INFO_PREFIX "info: "

#define COPY_BUF_SIZE (64L * 1024L)

void init_gpg(void) {
	setlocale(LC_ALL, "");
	// TODO: use
	const char *gpgme_version = gpgme_check_version(NULL);
	gpgme_set_locale(NULL, LC_CTYPE, setlocale(LC_CTYPE, NULL));
	gpgme_set_locale(NULL, LC_MESSAGES, setlocale(LC_MESSAGES, NULL));
}

uint64_t file_copy_part(
	uint64_t start_idx, uint64_t end_idx, FILE *fp_in, FILE *fp_out) {
	assert(end_idx > start_idx);
	uint64_t to_copy = end_idx - start_idx;
	uint64_t copied = 0;

	fseek(fp_in, start_idx, SEEK_SET);
	char copy_buf[COPY_BUF_SIZE];
	while (to_copy != 0) {
		uint64_t copy_now = min(to_copy, COPY_BUF_SIZE);
		uint64_t read_now = fread(copy_buf, sizeof(char), copy_now, fp_in);
		uint64_t copied_now = fwrite(copy_buf, sizeof(char), read_now, fp_out);

		copied += copied_now;
		if (copied_now != copy_now) {
			return copied;
		}

		to_copy -= copied_now;
	}

	return copied;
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

void print_info(const char *format, ...) {
	va_list args;
	va_start(args, format);

	fprintf(stderr, CMD_PREFIX);
	fprintf(stderr, INFO_PREFIX);

	vfprintf(stderr, format, args);
	fprintf(stderr, "\n");

	va_end(args);
}
