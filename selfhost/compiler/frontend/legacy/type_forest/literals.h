#ifndef E4_LITERALS_H
#define E4_LITERALS_H
#include "types.h"
#include "compiler/frontend/legacy/ast_lexer/lexer.h"
typedef struct {E2Result storage;E2I *literal,*array,*element;} LiteralAnalysis;
int analyze_literals(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LexedTokens*,E2I,const unsigned char*,LiteralAnalysis*);
int analyze_literals_for_target(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LexedTokens*,E2I,const unsigned char*,int,LiteralAnalysis*);
int release_literal_analysis(const E2Runtime*,LiteralAnalysis*);
#endif
