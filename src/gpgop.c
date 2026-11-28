/**
 * @file gpgop.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief API for GPG operations.
 */
#include "gpgop.h"

#include <gpg-error.h>
#include <gpgme.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "util.h"

void *gpg_sign(const char *fn, const char *key, uint64_t *sig_len) {
	void *sig = NULL;

	// Setup context & protocol
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	if ((err = gpgme_new(&ctx))) {
		print_error_gpg(err);
		return NULL;
	}
	if ((err = gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP))) {
		print_error_gpg(err);
		goto cleanup1;
	}

	// Find key if needed
	if (key != NULL) {
		gpgme_key_t key_obj;
		if ((err = gpgme_get_key(ctx, key, &key_obj, 0))) {
			print_error_gpg(err);
			goto cleanup1;
		}

		if ((err = gpgme_signers_add(ctx, key_obj))) {
			print_error_gpg(err);
			goto cleanup1;
		}

		gpgme_key_release(key_obj);
	}

	// Load input data
	gpgme_data_t input;
	if ((err = gpgme_data_new_from_file(&input, fn, 1))) {
		print_error_gpg(err);
		goto cleanup1;
	}

	// Binary mode
	gpgme_set_armor(ctx, 0);

	// Prepare output buffer
	gpgme_data_t output;
	if ((err = gpgme_data_new(&output))) {
		print_error_gpg(err);
		goto cleanup2;
	}

	// Perform signature
	if ((err = gpgme_op_sign(ctx, input, output, GPGME_SIG_MODE_DETACH))) {
		print_error_gpg(err);
		goto cleanup2;
	}

	// Extract signature
	sig = gpgme_data_release_and_get_mem(output, sig_len);

cleanup2:
	gpgme_data_release(input);
cleanup1:
	gpgme_release(ctx);

	return sig;
}

bool gpg_verify(const char *fn, const void *signature, uint64_t sig_len) {
	bool res = false;

	// Setup context
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	if ((err = gpgme_new(&ctx))) {
		print_error_gpg(err);
		goto cleanup1;
	}
	if ((err = gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP))) {
		print_error_gpg(err);
		goto cleanup1;
	}

	// Load stripped file
	gpgme_data_t input;
	if ((err = gpgme_data_new_from_file(&input, fn, 1))) {
		print_error_gpg(err);
		goto cleanup1;
	}

	// Package signature
	gpgme_data_t sig_data;
	if ((err = gpgme_data_new_from_mem(&sig_data, signature, sig_len, 0))) {
		print_error_gpg(err);
		goto cleanup2;
	}

	// Binary mode
	gpgme_set_armor(ctx, 0);

	// Verify signature
	if ((err = gpgme_op_verify(ctx, sig_data, input, NULL))) {
		print_error_gpg(err);
		goto cleanup3;
	}

	// Get result
	gpgme_verify_result_t verify_res = gpgme_op_verify_result(ctx);
	if (verify_res == NULL || verify_res->signatures == NULL) {
		print_error("no signature could be identified");
		print_error("possibly missing or corrupted?");
		goto cleanup3;
	}

	for (gpgme_signature_t sig = verify_res->signatures; sig != NULL;
		sig = sig->next) {
		if (sig->status == GPG_ERR_NO_ERROR) {
			print_info("VALID Signature");
		} else {
			print_warning("INVALID Signature");
		}

		if (sig->fpr != NULL) {
			gpgme_key_t key;
			if (!gpgme_get_key(ctx, sig->fpr, &key, 0)) {
				if (key->uids != NULL && key->uids->uid != NULL) {
					print_info("%s", key->uids->uid);
				} else {
					print_warning("No identity information");
				}

				gpgme_key_release(key);
			} else {
				print_warning("No key information");
			}

			print_info("%s", sig->fpr);
		}

		struct tm *timestamp = localtime((time_t *)(&sig->timestamp));
		if (timestamp == NULL) {
			print_warning("No timestamp information");
		} else {
			char ts_buf[32];
			strftime(ts_buf, 32, "%a, %d %b %Y, %H:%M:%S", timestamp);
			print_info("%s", ts_buf);
		}
	}

	res = true;

cleanup3:
	gpgme_data_release(sig_data);
cleanup2:
	gpgme_data_release(input);
cleanup1:
	gpgme_release(ctx);

	return res;
}
