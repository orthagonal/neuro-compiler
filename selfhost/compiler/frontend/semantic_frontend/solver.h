#ifndef E5B_SOLVER_H
#define E5B_SOLVER_H
#include "compiler/frontend/legacy/partition_regions/regions.h"
#include "compiler/frontend/legacy/partition_regions/partition.h"
typedef struct {E2Result storage;E2I B,T,NC;E2I *rows,*count,*status,*region_state,*region_nodes,*attempts;unsigned char*binding;} E5BSolution;
/* Consumes the E4 forest (edges/summary mutated in place). Caller must not
 * reuse that forest for whole-file count/trace. Outputs remain on device.
 * Capacity-only host launch loops. No compilation computations on host. */
int e5b_solve_forest(const E2Runtime*,const E3Lex*,const E3Meta*,const E3Chart*,E4Forest*,const E4ForestGrammar*,const E5Regions*,const E2I*prec,const unsigned char*imported,E2I NC,E2I stride,E2I stackstride,E2I threshold,int waves,E5BSolution*);
int e5b_solution_release(const E2Runtime*,E5BSolution*);
int e5b_partition(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,const E3Grammar*,const E4ForestGrammar*,const E2I*,const unsigned char*,const E5Options*,E2I stride,E2I stackstride,E2I threshold,int waves,E5Partition*);
#endif
