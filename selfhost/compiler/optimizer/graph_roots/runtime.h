#ifndef NCC_E9_RUNTIME_H
#define NCC_E9_RUNTIME_H
#include "compiler/optimizer/register_allocation/runtime.h"
/* Graph records are int64[197]. Input records must represent the original
 * bounded K5 single-width DAG contract. Device status, counts and IDs only. */
#define E9_GRAPH_FIELDS 197
#define E9_ROOT_FIELDS 5
#define E9_SCRATCH_FIELDS 2048
typedef struct {E2Result storage;E2I B,C;E2I *canonical,*canonical_ok,*roots,*count,*overflow,*graphs,*ids,*valid,*order;E8Graph packed;} E9Crops;
typedef struct {E2Result storage;E2I B;E2I *graph,*valid;} E9Graphs;
typedef struct {E2Result storage;E2I B;E2I *graph,*selected,*cost;} E9Choice;
typedef struct {E2Result storage;E2I B;E2I *ids;} E9IDs;
typedef struct {E2I C;const E2I *kind,*literal,*same,*widths,*length,*dst;} E9RootAssets;
/* Capacity C is chosen by caller, never read from logical device counts.
 * B*C <= 2047 for direct E8 use. Overflow invalidates the entire graph. */
int e9_crops(const E2Runtime*,E2I B,E2I C,const E2I*,E9Crops*);
int e9_materialize(const E2Runtime*,E2I B,const E2I*,const E2I*,const E8Edit*,E9Graphs*);
int e9_splice(const E2Runtime*,const E9Crops*,const E9Graphs*,E9Graphs*);
int e9_root_apply(const E2Runtime*,E2I B,const E2I*,const E2I*,const E2I*,const E2I*,const E9RootAssets*,E9Graphs*);
int e9_choose(const E2Runtime*,E2I B,E2I C,const E2I*,const E2I*,const E2I*,const E2I*,const E2I*,E9Choice*);
int e9_column(const E2Runtime*,const E8Proposals*,E2I slot,const E2I*valid,E9IDs*);
#endif
