#ifndef NCC_E17_FRONT_H
#define NCC_E17_FRONT_H
#include "compiler/frontend/semantic_frontend/solver.h"
#include "compiler/frontend/legacy/ast_lexer/ast_device.h"
#include "compiler/frontend/legacy/type_forest/literals.h"
/* All asset and source array pointers are already on the device. */
typedef struct {E2I B,N,T,K,P,L;const E2I *length,*lex_table,*meta_table,*prec;const unsigned char *source,*imported,*context;ChartGrammar grammar;TypeForestGrammar forest;PartitionOptions options;int target_long_bytes;} FrontendInput;
typedef struct {LexedTokens lex;TokenMetadata meta;TokenStructure token;SyntaxPartition partition;ResidentAST ast;SyntaxStructure structure;LiteralAnalysis literals;TypeAnalysis types;int completed;} FrontendResult;
/* Partial frontend: preprocessed source -> bindings, literal extents and
 * supported type rows. NOT complete semantic/Plan production. Caller must
 * observe device partition/AST/structure/type validity before use. */
int run_resident_frontend(const E2Runtime*,const FrontendInput*,FrontendResult*);
int release_frontend_result(const E2Runtime*,FrontendResult*);
#endif
