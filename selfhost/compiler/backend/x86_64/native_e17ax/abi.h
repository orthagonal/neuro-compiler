#ifndef NCC_E17AX_ABI_H
#define NCC_E17AX_ABI_H
#include "legacy/e17_history/native_e2/pipeline.h"
/* Caller-owned disjoint device scratch and results; same ordered E2Runtime.
 * These are scalar Windows adapters, not a full LLP64 compiler. */
int e17ax_place(const E2Runtime*,E2I B,E2I K,int incoming,const unsigned char*present,const unsigned char*floating,E2I*kind,E2I*location,E2I*bytes,unsigned char*valid);
typedef struct {E2I signature_capacity,fp_capacity;const unsigned char *declaration,*variadic;const E2I *fp_variadic,*fp_count;} E17AXCallMetadata;
int e17ax_adapt_mir_extended(const E2Runtime*,E2I B,E2I C,E2I O,const E2I*ssa_count,const E2I*rows,const E2I*args,const unsigned char*live,E2I*abi,E2I*outgoing,E2I*mir_count,E2I*headers,E2I*operands,unsigned*status,unsigned char*valid,const E17AXCallMetadata*,E2I*call_flags);
int e17ax_adapt_mir(const E2Runtime*,E2I B,E2I C,E2I O,const E2I*ssa_count,const E2I*rows,const E2I*args,const unsigned char*live,E2I*abi,E2I*outgoing,E2I*mir_count,E2I*headers,E2I*operands,unsigned*status,unsigned char*valid);
int e17ax_outgoing(const E2Runtime*,E2I B,E2I F,E2I O,const E2I*count,E2I*headers,E2I*operands,E2I*frame,unsigned char*valid,E2I*reserve,E2I*downs,E2I*ups,E2I*calls,E2I*net,E2I*scratch,unsigned*bad);
int e17ax_unwind(const E2Runtime*,E2I B,E2I F,E2I M,int probes,const E2I*frame,const E2I*saved,const E2I*nf,const E2I*headers,const E2I*operands,const E2I*ranges,const E2I*offsets,const E2I*lengths,const E2I*count,unsigned char*out,unsigned*bad,unsigned char*valid);
int e17bs_unwind(const E2Runtime*,E2I B,E2I F,E2I M,int probes,const E2I*frame,const E2I*saved,const E2I*nf,const E2I*headers,const E2I*operands,const E2I*ranges,const E2I*offsets,const E2I*lengths,const E2I*count,unsigned char*out,unsigned*bad,unsigned char*valid);
#endif
