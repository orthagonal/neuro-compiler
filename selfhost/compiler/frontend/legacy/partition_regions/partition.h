#ifndef E5_PARTITION_H
#define E5_PARTITION_H
#include "compiler/frontend/legacy/type_forest/scope.h"
typedef struct {E2Result storage;E2I B,T;unsigned char *cuts;E2I *next;} RegionCuts;
/* Original D5.11 cut classifier, with padded device counts. */
int classify_region_cuts(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,RegionCuts*);
int release_region_cuts(const E2Runtime*,RegionCuts*);
typedef struct {E2I target,window,rows,local_rows,chart,edges,candidates,root;int epochs;} PartitionOptions;
typedef struct {E2Result storage;E2I B,T,NC,windows;E2I *rows,*count,*status,*state,*reports;unsigned char *context;size_t workspace_blocks,workspace_bytes,workspace_reuses;unsigned long long window_launches;} SyntaxPartition;
/* Inputs already resident; context optionally [B,T+1] indexed by E3 spelling.
 * Output status 1 success, 4 rejected; rows/count fail closed. */
int partition_syntax(const E2Runtime*,const LexedTokens*,const TokenMetadata*,const TokenStructure*,const ChartGrammar*,const TypeForestGrammar*,const E2I*prec,const unsigned char*context,const PartitionOptions*,SyntaxPartition*);
int release_syntax_partition(const E2Runtime*,SyntaxPartition*);
#endif
