/**
 * @file main.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version n/a
 * @date 2026
 * @license GPLv3.0
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "fileop.h"
#include "gpgop.h"
#include "header.h"
#include "util.h"

static bool cmd_sign(const char *fn);
static bool cmd_verify(const char *fn);
static bool cmd_strip(const char *fn);

int main(int argc, char **argv) {
	if (argc != 3) {
		print_error("not enough arguments");
		return EXIT_FAILURE;
	}

	init_gpg();

	const char *cmd = argv[1];
	const char *fn = argv[2];

	// TODO: refactor into table
	if (strcmp(cmd, "sign") == 0) {
		return cmd_sign(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else if (strcmp(cmd, "verify") == 0) {
		return cmd_verify(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else if (strcmp(cmd, "strip") == 0) {
		return cmd_strip(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
	} else {
		print_error("unknown command: %s", cmd);
	}
}

static bool cmd_sign(const char *fn) {
	// Generate signature
	size_t sig_len;
	void *signature = gpg_sign(fn, &sig_len);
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
