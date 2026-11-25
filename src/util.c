#include "util.h"

#include <locale.h>
#include <gpgme.h>

void init_gpgme(void) {
	setlocale(LC_ALL, "");
	const char *gpgme_version = gpgme_check_version(NULL);
	gpgme_set_locale(NULL, LC_CTYPE, setlocale(LC_CTYPE, NULL));
	gpgme_set_locale(NULL, LC_MESSAGES, setlocale(LC_MESSAGES, NULL));
}
