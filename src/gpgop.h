/**
 * @file gpgop.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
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
 * @param[in] fn - File to sign.
 * @param[in] key - Select signing key. Can be NULL.
 * @param[out] sig_len - Length of returned signature
 * @return Signature; NULL if failed.
 * @note Returns allocated heap.
 */
void *gpg_sign(const char *fn, const char *key, uint64_t *sig_len);

/**
 * @brief Verify binary detached GPG signature using a stripped file.
 *
 * @param[in] fn - File copy with signature stripped.
 * @param[in] signature - Signature.
 * @param[in] sig_len - Length of signature.
 * @return Boolean result.
 */
bool gpg_verify(const char *fn, const void *signature, uint64_t sig_len);
