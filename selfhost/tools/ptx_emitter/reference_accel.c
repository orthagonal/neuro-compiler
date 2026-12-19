/* The offline reference frontend uses the historical scalar tensor path.
 * Production compiler targets never link this file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int ncc_accel_backend(void) {
    const char *mode = getenv("NCC_BACKEND");
    if (mode && *mode && strcmp(mode, "scalar")) {
        fputs("Reference frontend supports NCC_BACKEND=scalar only\n", stderr);
        exit(70);
    }
    return 0;
}
