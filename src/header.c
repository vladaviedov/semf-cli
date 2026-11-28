/**
 * @file header.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief SEMF header assembly / disassembly.
 */
#include "header.h"

#include <arpa/inet.h>
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

const char software_name[16] = "semf-cli";
const char software_vers[16] = SEMF_CLI_VERSION;

static void *make_header(semf_version ver, uint64_t *len);
static void *make_header_v1(void);
static void print_header_v1(const semf_header_v1 *header);

void attach_header(void **signature, uint64_t *sig_len, semf_version ver) {
	// Create header
	uint64_t header_len;
	void *header = make_header(ver, &header_len);

	// Allocate memory
	void *wrapped_signature = malloc(*sig_len + header_len);

	// Copy parts over
	memcpy(wrapped_signature, header, header_len);
	memcpy(wrapped_signature + header_len, *signature, *sig_len);

	// Free old signature and replace it
	free(*signature);
	*signature = wrapped_signature;

	// Update size
	*sig_len += header_len;
}

semf_version detach_header(void **signature, uint64_t *sig_len, void **header) {
	// Read header version
	semf_version ver = ntohl(*(uint32_t *)*signature);

	// Compute header length
	uint64_t header_len;
	switch (ver) {
	case SEMF_V1:
		header_len = sizeof(semf_header_v1);
		break;
	default:
		print_error("Unrecognized header version");
		return SEMF_IDK;
	}

	// Sanity check
	if (*sig_len <= header_len) {
		print_error("Truncated signature found");
		return SEMF_IDK;
	}

	// Allocate buffers
	*header = malloc(header_len);
	void *unwrapped_signature = malloc(*sig_len - header_len);

	// Copy parts over
	memcpy(*header, *signature, header_len);
	memcpy(unwrapped_signature, *signature + header_len, *sig_len - header_len);

	// Free old signature and replace it
	free(*signature);
	*signature = unwrapped_signature;

	// Update size
	*sig_len -= header_len;
	return ver;
}

void print_header(semf_version ver, const void *header) {
	assert(ver != SEMF_IDK);

	switch (ver) {
	case SEMF_V1:
		print_header_v1(header);
		break;
	default:
		// This branch should be unreachable
		break;
	}
}

/**
 * @brief Create a SEMF header.
 *
 * @param[in] ver - SEMF version.
 * @param[out] len - Header length.
 * @return SEMF header.
 * @note Returns allocated heap.
 */
static void *make_header(semf_version ver, uint64_t *len) {
	assert(ver != SEMF_IDK);

	switch (ver) {
	case SEMF_V1:
		*len = sizeof(semf_header_v1);
		return make_header_v1();
	default:
		return NULL;
	}
}

/**
 * @brief Create a SEMF v1 header.
 *
 * @return SEMF v1 header.
 * @note Returns allocated heap.
 */
static void *make_header_v1(void) {
	semf_header_v1 *hdr = malloc(sizeof(semf_header_v1));

	hdr->magic = htonl(SEMF_V1);
	memcpy(hdr->software_name, software_name, 16);
	memcpy(hdr->software_vers, software_vers, 16);

	return hdr;
}

/**
 * @brief Print information from SEMF v1 header.
 *
 * @param[in] header - SEMF v1 header.
 */
static void print_header_v1(const semf_header_v1 *header) {
	print_info("%.16s %.16s", header->software_name, header->software_vers);
}
