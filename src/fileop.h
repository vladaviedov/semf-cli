/**
 * @file fileop.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.1.0
 * @date 2026
 * @license GPLv3.0
 * @brief API for file manipulation.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	SER_ERR = 0,
	SER_OK = 1,
	SER_EMPTY = 2,
} sig_extract_res;

/**
 * @brief Embed signature creating a new file.
 *
 * @param[in] fn_orig - Original file name.
 * @param[in] fn_new - New file name.
 * @param[in] signature - Binary signature.
 * @param[in] sig_len - Signature length.
 * @return Boolean result.
 */
bool add_sig_newfile(const char *fn_orig,
	const char *fn_new,
	const void *signature,
	uint64_t sig_len);

/**
 * @brief Embed signature into the same file.
 *
 * @param[in] fn - File name.
 * @param[in] signature - Binary signature.
 * @param[in] sig_len - Signature length.
 * @return Boolean result.
 */
bool add_sig_inplace(const char *fn, const void *signature, uint64_t sig_len);

/**
 * @brief Remove signature creating a new file.
 *
 * @param[in] fn_orig - Original file name.
 * @param[in] fn_new - New file name.
 * @param[out] signature - Recovered signature. Can be NULL.
 * @param[out] sig_len - Recoevered signature length. Can be NULL.
 * @return Signature extraction result.
 * @note If SER_OK, signature points to allocated heap.
 */
sig_extract_res remove_sig_newfile(const char *fn_orig,
	const char *fn_new,
	void **signature,
	uint64_t *sig_len);

/**
 * @brief Remove signature inside the file.
 *
 * @param[in] fn - File name.
 * @param[out] signature - Recovered signature. Can be NULL.
 * @param[out] sig_len - Recoevered signature length. Can be NULL.
 * @return Signature extraction result.
 * @note If SER_OK, signature points to allocated heap.
 */
sig_extract_res remove_sig_inplace(
	const char *fn, void **signature, uint64_t *sig_len);
