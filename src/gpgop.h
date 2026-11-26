/**
 * @file gpgop.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version n/a
 * @date 2026
 * @license GPLv3.0
 * @brief API for GPG operations.
 */
#pragma once

#include <stdint.h>

#include "util.h"

/**
 * @brief Sign file using GPG creating a binary detached signature.
 *
 * @param[in] filename - File to sign.
 * @param[out] sig_len - Length of returned signature
 * @return Signature; NULL if failed.
 * @note Heap value returned.
 */
void *gpg_sign(const char *filename, uint64_t *sig_len);

/**
 * @brief Verify binary detached GPG signature using a stripped file.
 *
 * @param[in] filename - File copy with signature stripped.
 * @param[in] signature - Signature.
 * @param[in] sig_len - Length of signature.
 * @return Result.
 */
result gpg_verify(
	const char *filename, const void *signature, uint64_t sig_len);
