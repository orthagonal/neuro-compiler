#ifndef E10_RUNTIME_H
#define E10_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
/* R19 uses a single flattened graph batch, signed int32 indices and 64-bit
 * payloads. All pointer fields refer to device memory. Caller owns all I/O.
 * The input MUST be certified against the R19 domain; e10_pack_ssa supplies
 * a conservative whole-function adapter. Calls must be serialized. */
typedef struct {int B,C;int *op,*width;long long *value;int *refs,*count;} PackedMachineGraph;
typedef struct {unsigned char *bytes;int *length,*recipe,*kind;size_t requested_bytes;unsigned launches;} MachineGraphCode;
int e10_optimize(const E2Runtime*,const PackedMachineGraph*,MachineGraphCode*);
int e10_optimize_win64(const E2Runtime*,const PackedMachineGraph*,MachineGraphCode*);
/* One slot per function in E2SSA: B*F graph slots, fixed capacity C.
 * Rejected slots have eligible=0 and a safe internal dummy graph. Never publish
 * the dummy output; mask lengths before any downstream consumer. All buffers
 * owned by caller except scratch allocated/released inside the pack call. */
int e10_pack_ssa(const E2Runtime*,const E2SSA*,PackedMachineGraph*,unsigned *eligible);
int e10_mask_result(const E2Runtime*,int graphs,const unsigned *eligible,MachineGraphCode*);
/* Result borrows the original machine metadata and owns only its new layout
 * buffers; release before releasing the original machine. Requires a validated
 * E2 machine layout and a certified E10 whole-function packet for that SSA. */
typedef struct {E2Machine machine;void *owned[5];unsigned *used;size_t n;} MachineCodeSplice;
int e10_splice(const E2Runtime*,const E2Machine*,int C,const unsigned*,const MachineGraphCode*,MachineCodeSplice*);
int e10_splice_release(const E2Runtime*,MachineCodeSplice*);
int e10_whole_win64(const E2Runtime*,const E2SSA*,const E2Machine*,unsigned char*,E2I,MachineCodeSplice*);
/* Integrated whole-function optimization, final object emission using the
 * recovered E10 device splice. The baseline machine remains available for
 * diagnostics; object bytes reflect the selected compact layout. */
int e10_whole_object(const E2Runtime*,const E2Runtime*,const E2SSA*,const E2Machine*,const E2Symbols*,const E2SymbolInput*,E2I,E2Object*);
struct GraphRewriteAssets;
int e10_whole_win64_k5(const E2Runtime*,const E2SSA*,const E2Machine*,unsigned char*,E2I,MachineCodeSplice*,const struct GraphRewriteAssets*);
int e10_whole_object_k5(const E2Runtime*,const E2Runtime*,const E2SSA*,const E2Machine*,const E2Symbols*,const E2SymbolInput*,E2I,E2Object*,const struct GraphRewriteAssets*);
int e10_whole_object_k5_report(const E2Runtime*,const E2Runtime*,const E2SSA*,const E2Machine*,const E2Symbols*,const E2SymbolInput*,E2I,E2Object*,const struct GraphRewriteAssets*,unsigned*);
#endif
