#ifndef E5B_SOLVER_H
#define E5B_SOLVER_H
#include "compiler/frontend/legacy/partition_regions/regions.h"
#include "compiler/frontend/legacy/partition_regions/partition.h"
typedef struct {E2Result storage;E2I B,T,NC;E2I *rows,*count,*status,*region_state,*region_nodes,*attempts;unsigned char*binding;} RegionSolveResult;
/* Consumes the E4 forest (edges/summary mutated in place). Caller must not
 * reuse that forest for whole-file count/trace. Outputs remain on device.
 * Capacity-only host launch loops. No compilation computations on host. */
int solve_region_forest(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const ParseChart*,TypeParseForest*,const TypeForestGrammar*,const ParseRegions*,const E2I*prec,const unsigned char*imported,E2I NC,E2I stride,E2I stackstride,E2I threshold,int waves,RegionSolveResult*);
int release_region_solution(const E2Runtime*,RegionSolveResult*);
int partition_and_solve_regions(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,const ChartGrammar*,const TypeForestGrammar*,const E2I*,const unsigned char*,const PartitionOptions*,E2I stride,E2I stackstride,E2I threshold,int waves,SyntaxPartition*);
#endif
