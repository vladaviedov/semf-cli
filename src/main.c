#include <stdint.h>
#include <stdlib.h>

#include "fileop.h"
#include "gpgop.h"
#include "util.h"

static bool cmd_sign(const char *fn);
static bool cmd_verify(const char *fn);

int main(int argc, char **argv) {
	if (argc != 2) {
		print_error("not enough arguments");
		return EXIT_FAILURE;
	}

	init_gpg();

	const char *fn = argv[1];
	return cmd_sign(fn) ? EXIT_SUCCESS : EXIT_FAILURE;
}

bool cmd_sign(const char *fn) {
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

bool cmd_verify(const char *filename) {
	// TODO: implement
	return true;
}
