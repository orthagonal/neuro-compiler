#ifndef NCC_E17BV_RUNTIME_H
#define NCC_E17BV_RUNTIME_H
#include "compiler/shared/device_abi/pipeline.h"
#include "layout.h"
/* Original eight exact G4B17F Win64 regions. No general memory graph search.
 * Frozen affine certificates, exact live binding and neural prediction gate.
 * stats[2]: accepted regions, removed rows. No writes on rejected lanes. */
int dispatch_region_layouts(const E2Runtime*,const E2SSA*,const E2I*rep,const unsigned char*active,E2Result*,const unsigned char*asset,E2I*stats);
#endif
