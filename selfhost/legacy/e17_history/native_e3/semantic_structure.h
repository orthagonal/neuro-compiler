#ifndef E3_STRUCT_H
#define E3_STRUCT_H
#include "legacy/e17_history/native_e2/pipeline.h"
typedef struct {E2I B,N,M,T;const E2I *ac,*cc,*tc,*nodes,*desc,*cst,*terms,*spell;} E3StructureInput;
typedef struct {E2I *first,*next,*arity,*depth,*rank,*sorted;unsigned char*active;} E3Topology;
typedef struct {E2Result storage;E3Topology ast,cst;E2I *decl,*ordinary,*token_binding,*prior,*reference,*labels;unsigned *status;} E3Structure;
/* Device input ABI: terms/spell stride T+1 (metadata sentinel). Counts B.
 * decl fields: typed,decl,typeexpr,spec,dec,name,spell,body,argc,fn,scope.
 * ordinary fields: valid,name,spelling,scope,begin,end; reference [mask,binding,unresolved]. */
int e3_structure(const E2Runtime*,const E3StructureInput*,E3Structure*);
/* Prior status is a device-resident B-element array; preserved by D2D copy. */
int e3_structure_checked(const E2Runtime*,const E3StructureInput*,const unsigned*,E3Structure*);
int e3_structure_release(const E2Runtime*,E3Structure*);
#endif
