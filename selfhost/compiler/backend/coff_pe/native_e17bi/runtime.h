#ifndef NCC_E17BI_RUNTIME_H
#define NCC_E17BI_RUNTIME_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct {E2Result storage;E2I capacity;unsigned char*source;E2I*length;unsigned*status;} E17BIPreprocess;
/* Raw source pointer and results are device pointers. Bounded raw input and
 * output <=2048 bytes (explicit capacity). Bounded C17-style macro expansion, no include IO.
 * Unsupported directives, lexical forms or exhausted workspace yield device length -1. */
int e17bi_preprocess(const E2Runtime*,const unsigned char*,E2I,E2I,int,E17BIPreprocess*);
/* Catalog: 1..65 slots, explicit stride and flat capacity, int64 lengths, 256-byte names. Slot zero is the source. */
int e17bk_preprocess(const E2Runtime*,const unsigned char*,const E2I*,const unsigned char*,E2I,E2I,E2I,E2I,int,E17BIPreprocess*);
int e17bi_release(const E2Runtime*,E17BIPreprocess*);
#endif
