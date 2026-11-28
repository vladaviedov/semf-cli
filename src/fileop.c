/**
 * @file fileop.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief API for file manipulation.
 */
#include "fileop.h"

#include <arpa/inet.h>
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define JPEG_SOI 0xffd8
#define JPEG_SOS 0xffda
#define JPEG_APP0 0xffe0
#define JPEG_APP1 0xffe1
#define JPEG_APP8 0xffe8

static bool jpeg_signature_bounds(
	FILE *fp, uint64_t *sig_start, uint64_t *sig_end);
static bool jpeg_write_signature_block(
	FILE *fp, const void *signature, uint64_t sig_len);

bool add_sig_newfile(const char *fn_orig,
	const char *fn_new,
	const void *signature,
	uint64_t sig_len) {
	bool result = false;

	// Open files
	FILE *fp_orig = fopen(fn_orig, "r");
	FILE *fp_new = fopen(fn_new, "w");
	if (fp_orig == NULL || fp_new == NULL) {
		print_error("failed to open file");
		goto cleanup;
	}

	// Locate splice location
	uint64_t sig_start;
	uint64_t sig_end;
	if (!jpeg_signature_bounds(fp_orig, &sig_start, &sig_end)) {
		goto cleanup;
	}

	if (sig_start != sig_end) {
		print_warning("file contains signature already - overwriting");
	}

	// Create signed file
	file_copy_part(0, sig_start, fp_orig, fp_new);
	jpeg_write_signature_block(fp_new, signature, sig_len);
	file_copy_part(sig_end, -1, fp_orig, fp_new);
	result = true;

cleanup:
	fclose(fp_orig);
	fclose(fp_new);

	return result;
}

bool add_sig_inplace(const char *fn, const void *signature, uint64_t sig_len) {
	// Prefix adds 2 (.~), nullterm adds 1
	char *temp_fn = malloc(strlen(fn) + 3);
	snprintf(temp_fn, strlen(fn) + 3, ".~%s", fn);

	// Add signature creating temp file
	if (!add_sig_newfile(fn, temp_fn, signature, sig_len)) {
		free(temp_fn);
		return false;
	}

	// Rename temp file to real file
	rename(temp_fn, fn);

	// Cleanup
	free(temp_fn);

	return true;
}

sig_extract_res remove_sig_newfile(const char *fn_orig,
	const char *fn_new,
	void **signature,
	uint64_t *sig_len) {
	sig_extract_res res = SER_ERR;

	// Open files
	FILE *fp_orig = fopen(fn_orig, "r");
	FILE *fp_new = fopen(fn_new, "w");
	if (fp_orig == NULL || fp_new == NULL) {
		print_error("failed to open input file");
		res = SER_ERR;
		goto cleanup;
	}

	// Locate signature
	uint64_t sig_start;
	uint64_t sig_end;
	if (!jpeg_signature_bounds(fp_orig, &sig_start, &sig_end)) {
		res = SER_ERR;
		goto cleanup;
	}

	if (sig_start == sig_end) {
		res = SER_EMPTY;
		goto cleanup;
	}

	// Create stripped file
	file_copy_part(0, sig_start, fp_orig, fp_new);
	file_copy_part(sig_end, -1, fp_orig, fp_new);

	// Fudge sig_start to skip header and length
	sig_start += 4;

	// Extract signature
	*sig_len = sig_end - sig_start;
	*signature = malloc(*sig_len);
	fseek(fp_orig, sig_start, SEEK_SET);
	if (fread(*signature, sizeof(char), *sig_len, fp_orig) != *sig_len) {
		res = SER_ERR;
		goto cleanup;
	}

	res = SER_OK;

cleanup:
	fclose(fp_orig);
	fclose(fp_new);

	return res;
}

sig_extract_res remove_sig_inplace(
	const char *fn, void **signature, uint64_t *sig_len) {
	// Prefix adds 2 (.~), nullterm adds 1
	char *temp_fn = malloc(strlen(fn) + 3);
	snprintf(temp_fn, strlen(fn) + 3, ".~%s", fn);

	// Add signature creating temp file
	sig_extract_res res = remove_sig_newfile(fn, temp_fn, signature, sig_len);
	if (res != SER_OK) {
		free(temp_fn);
		return res;
	}

	// Rename temp file to real file
	rename(temp_fn, fn);

	// Cleanup
	free(temp_fn);

	return SER_OK;
}

/**
 * @brief Finds appropriate bounds for a signature inside a JPEG file.
 *
 * If sig_start == sig_end, there's no signature in file and both values point
 * to the recommended splice location.
 *
 * If sig_start != sig_end, the signature is located between the two indices.
 *
 * @param[in] fp - File pointer.
 * @param[out] sig_start - Signature start location.
 * @param[out] sig_end - Signature end location.
 * @return Boolean result.
 */
static bool jpeg_signature_bounds(
	FILE *fp, uint64_t *sig_start, uint64_t *sig_end) {
	uint16_t buf[2];
	uint16_t *marker = &buf[0];
	uint16_t *length = &buf[1];

	// Check JPEG magic bytes
	if (fread(buf, sizeof(uint16_t), 1, fp) != 1) {
		print_error("failed to read file");
		return false;
	}
	if (htons(*marker) != JPEG_SOI) {
		print_error("JPEG magic bytes not found");
		return false;
	}

	// No signature - point both indices to fist byte after last APP0/APP1
	// Has signature - bound signature with indicies
	*sig_start = 2;
	while (1) {
		if (fread(buf, sizeof(uint16_t), 2, fp) != 2) {
			print_error("failed to read file");
			return false;
		}

		switch (htons(*marker)) {
		case JPEG_APP0: // fallthrough
		case JPEG_APP1:
			// Push sig start forward
			*sig_start = ftell(fp) + htons(*length) - 2;
			break;
		case JPEG_APP8:
			// Lock-in signature area
			*sig_start = ftell(fp) - 4;
			*sig_end = ftell(fp) + htons(*length) - 2;
			return true;
		case JPEG_SOS:
			// No signature present
			*sig_end = *sig_start;
			return true;
		}

		fseek(fp, htons(*length) - 2, SEEK_CUR);
	}
}

/**
 * @brief Write the signature into file as a formatted JPEG metadata block.
 *
 * @param[in] fp - File pointer.
 * @param[in] signature - Binary signature.
 * @param[in] sig_len - Signature length.
 * @return Boolean result.
 */
static bool jpeg_write_signature_block(
	FILE *fp, const void *signature, uint64_t sig_len) {
	assert((sig_len + 2) < UINT16_MAX);

	// Convert endianess
	uint16_t app8_header = ntohs(JPEG_APP8);
	uint16_t app8_len = ntohs((uint16_t)sig_len + 2);

	// Write block
	if (fwrite(&app8_header, sizeof(uint16_t), 1, fp) != 1) {
		return false;
	}
	if (fwrite(&app8_len, sizeof(uint16_t), 1, fp) != 1) {
		return false;
	}
	if (fwrite(signature, sizeof(char), sig_len, fp) != sig_len) {
		return false;
	}

	return true;
}
