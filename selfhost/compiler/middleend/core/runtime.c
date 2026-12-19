#include "runtime.h"
#include "compiler/middleend/constants_integer_fold/constants.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
int release_frontend_result(const E2Runtime*r,FrontendResult*f){if(!r||!f)return 1;int e=0,k;
#define DROP(n,field,fn) if(f->completed>=n){k=fn(r,&f->field);if(!e)e=k;}
 DROP(8,types,release_type_analysis);DROP(7,literals,release_literal_analysis);DROP(6,structure,release_syntax_structure);DROP(5,ast,release_resident_ast);DROP(4,partition,release_syntax_partition);DROP(3,token,release_token_structure);DROP(2,meta,release_token_metadata);DROP(1,lex,release_lexed_tokens);
#undef DROP
 memset(f,0,sizeof *f);return e;}
int run_resident_frontend(const E2Runtime*r,const FrontendInput*i,FrontendResult*f){if(!r||!i||!f||i->B<1||i->N<1||i->T<1||i->L<1||!i->source||!i->length||!i->lex_table||!i->meta_table||!i->prec||!i->imported)return 1;memset(f,0,sizeof *f);int e;
#define STEP(n,x) do{e=(x);if(e){if(getenv("NCC_LIBRARY_TRACE_DIR"))fprintf(stderr,"frontend stage %d failed (%d)\n",n,e);goto fail;}f->completed=n;}while(0)
 STEP(1,lex_source(r,i->B,i->N,i->T,i->K,i->P,i->length,i->source,i->lex_table,&f->lex));
 STEP(2,classify_tokens(r,i->N,i->source,&f->lex,i->imported,i->L,i->meta_table,&f->meta));
 STEP(3,analyze_token_structure(r,&f->lex,&f->meta,i->context?i->T+1:0,i->context,0,&f->token));
 STEP(4,partition_and_solve_regions(r,&f->lex,&f->meta,&f->token,&i->grammar,&i->forest,i->prec,i->context,&i->options,12,16,1,(int)i->options.window,&f->partition));
 STEP(5,build_resident_ast(r,f->partition.NC,f->partition.rows,f->partition.count,&f->lex,&f->meta,&f->ast));
 StructureAnalysisInput s={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
 STEP(6,analyze_syntax_structure(r,&s,&f->structure));
 STEP(7,analyze_literals_for_target(r,&s,&f->structure,&f->lex,i->N,i->source,i->target_long_bytes,&f->literals));
 STEP(8,analyze_types_for_target(r,&s,&f->structure,f->literals.element,i->target_long_bytes,&f->types));
 /* Resolve enum extents before the final type/layout pass. The initial type
  * pass supplies tag identities to the existing resident enum evaluator. */
 {EnumAnalysis en={0};e=analyze_enums(r,&s,&f->structure,&f->types,&f->literals,&en);if(e)goto fail;
  E2I N=s.N,M=s.M,T=s.T;const E2I *ac=s.ac,*nodes=s.nodes,*cst=s.cst,*decl=f->structure.decl,*terms=s.terms,*first=f->structure.ast.first,*arity=f->structure.ast.arity,*lit=f->literals.literal,*binding=f->structure.token_binding,*rows=en.rows;E2I *arrays=f->literals.array,*element=f->literals.element;
  const E2I *initial_types=f->types.types;
  void*args[]={&N,&M,&T,&ac,&nodes,&cst,&decl,&terms,&first,&arity,&lit,&binding,&rows,&arrays,&element,&initial_types};
  e=r->launch(r->user,"ncc_e17z_enum_array_bounds",(unsigned)N,(unsigned)s.B,args);
  int er=release_enum_analysis(r,&en);if(!e)e=er;if(e)goto fail;
  TypeAnalysis final={0};e=analyze_types_for_target(r,&s,&f->structure,f->literals.element,i->target_long_bytes,&final);if(e)goto fail;
  er=release_type_analysis(r,&f->types);f->types=final;if(er){e=er;goto fail;}
 }

#undef STEP
 return 0;
fail:release_frontend_result(r,f);return e;}
