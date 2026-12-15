#ifndef NCC_E17BG_RUNTIME_H
#define NCC_E17BG_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Device-only fixed-base linking of 1..8 generated four-section COFFs.
 * entry is a device pointer with EN bytes; no intermediate host inspection.
 * Rejects imports, ASLR, archives, COMDAT, and foreign COFF formats. */
int e17bg_pe_link(const E2Runtime*,const E2Compilation*,E2I B,const unsigned char*entry,E2I EN,E2Object*);
int e17bk_pe_link(const E2Runtime*,const E2Compilation*,E2I,const unsigned char*,E2I,E2I,const unsigned char*,E2Object*);
#endif
