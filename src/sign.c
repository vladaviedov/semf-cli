#include "sign.h"

#include <gpgme.h>

#include "util.h"

static const char *gen_signature(const char *filename);

result cmd_sign(const char *filename) {
	const char *signature = gen_signature(filename);
	if (signature == NULL) {
		return result_fail;
	}

	print_warning(signature);
	return result_ok;
}

static const char *gen_signature(const char *filename) {
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	// Setup context
	if ((err = gpgme_new(&ctx))) {
		print_error_gpg(err);
		return NULL;
	}

	if ((err = gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP))) {
		print_error_gpg(err);
		return NULL;
	}

	// Binary mode
	gpgme_set_armor(ctx, 1);

	// Load input data
	gpgme_data_t input;
	if ((err = gpgme_data_new_from_file(&input, filename, 1))) {
		print_error_gpg(err);
		return NULL;
	}

	// Prepare output buffer
	gpgme_data_t output;
	if ((err = gpgme_data_new(&output))) {
		print_error_gpg(err);
		return NULL;
	}

	// Perform signature
	if (gpgme_op_sign(ctx, input, output, GPGME_SIG_MODE_DETACH)) {
		print_error_gpg(err);
		return NULL;
	}

	// Extract signature
	size_t sig_len;
	const char *sig = gpgme_data_release_and_get_mem(output, &sig_len);

	// Cleanup
	gpgme_data_release(input);
	gpgme_release(ctx);

	return sig;
}
