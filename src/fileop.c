/**
 * @file fileop.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version n/a
 * @date 2026
 * @license GPLv3.0
 * @brief API for file manipulation.
 */
#include "fileop.h"

bool add_sig_newfile(const char *fn_orig,
	const char *fn_new,
	const void *signature,
	uint64_t sig_len) {
	// TODO: implement
	return true;
}

bool add_sig_inplace(const char *fn, const void *signature, uint64_t sig_len) {
	// TODO: implement
	return true;
}

sig_extract_res remove_sig_newfile(const char *fn_orig,
	const char *fn_new,
	void **signature,
	uint64_t *sig_len) {
	// TODO: implement
	return SER_OK;
}

sig_extract_res remove_sig_inplace(
	const char *fn, void **signature, uint64_t *sig_len) {
	// TODO: implement
	return SER_OK;
}
