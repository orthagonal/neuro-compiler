#include "runtime.h"
#include "compiler/middleend/constants_integer_fold/constants.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
int e17_front_release(const E2Runtime*r,E17Frontend*f){if(!r||!f)return 1;int e=0,k;
#define DROP(n,field,fn) if(f->completed>=n){k=fn(r,&f->field);if(!e)e=k;}
 DROP(8,types,e4_types_release);DROP(7,literals,e4_literals_release);DROP(6,structure,e3_structure_release);DROP(5,ast,e3_ast_release);DROP(4,partition,e5_partition_release);DROP(3,token,e3_token_structure_release);DROP(2,meta,e3_meta_release);DROP(1,lex,e3_lex_release);
#undef DROP
 memset(f,0,sizeof *f);return e;}
int e17_front(const E2Runtime*r,const E17Input*i,E17Frontend*f){if(!r||!i||!f||i->B<1||i->N<1||i->T<1||i->L<1||!i->source||!i->length||!i->lex_table||!i->meta_table||!i->prec||!i->imported)return 1;memset(f,0,sizeof *f);int e;
#define STEP(n,x) do{e=(x);if(e){if(getenv("NCC_LIBRARY_TRACE_DIR"))fprintf(stderr,"frontend stage %d failed (%d)\n",n,e);goto fail;}f->completed=n;}while(0)
 STEP(1,e3_lex(r,i->B,i->N,i->T,i->K,i->P,i->length,i->source,i->lex_table,&f->lex));
 STEP(2,e3_metadata(r,i->N,i->source,&f->lex,i->imported,i->L,i->meta_table,&f->meta));
 STEP(3,e3_token_structure(r,&f->lex,&f->meta,i->context?i->T+1:0,i->context,0,&f->token));
 STEP(4,e5b_partition(r,&f->lex,&f->meta,&f->token,&i->grammar,&i->forest,i->prec,i->context,&i->options,12,16,1,(int)i->options.window,&f->partition));
 STEP(5,e3_ast(r,f->partition.NC,f->partition.rows,f->partition.count,&f->lex,&f->meta,&f->ast));
 E3StructureInput s={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
 STEP(6,e3_structure(r,&s,&f->structure));
 STEP(7,e4_literals_target(r,&s,&f->structure,&f->lex,i->N,i->source,i->target_long_bytes,&f->literals));
 STEP(8,e4_types_target(r,&s,&f->structure,f->literals.element,i->target_long_bytes,&f->types));
 /* Resolve enum extents before the final type/layout pass. The initial type
  * pass supplies tag identities to the existing resident enum evaluator. */
 {E17ZEnums en={0};e=e17z_enums(r,&s,&f->structure,&f->types,&f->literals,&en);if(e)goto fail;
  E2I N=s.N,M=s.M,T=s.T;const E2I *ac=s.ac,*nodes=s.nodes,*cst=s.cst,*decl=f->structure.decl,*terms=s.terms,*first=f->structure.ast.first,*arity=f->structure.ast.arity,*lit=f->literals.literal,*binding=f->structure.token_binding,*rows=en.rows;E2I *arrays=f->literals.array,*element=f->literals.element;
  const E2I *initial_types=f->types.types;
  void*args[]={&N,&M,&T,&ac,&nodes,&cst,&decl,&terms,&first,&arity,&lit,&binding,&rows,&arrays,&element,&initial_types};
  e=r->launch(r->user,"ncc_e17z_enum_array_bounds",(unsigned)N,(unsigned)s.B,args);
  int er=e17z_enums_release(r,&en);if(!e)e=er;if(e)goto fail;
  E4Types final={0};e=e4_types_target(r,&s,&f->structure,f->literals.element,i->target_long_bytes,&final);if(e)goto fail;
  er=e4_types_release(r,&f->types);f->types=final;if(er){e=er;goto fail;}
 }

#undef STEP
 return 0;
fail:e17_front_release(r,f);return e;}
