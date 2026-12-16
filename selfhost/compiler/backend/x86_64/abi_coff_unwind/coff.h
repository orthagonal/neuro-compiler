#ifndef NCC_E17AX_COFF_H
#define NCC_E17AX_COFF_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* All input pointers device-resident. Machine bytes MUST already obey Win64 ABI
 * and unwind must already have been validated. This writer does not convert ABI. */
typedef struct {E2I B,F,S,L,M,R,TC,DC;const E2I *text_size,*data_size,*data_alignment,*nf,*fnbase,*fnsize,*namelen,*meta,*head,*symmap,*text_reloc,*data_reloc,*ntext,*ndata;const unsigned char *text,*data,*unwind,*names,*valid;const unsigned *status;E2I unwind_stride;} E17AXInput;
int e17ax_coff_run(const E2Runtime*,const E17AXInput*,E2I capacity,E2Object*);
#endif
