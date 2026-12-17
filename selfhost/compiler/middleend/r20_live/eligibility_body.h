/* Include after kernels.h. Same scalar legality predicates for device and
 * offline qualification. No heuristic optimization selection. */
#include "eligibility.h"
R20_FN int r20_sem_type(const I *t,I ty,int parameter){return t[0]==1&&t[1]==ty&&(t[3]==0||(parameter&&t[3]==1));}
R20_FN int r20_sem_signature(R20ISemantic v,I def,I ac,I ty,I arity,int definition){
 if(!r20_ref(def,ac))return 0;
 const I *g=v.sig+10*def,*t=v.types+9*def,*a=v.nodes+9*def;
 if(a[0]!=21||a[4]!=0||g[0]!=1||g[2]!=1||g[3]!=1||g[4]!=0||g[5]!=0||g[6]!=0||g[8]!=arity||!r20_sem_type(t,ty,0))return 0;
 if(definition&&(g[1]!=1||g[9]!=def||!r20_ref(v.decl[11*def+7],ac)))return 0;
 I lo=v.parameter_ptr[def],hi=v.parameter_ptr[def+1];
 if(lo<0||hi<lo||hi>v.N||hi-lo!=arity)return 0;
 for(I k=0;k<arity;k++){I p=v.parameter_order[lo+k];if(!r20_ref(p,ac)||v.nodes[9*p]!=31||v.nodes[9*p+4]!=def||v.sig[10*p+6]!=1||v.sig[10*p+7]!=k||!r20_sem_type(v.types+9*p,ty,1))return 0;}
 return 1;
}
/* One certificate for the exact (site, recipe, function) proposal. Use only
 * same-unit static C17 definitions with a checked direct identifier binding,
 * ordinary 32/64-bit unsigned integer ABI, and exact fixed argument count.
 * Source profile: E17AU C17 frontend has no instrumentation/alternate ABI
 * lowering. The subsequent full-body match rejects all non-recipe effects. */
R20_FN B r20_eligibility(E2SSA s,R20ISemantic v,const I *proposal,I f){
 if(s.B!=1||s.producer[0]||v.plan_status[0]||v.signature_status[0])return R20I_INVALID_UNIT;
 const I *c=s.counts;I n=c[0],ac=*v.ast_count,site=proposal[0],id=proposal[1];
 if(n<1||n>s.C||c[1]<0||c[1]>n||c[7]<1||c[7]>s.F||ac<1||ac>v.N||v.plan_counts[1]!=c[7])return R20I_INVALID_UNIT;
 if(f>=c[7]||site<c[1]||!r20_ref(site,n)||!s.live[site]||s.rows[7*site]!=OP_call||s.call[site]!=f)return R20I_INELIGIBLE;
 const R20Recipe *q=r20_recipe_by_phase_id(id);
 if(!q)return R20I_NO_RECIPE;
 const I *r=s.rows+7*site;I caller=r[3],def=v.origins[f],origin=r[4];
 if(!r20_ref(caller,c[7])||caller==f||r[1]!=q->type||r[6]!=-1||s.targets[2*site]!=-1||s.targets[2*site+1]!=-1||!r20_ref(origin,ac))return R20I_INVALID_SITE;
 if(!r20_ref(def,ac)||v.fn_bind[f]!=0||v.sig[10*def+3]!=1)return R20I_LINKAGE;
 if(r[5]!=def||!r20_sem_signature(v,def,ac,q->type,q->arity,1))return R20I_SIGNATURE;
 /* Recheck source call expression and reference resolution, not just a
  * function name or numeric function ID. A prototype may be the reference. */
 const I *x=v.info+14*origin;
 if(x[0]!=1||x[1]!=6||x[3]<1||v.expr[8*origin+1]!=q->type||v.decl[11*origin+9]!=v.origins[caller])return R20I_CALL_BINDING;
 I callexpr=x[4];if(!r20_ref(callexpr,ac)||v.nodes[9*callexpr]!=14)return R20I_CALL_BINDING;
 const I *ref=v.reference+3*callexpr;I decl=ref[1];
 if(!r20_ref(decl,ac)||ref[0]!=1||ref[2]!=0||v.sig[10*decl+9]!=def)return R20I_CALL_BINDING;
 if(!r20_sem_signature(v,decl,ac,q->type,q->arity,0))return R20I_SIGNATURE;
 for(I k=0;k<32;k++){I a=s.args[32*site+k];if(k>=q->arity){if(a!=-1)return R20I_ARGUMENT;continue;}if(!r20_ref(a,n)||!s.live[a]||s.rows[7*a+1]!=q->type||s.rows[7*a+3]!=caller)return R20I_ARGUMENT;}
 return R20I_ELIGIBLE;
}
/* Targeted dominance proof. The first bit is reachability from an entry;
 * the second is reachability avoiding the definition block. Both use the
 * same packed live CFG. A proof needs bit 1 and absence of bit 2 at the use.
 * This is deterministic legality, not an optimization rule. */
typedef struct {I nblock,nedge,defblock,useblock,fn;} R20Dom;
R20_FN int r20_dom_prepare(E2SSA s,const I *proposal,I batch,I which,R20Dom *d){
 const I *c=s.counts+8*batch,*r=s.rows+7*s.C*batch,*a=s.args+32*s.C*batch,*m=s.mem+s.C*batch,*bl=s.blocks+4*s.K*batch;
 I site=proposal[2*batch],n=c[0];const B *live=s.live+s.C*batch;
 if(s.producer[batch]||n<1||n>s.C||c[2]<1||c[2]>s.K||c[2]>4096||c[5]<0||c[5]>s.G||!r20_ref(site,n)||!live[site]||r[7*site]!=OP_call)return 0;
 I value=which==2?m[site]:a[32*site+which];
 if(!r20_ref(value,n)||value==site||!live[value]||r[7*value]==OP_undef)return 0;
 I db=r[7*value+2],ub=r[7*site+2],fn=r[7*site+3];
 if(!r20_ref(db,c[2])||!r20_ref(ub,c[2])||db==ub||fn!=r[7*value+3]||bl[4*db]!=fn||bl[4*ub]!=fn||!s.edges)return 0;
 d->nblock=c[2];d->nedge=c[5];d->defblock=db;d->useblock=ub;d->fn=fn;return 1;
}
R20_FN unsigned r20_dom_seed(const I *bl,R20Dom d,I i){return bl[4*i]==d.fn&&bl[4*i+2]==1?(i==d.defblock?1u:3u):0u;}
R20_FN int r20_dom_edge(const I *bl,R20Dom d,I a,I z){return r20_ref(a,d.nblock)&&r20_ref(z,d.nblock)&&bl[4*a]==bl[4*z];}
R20_FN unsigned r20_dom_step(R20Dom d,I z,unsigned old){return z==d.defblock?old&1u:old;}
R20_FN int r20_dom_result(R20Dom d,const unsigned *reach){return (reach[d.defblock]&1u)!=0 && reach[d.useblock]==1u;}
