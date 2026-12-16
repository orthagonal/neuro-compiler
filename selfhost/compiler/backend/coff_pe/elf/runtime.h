#ifndef NCC_E17BH_RUNTIME_H
#define NCC_E17BH_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Static ELF executable with int(void) named entry and Linux exit thunk. */
int e17bh_elf_link(const E2Runtime*,const E2Compilation*,E2I,const unsigned char*,E2I,E2Object*);
int e17bk_elf_link(const E2Runtime*,const E2Compilation*,E2I,const unsigned char*,E2I,E2Object*);
#endif
