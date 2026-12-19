#ifndef E3_STRUCT_H
#define E3_STRUCT_H
#include "compiler/shared/device_abi/pipeline.h"
typedef struct {E2I B,N,M,T;const E2I *ac,*cc,*tc,*nodes,*desc,*cst,*terms,*spell;} StructureAnalysisInput;
typedef struct {E2I *first,*next,*arity,*depth,*rank,*sorted;unsigned char*active;} SyntaxTopology;
typedef struct {E2Result storage;SyntaxTopology ast,cst;E2I *decl,*ordinary,*token_binding,*prior,*reference,*labels;unsigned *status;} SyntaxStructure;
/* Device input ABI: terms/spell stride T+1 (metadata sentinel). Counts B.
 * decl fields: typed,decl,typeexpr,spec,dec,name,spell,body,argc,fn,scope.
 * ordinary fields: valid,name,spelling,scope,begin,end; reference [mask,binding,unresolved]. */
int analyze_syntax_structure(const E2Runtime*,const StructureAnalysisInput*,SyntaxStructure*);
/* Prior status is a device-resident B-element array; preserved by D2D copy. */
int analyze_syntax_structure_checked(const E2Runtime*,const StructureAnalysisInput*,const unsigned*,SyntaxStructure*);
int release_syntax_structure(const E2Runtime*,SyntaxStructure*);
#endif
