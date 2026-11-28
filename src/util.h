/**
 * @file util.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief Utility functions.
 */
#pragma once

#include <gpgme.h>
#include <stdint.h>

#ifdef __GNUC__
#define unused __attribute__((unused))
#define noreturn __attribute__((noreturn))
#else
#define unused
#define noreturn
#endif // __GNUC__

#ifndef SEMF_CLI_VERSION
#define SEMF_CLI_VERSION "0.1.0"
#endif // SEMF_CLI_VERSION

#define print_error_gpg(x) print_error(gpgme_strerror(x))

#define max(x, y) ((x > y) ? x : y)
#define min(x, y) ((x < y) ? x : y)

void init_gpg(void);
uint64_t file_copy_part(
	uint64_t start_idx, uint64_t end_idx, FILE *fp_in, FILE *fp_out);

noreturn void print_fatal(const char *format, ...);
void print_error(const char *format, ...);
void print_warning(const char *format, ...);
void print_info(const char *format, ...);
