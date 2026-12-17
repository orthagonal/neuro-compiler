/* Explicit diagnostic-only snapshot; never participates in compilation. */
static int ssa_trace_write(IO*x,const char*dir,const char*name,const void*dev,size_t bytes){
 char path[4096];int n=snprintf(path,sizeof path,"%s/%s",dir,name);if(n<0||(size_t)n>=sizeof path||!dev||!bytes||bytes>128u*1024u*1024u)return 1;
 void*buf=malloc(bytes);if(!buf)return 1;int rc=e16_cuda_download(x->cuda,buf,dev,bytes);if(!rc){FILE*f=fopen(path,"wb");if(!f)rc=1;else {rc=fwrite(buf,1,bytes,f)!=bytes;if(fclose(f))rc=1;}}free(buf);if(rc)remove(path);return rc;
}
static int ssa_trace_failure(IO*x,const E17AUSource*u,const E2I counts[8]){
 const char*dir=getenv("NCC_SSA_TRACE_DIR");if(!dir||!*dir)return 0;
 const E2Plan*p=e17au_source_plan(u);const E2FinalSSA*f=e17au_source_final(u);const E17ADCompilation*a=e17au_source_compilation(u);
 if(!p||!f||!a||p->B!=1||f->ssa.B!=1)return 1;
 E2I c[6],nt=0,na=0;if(e16_cuda_download(x->cuda,c,p->counts,sizeof c)||e16_cuda_download(x->cuda,&nt,a->front.lex.count,8)||e16_cuda_download(x->cuda,&na,a->front.ast.count,8))return 1;
 E2I n=counts[0],nl=counts[1],np=counts[4];
 if(c[0]<1||c[0]>p->K||c[1]<1||c[1]>p->F||c[2]<1||c[2]>p->V||c[3]<1||c[3]>p->E||c[4]<0||c[4]>p->G||c[5]<1||c[5]>p->A||n<1||n>f->ssa.C||nl<0||nl+c[3]!=n||np<0||np>f->ssa.P||nt<1||nt>a->front.lex.T||na<1||na>a->front.ast.N)return 1;
 int rc=0;
 #define SNAP(name,ptr,bytes) do {if((bytes)>0&&ssa_trace_write(x,dir,name,ptr,(size_t)(bytes)))rc=1;}while(0)
 SNAP("ssa_plan_counts.i64",p->counts,6*8);SNAP("ssa_plan_blocks.i64",p->blocks,c[0]*4*8);SNAP("ssa_plan_events.i64",p->ev,c[3]*7*8);SNAP("ssa_plan_args.i64",p->args,c[3]*32*8);SNAP("ssa_plan_targets.i64",p->targets,c[3]*2*8);SNAP("ssa_plan_mem.i64",p->mem,c[3]*8);SNAP("ssa_plan_order.i64",p->order,c[3]*8);SNAP("ssa_plan_vp.i64",p->vp,(c[1]+1)*8);SNAP("ssa_plan_vt.i64",p->vt,c[2]*8);SNAP("ssa_plan_origins.i64",p->origins,c[1]*8);SNAP("ssa_plan_edges.i64",p->edges,c[4]*2*8);
 SNAP("ssa_counts.i64",f->ssa.counts,8*8);SNAP("ssa_rows.i64",f->ssa.rows,n*7*8);SNAP("ssa_rep.i64",f->rep,n*8);SNAP("ssa_phi.i64",f->ssa.phi,np*3*8);SNAP("ssa_reach.u8",f->reach,c[0]);SNAP("ssa_accepted.u8",f->accepted,c[5]);
 SNAP("ssa_lex.i64",a->front.lex.rows,nt*4*8);SNAP("ssa_ast.i64",a->front.ast.nodes,na*9*8);
 #undef SNAP
 fprintf(stderr,"SSA failure snapshot %s\n",rc?"incomplete":"complete");return rc;
}
