#ifndef NCC_E9_RUNTIME_H
#define NCC_E9_RUNTIME_H
#include "compiler/optimizer/register_allocation/runtime.h"
/* Graph records are int64[197]. Input records must represent the original
 * bounded K5 single-width DAG contract. Device status, counts and IDs only. */
#define E9_GRAPH_FIELDS 197
#define E9_ROOT_FIELDS 5
#define E9_SCRATCH_FIELDS 2048
typedef struct {E2Result storage;E2I B,C;E2I *canonical,*canonical_ok,*roots,*count,*overflow,*graphs,*ids,*valid,*order;PackedRewriteGraph packed;} GraphSlices;
typedef struct {E2Result storage;E2I B;E2I *graph,*valid;} GraphBatch;
typedef struct {E2Result storage;E2I B;E2I *graph,*selected,*cost;} GraphSelection;
typedef struct {E2Result storage;E2I B;E2I *ids;} RewriteIDColumn;
typedef struct {E2I C;const E2I *kind,*literal,*same,*widths,*length,*dst;} RootRewriteAssets;
/* Capacity C is chosen by caller, never read from logical device counts.
 * B*C <= 2047 for direct E8 use. Overflow invalidates the entire graph. */
int slice_rewrite_graphs(const E2Runtime*,E2I B,E2I C,const E2I*,GraphSlices*);
int materialize_rewrite_graphs(const E2Runtime*,E2I B,const E2I*,const E2I*,const GraphRewriteResult*,GraphBatch*);
int splice_rewrite_graphs(const E2Runtime*,const GraphSlices*,const GraphBatch*,GraphBatch*);
int apply_root_rewrite(const E2Runtime*,E2I B,const E2I*,const E2I*,const E2I*,const E2I*,const RootRewriteAssets*,GraphBatch*);
int choose_rewrite_graph(const E2Runtime*,E2I B,E2I C,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,GraphSelection*);
int extract_rewrite_id_column(const E2Runtime*,const RewriteProposals*,E2I slot,const E2I*valid,RewriteIDColumn*);
#endif
