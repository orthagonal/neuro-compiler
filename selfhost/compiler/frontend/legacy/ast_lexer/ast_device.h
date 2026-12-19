#ifndef E3_AST_DEVICE_H
#define E3_AST_DEVICE_H
#include "metadata.h"
typedef struct {E2Result storage;E2I B,N,T;E2I *nodes,*desc,*count,*owners,*deferred,*deferred_count;unsigned char*valid,*structural;unsigned*status;} ResidentAST;
/* CST capacity N, token capacity T, logical counts per batch. All pointers
 * are device pointers. CST source positions remain unit-local. */
int build_resident_ast(const E2Runtime*,E2I N,const E2I*cst,const E2I*cc,const LexedTokens*,const TokenMetadata*,ResidentAST*);
int release_resident_ast(const E2Runtime*,ResidentAST*);
#endif
