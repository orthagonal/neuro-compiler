#ifndef NCC_E17AS_DEPENDENCIES_H
#define NCC_E17AS_DEPENDENCIES_H
#include "compiler/shared/device_abi/pipeline.h"
/* E37 packed event dependency strategy, B=1. Input event_rows[N],
 * destinations[N,33], valid[N,33] (Boolean bytes). Outputs src/dst[D],
 * logical count prefix[N] even when D is too small. Caller owns disjoint
 * device buffers and checks device status and count before consumption. */
typedef struct {E2I *masks,*counts,*scratch,*prefix;unsigned *status;} DependencyPackingWorkspace;
int e17as_pack(const E2Runtime*,E2I N,E2I D,E2I sentinel,const E2I*events,const E2I*dest,const unsigned char*valid,DependencyPackingWorkspace*,E2I*src,E2I*dst,const E2I**count);
/* Optional E15 Plan finalizer using the packed dependency strategy. The
 * default e2_plan_run remains unchanged. Requires ssa_packed.ptx module. */
int e15_plan_run_packed(const E2Runtime*,const E2Plan*,int,int,int,E2FinalSSA*);
#endif
