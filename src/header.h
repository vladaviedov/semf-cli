/**
 * @file header.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief SEMF header assembly / disassembly.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	SEMF_IDK = -1,
	SEMF_V1 = 0x5e4f4d01,
} semf_version;

typedef struct {
	uint32_t magic;
	char software_name[16];
	char software_vers[16];
} semf_header_v1;

/**
 * @brief Attach SEMF header to a signature.
 *
 * @param[in,out] signature - Binary signature.
 * @param[in,out] sig_len - Signature length.
 * @param[in] ver - SEMF header to attach.
 * @note Replaces heap memory in signature (signature must be on the heap).
 */
void attach_header(void **signature, uint64_t *sig_len, semf_version ver);

/**
 * @brief Detach SEMF header from signature.
 *
 * @param[in,out] signature - Binary signature.
 * @param[in,out] sig_len - Signature length.
 * @param[out] header - Header retrieved from data.
 * @return Version of the SEMF header present.
 * @note Replaces heap memory in signature (signature must be on the heap).
 * @note Allocated heap placed in header.
 */
semf_version detach_header(void **signature, uint64_t *sig_len, void **header);

/**
 * @brief Print information from header.
 *
 * @param[in] ver - SEMF version.
 * @param[in] header - Header.
 */
void print_header(semf_version ver, const void *header);
