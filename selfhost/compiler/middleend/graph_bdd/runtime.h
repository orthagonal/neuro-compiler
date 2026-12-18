#ifndef NCC_E17BP_RUNTIME_H
#define NCC_E17BP_RUNTIME_H
#include "compiler/optimizer/graph_roots/runtime.h"
#include "compiler/middleend/scheduling_splice/runtime.h"
typedef struct E17BPAssets { E8RootBank root; E9RootAssets dest; E8RegionBank full,slice; E8Classifier root_net,full_net,slice_net; } E17BPAssets;
/* Bounded K5 whole-function graph adapter. Baseline remains unchanged unless
 * a certified learned alternative yields strictly smaller R19 code. */
int e17bp_graph_rewrite(const E2Runtime*,E2I,E2I*,const E2I*,const E17BPAssets*);
int e17bp_optimize(const E2Runtime*,const E2Runtime*,const E10Input*,const unsigned*,const E17BPAssets*,E10Result*);
int e17bp_optimize_target(const E2Runtime*,const E2Runtime*,const E10Input*,const unsigned*,const E17BPAssets*,E10Result*,int win64);
int e17bp_multi_rewrite(const E2Runtime*,E2I,E2I*,const E2I*,const E17BPAssets*);
int e17bp_live(const E2Runtime*,E2FinalSSA*,const E17BPAssets*,E2I*);
#endif
