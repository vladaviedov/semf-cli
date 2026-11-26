/**
 * @file gpgop.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version n/a
 * @date 2026
 * @license GPLv3.0
 * @brief API for GPG operations.
 */
#include "gpgop.h"

#include <stdint.h>
#include <gpgme.h>

#include "util.h"

void *gpg_sign(const char *filename, uint64_t *sig_len) {
	// Setup context & protocol
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	if ((err = gpgme_new(&ctx))) {
		print_error_gpg(err);
		return NULL;
	}
	if ((err = gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP))) {
		print_error_gpg(err);
		return NULL;
	}

	// Binary mode
	gpgme_set_armor(ctx, 0);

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
	if ((err = gpgme_op_sign(ctx, input, output, GPGME_SIG_MODE_DETACH))) {
		print_error_gpg(err);
		return NULL;
	}

	// Extract signature
	char *sig = gpgme_data_release_and_get_mem(output, sig_len);

	// Cleanup
	gpgme_data_release(input);
	gpgme_release(ctx);

	return sig;
}

result gpg_verify(
	const char *filename, const void *signature, uint64_t sig_len) {
	// Setup context
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	if ((err = gpgme_new(&ctx))) {
		print_error_gpg(err);
		return result_fail;
	}

	if ((err = gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP))) {
		print_error_gpg(err);
		return result_fail;
	}

	// Binary mode
	gpgme_set_armor(ctx, 0);

	// Load stripped file
	gpgme_data_t input;
	if ((err = gpgme_data_new_from_file(&input, filename, 1))) {
		print_error_gpg(err);
		return result_fail;
	}

	// Package signature
	gpgme_data_t sig_data;
	if ((err = gpgme_data_new_from_mem(&sig_data, signature, sig_len, 0))) {
		print_error_gpg(err);
		return result_fail;
	}

	// Verify signature
	if ((err = gpgme_op_verify(ctx, sig_data, input, NULL))) {
		print_error_gpg(err);
		return result_fail;
	}

	// Cleanup
	gpgme_data_release(input);
	gpgme_data_release(sig_data);
	gpgme_release(ctx);

	return result_ok;
}
