#include <stdlib.h>

#include "sign.h"
#include "util.h"

int main(int argc, char **argv) {
  if (argc != 2) {
    print_error("not enough arguments");
    return EXIT_FAILURE;
  }

  init_gpg();

  const char *fn = argv[1];
  switch (cmd_sign(fn)) {
  case result_fail:
    return EXIT_FAILURE;
  case result_ok:
    return EXIT_SUCCESS;
  }
}
