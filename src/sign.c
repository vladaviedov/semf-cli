#include "sign.h"

#include <arpa/inet.h>
#include <gpgme.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define JPG_SOI 0xffd8
#define JPG_SOS 0xffda
#define JPG_APP0 0xffe0
#define JPG_APP1 0xffe1
#define JPG_APP8 0xffe8

static char *gen_signature(const char *filename, size_t *sig_len);
static result verify_signature(
	const char *shadow, const char *signature, size_t sig_len);
static result prepare_splice(
	FILE *fp, uint64_t *splice_start, uint64_t *splice_end);

result cmd_sign(const char *filename) {
	// Generate signature
	size_t sig_len;
	char *signature = gen_signature(filename, &sig_len);
	if (signature == NULL) {
		print_error("failed to generate signature");
		return result_fail;
	}

	// Find splice point
	FILE *fp_in = fopen(filename, "r");
	if (fp_in == NULL) {
		print_error("failed to open input file");
		return result_fail;
	}

	uint64_t spl_start;
	uint64_t spl_end;
	if (!prepare_splice(fp_in, &spl_start, &spl_end)) {
		print_error("failed to parse jpeg file");
		return result_fail;
	}

	// Open output file
	char *signed_file = malloc(strlen(filename) + 2);
	snprintf(signed_file, strlen(filename) + 2, ".%s", filename);
	print_warning("%s", signed_file);
	FILE *fp_out = fopen(signed_file, "w");
	if (fp_out == NULL) {
		print_error("failed to open temp file");
		return result_fail;
	}

	// Copy pre-splice bytes
	file_copy_part(0, spl_start, fp_in, fp_out);

	// Write signature
	uint16_t sig_len_formatted = ntohs((uint16_t)sig_len + 2);
	uint16_t app8_header = ntohs(JPG_APP8);
	fwrite(&app8_header, sizeof(uint16_t), 1, fp_out);
	fwrite(&sig_len_formatted, sizeof(uint16_t), 1, fp_out);
	fwrite(signature, sizeof(char), sig_len, fp_out);

	// Copy post-splice bytes
	file_copy_part(spl_end, -1, fp_in, fp_out);

	// Cleanup
	fclose(fp_in);
	fclose(fp_out);
	free(signature);

	// Replace original file with signed file
	rename(signed_file, filename);
	free(signed_file);

	return result_ok;
}

static char *gen_signature(const char *filename, size_t *sig_len) {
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
	if (gpgme_op_sign(ctx, input, output, GPGME_SIG_MODE_DETACH)) {
		print_error_gpg(err);
		return NULL;
	}

	// Extract signature
	const char *sig = gpgme_data_release_and_get_mem(output, sig_len);

	// Cleanup
	gpgme_data_release(input);
	gpgme_release(ctx);

	return sig;
}

static result verify_signature(
	const char *stripped, const char *sig, size_t sig_len) {
	gpgme_ctx_t ctx;
	gpgme_error_t err;

	// Setup context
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
	if ((err = gpgme_data_new_from_file(&input, stripped, 1))) {
		print_error_gpg(err);
		return result_fail;
	}

	// Package signature
	gpgme_data_t sig_data;
	if ((err = gpgme_data_new_from_mem(&sig_data, sig, sig_len, 0))) {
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

static result prepare_splice(
	FILE *fp, uint64_t *splice_start, uint64_t *splice_end) {
	uint16_t buf[2];
	uint16_t *marker = &buf[0];
	uint16_t *length = &buf[1];

	// Check JPG magic bytes
	if (fread(buf, sizeof(uint16_t), 1, fp) != 1) {
		print_error("failed to read file");
		return result_fail;
	}
	if (htons(*marker) != JPG_SOI) {
		print_error("JPG magic bytes not found");
		return result_fail;
	}

	// Goals:
	// 1. Insert after any and all APP0 and APP1
	// 2. Overwrite existing signature
	*splice_start = 2;
	while (1) {
		if (fread(buf, sizeof(uint16_t), 2, fp) != 2) {
			print_error("failed to read file");
			return result_fail;
		}

		switch (htons(*marker)) {
		case JPG_APP0: // fallthrough
		case JPG_APP1:
			// Push splice start forward
			*splice_start = ftell(fp) + htons(*length) - 2;
			break;
		case JPG_APP8:
			// Lock-in splice area
			*splice_end = ftell(fp) + htons(*length) - 2;
			return result_ok;
		case JPG_SOS:
			// If we reach here, no APP8 section is present
			// Splice starts and ends at the same place
			*splice_end = *splice_start;
			return result_ok;
		}

		fseek(fp, htons(*length) - 2, SEEK_CUR);
	}
}
