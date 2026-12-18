#ifndef NCC_E17_FRONT_H
#define NCC_E17_FRONT_H
#include "compiler/frontend/semantic_frontend/solver.h"
#include "compiler/frontend/legacy/ast_lexer/ast_device.h"
#include "compiler/frontend/legacy/type_forest/literals.h"
/* All asset and source array pointers are already on the device. */
typedef struct {E2I B,N,T,K,P,L;const E2I *length,*lex_table,*meta_table,*prec;const unsigned char *source,*imported,*context;E3Grammar grammar;E4ForestGrammar forest;E5Options options;int target_long_bytes;} E17Input;
typedef struct {E3Lex lex;E3Meta meta;E3TokenStructure token;E5Partition partition;E3AST ast;E3Structure structure;E4Literals literals;E4Types types;int completed;} E17Frontend;
/* Partial frontend: preprocessed source -> bindings, literal extents and
 * supported type rows. NOT complete semantic/Plan production. Caller must
 * observe device partition/AST/structure/type validity before use. */
int e17_front(const E2Runtime*,const E17Input*,E17Frontend*);
int e17_front_release(const E2Runtime*,E17Frontend*);
#endif
