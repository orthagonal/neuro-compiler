/* Production resource sizing. The only host reads below are scalar launch/
 * allocation metadata, never token contents, graphs, or optimization data. */
static E2I prod_max(E2I a,E2I b){return a>b?a:b;}
static E2I prod_round(E2I x,E2I a){return ((x+a-1)/a)*a;}
static int prod_read_scalar(IO*x,void*out,const void*dev,size_t n){int rc=x->rt->sync(x->rt->user);return rc?rc:e16_cuda_download(x->cuda,out,dev,n);}
static int prod_prepare(IO*x,const char*path,int win,void*base,E3Grammar g,E4ForestGrammar f,E5Options opts,const E2I*pow,E17Input*i,E17DCapacity*c,E17ADCompilation*prepared,E17BIPreprocess*pp){
 size_t bytes=0,limit=x->raw?524288:4000000;unsigned char*src=readfile(path,limit,&bytes);if(!src){fprintf(stderr,"source missing, empty or exceeds current %zu-byte input limit: %s\n",limit,path);return 1;}
 E2I N=(E2I)bytes;void*dsrc=NULL,*dl=NULL;int rc=0;
 if(x->raw){
  /* Source-only catalog is also used for macro files without includes. */
  size_t total=bytes;
  for(int k=0;k<x->headers;k++){size_t n=0;void*p=readfile(x->header_path[k],524288,&n);if(!p||total>524288-n){free(p);free(src);fprintf(stderr,"header catalog exceeds the current input limit\n");return 1;}free(p);total+=n;}
  x->source_cap=prod_max(4096,(E2I)total*8);if(x->source_cap>4000000)x->source_cap=4000000;
  rc=catalog(x,src,bytes,win,pp);free(src);src=NULL;if(rc){fprintf(stderr,"GPU preprocessing launch failed: %d\n",rc);return rc;}
  unsigned status=0;if(prod_read_scalar(x,&status,pp->status,4)||prod_read_scalar(x,&N,pp->length,8)||status||N<1||N>pp->capacity){fprintf(stderr,"GPU preprocessing rejected input (status=0x%x, length=%lld); missing header, unsupported macro, or capacity limit\n",status,(long long)N);return 1;}
  dsrc=pp->source;dl=pp->length;
 }else{dsrc=upload(x,src,bytes);dl=upload(x,&N,8);free(src);src=NULL;}
 if(!dsrc||!dl)return 1;
 const E2I*lex=(const E2I*)((uintptr_t)base+ASSET_lex),*meta=(const E2I*)((uintptr_t)base+ASSET_meta),*prec=(const E2I*)((uintptr_t)base+ASSET_prec);
 /* Exact token capacity is computed by the existing GPU lexer. The first
  * pass is just a sizing pass, using byte length as a safe token upper bound. */
 E3Lex sizing={0};E2I T=0;rc=e3_lex(x->rt,1,N,N,ASSET_K,ASSET_Q,dl,dsrc,lex,&sizing);if(rc){fprintf(stderr,"GPU lexer sizing failed: %d\n",rc);return rc;}
 rc=prod_read_scalar(x,&T,sizing.count,8);int cleanup=e3_lex_release(x->rt,&sizing);if(rc||cleanup||T<1||T>N||T>125000){fprintf(stderr,"lexer rejected input or current token bound exceeded (%lld)\n",(long long)T);return 1;}
 unsigned char*zero=calloc((size_t)T,1);if(!zero)return 1;void*di=upload(x,zero,(size_t)T);free(zero);if(!di)return 1;
 *i=(E17Input){1,N,T,ASSET_K,ASSET_Q,ASSET_L,dl,lex,meta,prec,dsrc,di,0,g,f,opts};i->target_long_bytes=win?4:8;
 E2I W=prod_max(128,prod_round(T<512?T:512,64)),maxW=prod_max(128,prod_round(T,64));if(maxW>16384)maxW=16384;
 E2I rows=prod_max(512,prod_round(2*T+128,512));if(rows>250000)rows=250000;E2I maxRows=prod_max(rows,prod_round(8*T+512,512));if(maxRows>250000)maxRows=250000;
 /* Grow the parser window and, if needed, the output row capacity when the GPU reports partition rejection.
  * Semantic errors are not retried or replaced with a different compiler. */
 for(;;){E5Options*o=&i->options;o->rows=rows;o->window=W;o->target=W/2;o->local_rows=8*W+1;o->chart=256*(W+1);o->edges=64*W;o->epochs=(int)(2*W+128);
  rc=e17ad_front_plan(x->rt,i,pow,prepared);if(rc){fprintf(stderr,"GPU frontend/Plan launch failed (%d) at parser window %lld\n",rc,(long long)W);return rc;}
  E2I part=0;if(prod_read_scalar(x,&part,prepared->front.partition.status,8))return 1;
  if(part==1)break;
  if(W>=maxW&&rows>=maxRows){fprintf(stderr,"GPU parser rejected the translation unit (window %lld, status %lld)\n",(long long)W,(long long)part);return 1;}
  rc=e17ad_release(x->rt,prepared);if(rc)return rc;
  if(W<maxW){W=W*2;if(W>maxW)W=maxW;}else{rows*=2;if(rows>maxRows)rows=maxRows;}
 }
 E2Plan*p=&prepared->plan.plan;E2I q[6]={0},b[3]={0};unsigned status=0;
 if(prod_read_scalar(x,&status,prepared->plan.status,4)||prod_read_scalar(x,q,p->counts,sizeof q))return 1;
 if(status||q[5]!=1||q[0]<1||q[0]>p->K||q[1]<1||q[1]>p->F||q[2]<1||q[2]>p->V||q[3]<1||q[3]>p->E||q[4]<0||q[4]>p->G){fprintf(stderr,"GPU semantic Plan rejected source (status=0x%x)\n",status);return 1;}
 if(q[0]>4096||q[1]>4096||q[2]>1000000||q[3]>1000000||q[4]>1000000){fprintf(stderr,"GPU Plan exceeds current backend capacity contract\n");return 1;}
 E2I*dev=upload(x,b,sizeof b);if(!dev)return 1;const E2I*blocks=p->blocks,*vp=p->vp,*edges=p->edges;void*args[]={q,q+1,q+2,q+4,&blocks,&vp,&edges,&dev};
 rc=x->rt->launch(x->rt->user,"ncc_prod_sizing",(unsigned)prod_max(q[0],q[4]),1,args);if(rc||prod_read_scalar(x,b,dev,sizeof b)||b[2]||b[0]<1||b[0]>1000000-q[3]||b[1]<0||b[1]>1000000){fprintf(stderr,"GPU SSA capacity computation failed\n");return 1;}
 /* Use actual logical counts as static host launch bounds. LC is exact;
  * P is a proven upper bound (all incoming edges, including non-phi edges).
  * Keep allocation headroom for subsequent learned lowering. */
 E2I C=b[0]+q[3],O=prod_max(256,4*C),M=prod_max(512,8*C),S=prod_max(256,4*C),TXT=15*M,OBJ=prod_max(65536,2*TXT+128*(q[1]+prepared->front.ast.N+S)+4096);
 if(O>1000000||M>2000000||TXT>32000000||OBJ>64000000||q[0]*((3*C+31)/32)>32000000){fprintf(stderr,"automatic lowering capacities exceed current runtime bounds\n");return 1;}
 *c=(E17DCapacity){q[0],q[1],q[2],q[3],prod_max(1,q[4]),b[0],prod_max(1,b[1]),O,S,M,TXT,OBJ,64};
 printf("Automatic GPU Plan: tokens=%lld functions=%lld blocks=%lld values=%lld events=%lld edges=%lld local_cells=%lld phi_capacity=%lld parser_window=%lld\n",T,q[1],q[0],q[2],q[3],q[4],b[0],c->P,W);
 return 0;
}
