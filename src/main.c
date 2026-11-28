/**
 * @file main.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "fileop.h"
#include "gpgop.h"
#include "header.h"
#include "util.h"

static bool cmd_sign(const char *fn, const char *key);
static bool cmd_verify(const char *fn);
static bool cmd_strip(const char *fn);
static void print_help(void);
static void print_version(void);

int main(int argc, char **argv) {
	char *key = NULL;
	char opt;
	while ((opt = getopt(argc, argv, "hvk:")) != -1) {
		switch (opt) {
		case 'h':
			print_help();
			return EXIT_SUCCESS;
		case 'v':
			print_version();
			return EXIT_SUCCESS;
		case 'k':
			key = optarg;
			break;
		case '?':
			print_error("invalid argument");
			return EXIT_FAILURE;
		default:
			break;
		}
	}

	uint32_t arg_count = argc - optind;
	if (arg_count != 2) {
		print_error("not enough arguments");
		return EXIT_FAILURE;
	}

	const char *cmd = argv[optind];
	const char *fn = argv[optind + 1];

	init_gpg();

	// TODO: refactor into table
	if (strcmp(cmd, "sign") == 0) {
		return cmd_sign(fn, key) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else if (strcmp(cmd, "verify") == 0) {
		return cmd_verify(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else if (strcmp(cmd, "strip") == 0) {
		return cmd_strip(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else {
		print_error("unknown command: %s", cmd);
	}
}

static bool cmd_sign(const char *fn, const char *key) {
	// Generate signature
	size_t sig_len;
	void *signature = gpg_sign(fn, key, &sig_len);
	if (signature == NULL) {
		print_error("failed to generate signature");
		return false;
	}

	// Attach header
	attach_header(&signature, &sig_len, SEMF_V1);

	// Add to file
	bool res = add_sig_inplace(fn, signature, sig_len);

	// Cleanup
	free(signature);

	return res;
}

static bool cmd_verify(const char *fn) {
	// Prefix adds 2 (.~), nullterm adds 1
	char *strip_fn = malloc(strlen(fn) + 3);
	snprintf(strip_fn, strlen(fn) + 3, "~.%s", fn);

	// Break apart signed file
	void *signature;
	uint64_t sig_len;
	sig_extract_res res
		= remove_sig_newfile(fn, strip_fn, &signature, &sig_len);

	switch (res) {
	case SER_ERR:
		print_error("failed to extract signature");
		free(strip_fn);
		return false;
	case SER_EMPTY:
		print_error("file does not contain a signature");
		free(strip_fn);
		return true;
	case SER_OK:
		break;
	}

	// Separate header
	void *header;
	semf_version header_ver = detach_header(&signature, &sig_len, &header);
	if (header_ver == SEMF_IDK) {
		return false;
	}

	// Verify file
	if (!gpg_verify(strip_fn, signature, sig_len)) {
		return false;
	}
	print_header(header_ver, header);

	free(signature);
	free(header);
	remove(strip_fn);
	free(strip_fn);

	return true;
}

static bool cmd_strip(const char *fn) {
	// Strip signature
	void *signature;
	uint64_t sig_len;
	sig_extract_res res = remove_sig_inplace(fn, &signature, &sig_len);

	switch (res) {
	case SER_ERR:
		print_error("failed to extract signature");
		return false;
	case SER_EMPTY:
		print_warning("no signature found");
		break;
	case SER_OK:
		free(signature);
		print_warning("signature removed");
		break;
	}

	return true;
}

static void print_help(void) {
	printf("Usage: semf-cli [options] <command> <file>\n");
	printf("\n");
	printf("Commands:\n");
	printf("%10s - %s\n", "sign", "sign media file");
	printf("%10s - %s\n", "verify", "verify media file signature");
	printf("%10s - %s\n", "strip", "remove media file signature");
	printf("\n");
	printf("Options:\n");
	// printf("%15s - %s\n", "--help, -h", "show usage information");
	// printf("%15s - %s\n", "--version, -v", "show program version");
	printf("%5s - %s\n", "-h", "show usage information");
	printf("%5s - %s\n", "-v", "show program version");
	printf("%5s - %s\n", "-k", "select signing key (only effective for sign)");
}

static void print_version(void) {
	printf("semf-cli version %s\n", SEMF_CLI_VERSION);
}
