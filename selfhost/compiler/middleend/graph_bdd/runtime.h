#ifndef NCC_E17BP_RUNTIME_H
#define NCC_E17BP_RUNTIME_H
#include "compiler/optimizer/graph_roots/runtime.h"
#include "compiler/middleend/scheduling_splice/runtime.h"
typedef struct GraphRewriteAssets { RootRewriteBank root; RootRewriteAssets dest; RegionRewriteBank full,slice; RewriteClassifier root_net,full_net,slice_net; } GraphRewriteAssets;
/* Bounded K5 whole-function graph adapter. Baseline remains unchanged unless
 * a certified learned alternative yields strictly smaller R19 code. */
int rewrite_bounded_graphs(const E2Runtime*,E2I,E2I*,const E2I*,const GraphRewriteAssets*);
int optimize_packed_machine_graph(const E2Runtime*,const E2Runtime*,const PackedMachineGraph*,const unsigned*,const GraphRewriteAssets*,MachineGraphCode*);
int optimize_packed_machine_graph_for_target(const E2Runtime*,const E2Runtime*,const PackedMachineGraph*,const unsigned*,const GraphRewriteAssets*,MachineGraphCode*,int win64);
int rewrite_multiple_graphs(const E2Runtime*,E2I,E2I*,const E2I*,const GraphRewriteAssets*);
int rewrite_live_graphs(const E2Runtime*,E2FinalSSA*,const GraphRewriteAssets*,E2I*);
#endif
