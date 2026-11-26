/**
 * @file gpgop.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version n/a
 * @date 2026
 * @license GPLv3.0
 * @brief API for GPG operations.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Sign file using GPG creating a binary detached signature.
 *
 * @param[in] filename - File to sign.
 * @param[out] sig_len - Length of returned signature
 * @return Signature; NULL if failed.
 * @note Returns allocated heap.
 */
void *gpg_sign(const char *filename, uint64_t *sig_len);

/**
 * @brief Verify binary detached GPG signature using a stripped file.
 *
 * @param[in] filename - File copy with signature stripped.
 * @param[in] signature - Signature.
 * @param[in] sig_len - Length of signature.
 * @return Boolean result.
 */
bool gpg_verify(const char *filename, const void *signature, uint64_t sig_len);
