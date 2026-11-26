#include <stdint.h>
#include <stdlib.h>

#include "fileop.h"
#include "gpgop.h"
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

	// Add to file
	bool res = add_sig_inplace(fn, signature, sig_len);

	// Cleanup
	free(signature);

	return res;
}

static bool cmd_verify(const char *fn) {
	// TODO: implement
	return true;
}

static bool cmd_strip(const char *fn) {
	return true;
}
