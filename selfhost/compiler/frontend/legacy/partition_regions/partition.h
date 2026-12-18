#ifndef E5_PARTITION_H
#define E5_PARTITION_H
#include "compiler/frontend/legacy/type_forest/scope.h"
typedef struct {E2Result storage;E2I B,T;unsigned char *cuts;E2I *next;} E5Cuts;
/* Original D5.11 cut classifier, with padded device counts. */
int e5_cuts(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,E5Cuts*);
int e5_cuts_release(const E2Runtime*,E5Cuts*);
typedef struct {E2I target,window,rows,local_rows,chart,edges,candidates,root;int epochs;} E5Options;
typedef struct {E2Result storage;E2I B,T,NC,windows;E2I *rows,*count,*status,*state,*reports;unsigned char *context;size_t workspace_blocks,workspace_bytes,workspace_reuses;unsigned long long window_launches;} E5Partition;
/* Inputs already resident; context optionally [B,T+1] indexed by E3 spelling.
 * Output status 1 success, 4 rejected; rows/count fail closed. */
int e5_partition(const E2Runtime*,const E3Lex*,const E3Meta*,const E3TokenStructure*,const E3Grammar*,const E4ForestGrammar*,const E2I*prec,const unsigned char*context,const E5Options*,E5Partition*);
int e5_partition_release(const E2Runtime*,E5Partition*);
#endif
