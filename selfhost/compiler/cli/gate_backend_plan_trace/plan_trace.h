/* Explicit Plan-only diagnostic adapter. No compiler decisions are made here. */
typedef struct {const E2Runtime *base; IO *io; const char *dir; struct {void*p;size_t bytes;} a[4096]; size_t used; int failed;} PlanTrace;
static int pt_alloc(void*u,void**p,size_t n){PlanTrace*t=u;int rc=t->base->alloc(t->base->user,p,n);if(!rc){if(t->used>=LEN(t->a)){t->base->release(t->base->user,*p);*p=NULL;return 1;}t->a[t->used].p=*p;t->a[t->used++].bytes=n;}return rc;}
static int pt_release(void*u,void*p){PlanTrace*t=u;int rc=t->base->release(t->base->user,p);if(!rc)for(size_t i=0;i<t->used;i++)if(t->a[i].p==p){t->a[i]=t->a[--t->used];break;}return rc;}
static int pt_copy(void*u,void*d,const void*s,size_t n){PlanTrace*t=u;return t->base->copy(t->base->user,d,s,n);}
static int pt_sync(void*u){PlanTrace*t=u;return t->base->sync(t->base->user);}
static size_t pt_size(PlanTrace*t,const void*p){uintptr_t v=(uintptr_t)p;for(size_t i=0;i<t->used;i++){uintptr_t b=(uintptr_t)t->a[i].p;if(v>=b&&v-b<t->a[i].bytes)return t->a[i].bytes-(size_t)(v-b);}return 0;}
static const struct {const char*name,*sig;int status;} pt_kernels[]={
 {"ncc_e17v_aux","888RRRRRRRRRRRRRRRRRRRRWWWWW88RRRRRR",27},
 {"ncc_e17q_storage_join","88RRRRRRWW",9},
 {"ncc_e17q_designator","8RRW88RRRRRRRRRW",3},
 {"ncc_e17q_cast_slot","88RRRRWWWW",9},
 {"ncc_e17q_agg_check","8RRRRRRRRWWW",11},
 {"ncc_e17ae_design_slots","88RRRRRWWWW",10},
 {"ncc_e17ae_direct_scatter","88RRRRRRRWWW",11},
 {"ncc_e17ae_emit","888RRRRRRRRRRRRRRRRWWWWWWWWWW",28},
 {"ncc_e17ae_mask","8RRRRRRRRRRWWWW",14},
 {"ncc_e17ae_args","8RRRRRRRRRRRRRRWW",16},
 {"ncc_e17ae_slots","88RRRRRWWWW",10},
 {"ncc_e17ae_scatter","88RRRRRRRWWW",11},
 {"ncc_e17ae_call_check","8RRRRRRRRRRRRRRWWWRRR",17},
 {"ncc_e17c_plan_upstream","RRRRRRRW",7},
 {"ncc_e17ad_plan_masks","8RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRWWWWWWWWRR",51},
 {"ncc_e17af_gate","88RRRRRRRRRRRRRRRRW",18},
 {"ncc_e17af_edges","88RRRRWRRW",9},
 {"ncc_e17b_sig_output","8RRRRRRRRRWW",11},
};
static int pt_write(FILE*f,const void*p,size_t n){return fwrite(p,1,n,f)!=n;}
/* Format: magic, lanes/batch/argcount, then per argument kind, uint64 size,
 * data for scalar and readonly input only. Mutable arrays are allocated anew
 * by offline diagnostic replay. Never used to publish a compiler result. */
static int pt_dump(PlanTrace*t,const char*name,const char*sig,unsigned lanes,unsigned batch,void**args){
 char path[4096];int z=snprintf(path,sizeof path,"%s/trace_%s.bin",t->dir,name);if(z<0||(size_t)z>=sizeof path)return 1;
 FILE*f=fopen(path,"wb");if(!f)return 1;uint32_t h[3]={lanes,batch,(uint32_t)strlen(sig)};int rc=pt_write(f,"NCCTRC01",8)||pt_write(f,h,sizeof h);
 for(size_t i=0;!rc&&sig[i];i++){
  char kind=sig[i];const void*p=args[i];uint64_t size=kind=='8'?8:kind=='4'?4:0;
  if(kind=='R'||kind=='W'){memcpy(&p,args[i],sizeof p);size=pt_size(t,p);if(!size||size>536870912u){fprintf(stderr,"trace unavailable %s arg %zu size=%llu\n",name,i,(unsigned long long)size);rc=1;break;}}
  rc=pt_write(f,&kind,1)||pt_write(f,&size,8);if(rc||kind=='W')continue;
  if(kind=='R'){unsigned char*data=malloc((size_t)size);if(!data){rc=1;break;}rc=cuda_download(t->io->cuda,data,p,(size_t)size)||pt_write(f,data,(size_t)size);free(data);}else rc=pt_write(f,p,(size_t)size);
 }
 if(fclose(f))rc=1;if(rc)remove(path);else fprintf(stderr,"Plan trace saved %s\n",name);return rc;
}
static int pt_launch(void*u,const char*name,unsigned lanes,unsigned batch,void**args){PlanTrace*t=u;size_t i=0;for(;i<LEN(pt_kernels);i++)if(!strcmp(name,pt_kernels[i].name))break;
 if(i==LEN(pt_kernels)||batch!=1)return t->base->launch(t->base->user,name,lanes,batch,args);
 unsigned before=0,after=0;const void*status=NULL;memcpy(&status,args[pt_kernels[i].status],sizeof status);
 if(pt_size(t,status)<sizeof before||t->base->sync(t->base->user)||cuda_download(t->io->cuda,&before,status,sizeof before)){t->failed=1;return t->base->launch(t->base->user,name,lanes,batch,args);}
 int rc=t->base->launch(t->base->user,name,lanes,batch,args);if(rc)return rc;
 if(t->base->sync(t->base->user)||cuda_download(t->io->cuda,&after,status,sizeof after)){t->failed=1;return rc;}
 fprintf(stderr,"Plan trace %s status 0x%x -> 0x%x\n",name,before,after);
 int all=getenv("NCC_PLAN_TRACE_ALL")&&*getenv("NCC_PLAN_TRACE_ALL");
 int key=all||(!strcmp(name,"ncc_e17ad_plan_masks")&&(after&8))||(!strcmp(name,"ncc_e17ae_emit")&&(after&128))||(!strcmp(name,"ncc_e17af_edges")&&(after&512))||(!strcmp(name,"ncc_e17b_sig_output")&&after);
 if((after&~before)||key)if(pt_dump(t,name,pt_kernels[i].sig,lanes,batch,args))t->failed=1;
 return rc;
}

static int pt_front_plan(IO*x,const FrontendInput*i,const E2I*pow,PlannedSourceCompilation*p){
 const char*dir=getenv("NCC_PLAN_TRACE_DIR");if(!dir||!*dir)return build_frontend_plan(x->rt,i,pow,p);
 PlanTrace*t=calloc(1,sizeof *t);if(!t){fprintf(stderr,"Plan trace allocation unavailable; compiling normally\n");return build_frontend_plan(x->rt,i,pow,p);}
 t->base=x->rt;t->io=x;t->dir=dir;E2Runtime proxy=*x->rt;proxy.user=t;proxy.alloc=pt_alloc;proxy.release=pt_release;proxy.copy=pt_copy;proxy.launch=pt_launch;proxy.sync=pt_sync;proxy.read_capacity=NULL;proxy.read_bytes=NULL;
 int rc=build_frontend_plan(&proxy,i,pow,p);fprintf(stderr,"Plan trace capture %s\n",t->failed?"incomplete":"complete");free(t);return rc;
}
