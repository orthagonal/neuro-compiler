static int e17ad_plan(const E2Runtime*rt,const StructureAnalysisInput*i,
    const SyntaxStructure*s,const TypeAnalysis*t,const LiteralAnalysis*l,const FunctionSignatureAnalysis*sig,
    const RecordLayoutAnalysis*layout,const MemberExpressionAnalysis*x,const StaticDataAnalysis*st,
    const ArrayAnalysis*mat,const FunctionPointerAnalysis*fps,const I*extra,const I*readonly,
    const I*semantic,const I*sw,const I*term,const I*nr,I S,
    const I*lex,const unsigned char*src,ExpressionPlan*out){
    if(!rt||!i||!s||!t||!l||!sig||!layout||!x||!out||i->B<1||i->B>65535||i->N<1||i->T<1||i->T>4000000||i->N>250000/i->B)return 1;
    memset(out,0,sizeof *out);
    E2Result*r=&out->storage;
    I B=i->B,N=i->N,T=i->T,M=i->M,IC=64,E=11*N+6*IC,K=5*N,one=1;
    const I*ac=i->ac,*tc=i->tc,*nodes=i->nodes,*terms=i->terms,*decl=s->decl,*reference=s->reference,*prior=s->prior,*types=t->types,*info=x->info,*expr=x->rows,*member=x->member,*first=s->ast.first,*next=s->ast.next,*arrays=l->array,*lr=layout->rows,*desc=i->desc,*cst=i->cst,*signatures=sig->rows,*parameter_order=sig->parameter_order,*parameter_ptr=sig->parameter_ptr;
    const U*expr_status=x->status,*static_status=st->status;
    const I*glob=st->rows,*matrix=mat->rows,*mtab=mat->table,*msize=mat->size,*mcount=mat->count;
    U z=0,*status=out->status=PTR(U,B);
    if(getenv("NCC_PLAN_STAGE_DUMP_DIR")){
        diag_rt=rt;
        diag_status=status;
        diag_last=0;
    }
    I*counts=PTR(I,B*6),*meta=PTR(I,B*N),*fk=PTR(I,B*N),*vk=PTR(I,
        B*N),*sorted=PTR(I,B*2*E),*tmp=PTR(I,B*2*E),*ptmp=PTR(I,
        B*2*E),*fp=PTR(I,B*N),*varp=PTR(I,B*N),*fid=PTR(I,B*N),*vid=PTR(I,
        B*N),*vc=PTR(I,B*N),*vp=PTR(I,B*(N+1)),*ref=PTR(I,B*N),*ctx=PTR(I,
        B*N),*flags=PTR(I,B*N),*local=PTR(I,B*N),*own=PTR(I,B*N),*q=PTR(I,
        B*(2*N+1)),*q2=PTR(I,B*(2*N+1)),*dist=PTR(I,B*(2*N+1)),*d2=PTR(I,
        B*(2*N+1)),*dfs=PTR(I,B*N*2),*f2=PTR(I,B*N),*n2=PTR(I,B*N),*store=PTR(I,
        B*N),*kids=PTR(I,B*2*N),*returns=PTR(I,B*N),*last=PTR(I,
        B*N),*rend=PTR(I,B*N),*value=PTR(I,B*N),*slots=PTR(I,B*E*7),*keys=PTR(I,
        B*E),*perm=PTR(I,B*E),*rank=PTR(I,B*E),*blocks=PTR(I,B*K*4),*vt=PTR(I,
        B*N),*origins=PTR(I,B*N),*ev=PTR(I,B*E*7),*args=PTR(I,B*E*32),*targets=PTR(I,
        B*E*2),*mem=PTR(I,B*E),*order=PTR(I,B*E),*edges=PTR(I,B*2*E*2),*ve=out->value_event=PTR(I,B*N);
    RUN(ncc_e2_fill_u,1,B,&one,&z,&status);
    fill(rt,r,B,6,0,counts);
    fill(rt,r,B,N,0,vc);
    fill(rt,r,B,N,0,returns);
    fill(rt,r,B,N,-1,last);
    fill(rt,r,B,N,-1,rend);
    /* Resolve AST context and traversal order. */
    RUN(ncc_e17s_context_seed,N,B,&N,&ac,&nodes,&q);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*a=q;
        q=q2;
        q2=a;
    }
    RUN(ncc_e17s_context,N,B,&N,&ac,&nodes,&info,&q,&ctx);
    RUN(ncc_e17s_reorder,N,B,&N,&ac,&nodes,&info,&expr,&first,&next,&store,&f2,&n2,&kids);
    RUN(ncc_e17c_dfs_seed,2*N+1,B,&N,&ac,&nodes,&f2,&n2,&q,&dist);
    for(I j=1;j<=2*N+1;j*=2){
        RUN(ncc_e17c_dfs_step,2*N+1,B,&N,&q,&dist,&q2,&d2);
        I*a=q;
        q=q2;
        q2=a;
        a=dist;
        dist=d2;
        d2=a;
    }
    RUN(ncc_e17c_dfs_output,N,B,&N,&ac,&dist,&dfs);
    /* Index declarations and resolve references. */
    RUN(ncc_e17s_plan_decl,N,B,&N,&ac,&nodes,&decl,&dfs,&glob,&meta,&fk,&vk,&counts);
    RUN(ncc_e17ah_decls,N,B,&N,&ac,&decl,&info,&expr,&dfs,&semantic,&meta,&vk,&counts);
    sort(rt,r,B,N,fk,sorted,fp,tmp,ptmp);
    sort(rt,r,B,N,vk,sorted,varp,tmp,ptmp);
    RUN(ncc_e17c_plan_inverse,N,B,&N,&fp,&varp,&fid,&vid);
    RUN(ncc_e17ah_variables,N,B,&N,&meta,&decl,&fid,&vc);
    I*a=vc,*b=tmp;
    int mode=0;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&a,&b);
        I*c=a;
        a=b;
        b=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&a,&vp);
    RUN(ncc_e17s_ref,N,B,&N,&ac,&decl,&reference,&expr,&meta,&nodes,&info,&types,&lr,&ctx,&glob,&ref);
    RUN(ncc_e17ae_ref,N,B,&N,&ac,&decl,&reference,&expr,&meta,&ref);
I*sep=PTR(I,B*N),*owner=PTR(I,B*N),*argc=PTR(I,B*N),*start=PTR(I,
        B*N),*ordinal=PTR(I,B*N),*cast=PTR(I,B*N*2),*aperm=PTR(I,
        B*N),*arank=PTR(I,B*N);
    fill(rt,r,B,N,0,argc);
    fill(rt,r,B,N,-1,start);
    /* Resolve call ownership, arguments and conversions. */
    RUN(ncc_e17i_call_seed,N,B,&N,&M,&ac,&nodes,&info,&desc,&cst,&sep,&q);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17ae_call_owner,N,B,&N,&ac,&nodes,&info,&reference,&expr,&dfs,&sep,&q,&owner,&fk);
    sort(rt,r,B,N,fk,sorted,aperm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,N,B,&N,&aperm,&arank);
    RUN(ncc_e17i_call_count,N,B,&N,&sep,&owner,&aperm,&argc,&start);
    I*ind=PTR(I,B*N),*cal=PTR(I,B*N),*call=PTR(I,B*N),*formal=PTR(I,B*N),*vari=PTR(I,B*N),*indcast=PTR(I,B*N*2);
    const I*ftab=fps->table,*fvar=fps->variadic,*fcount=fps->count,*fqual=fps->qualifiers;
    RUN(ncc_e17ae_candidates,N,B,&N,&info,&expr,&ind,&cal);
    RUN(ncc_e17ae_mask,N,B,&N,&ind,&cal,&argc,&expr,&ftab,&fvar,&fcount,&mtab,&msize,&mcount,&call,&formal,&vari,&status);
    RUN(ncc_e17ae_call_check,N,B,&N,&sep,&owner,&arank,&start,
        &argc,&info,&expr,&types,&reference,&signatures,&parameter_order,
        &parameter_ptr,&ind,&readonly,&ordinal,&cast,&status,&mtab,
        &msize,&mcount);
    RUN(ncc_e17ae_args,N,B,&N,&owner,&ordinal,&cal,&argc,
        &call,&formal,&vari,&expr,&ftab,&fqual,&readonly,&mtab,&msize,
        &mcount,&indcast,&status);
    RUN(ncc_e17ae_merge_cast,N,B,&N,&owner,&call,&indcast,&cast);
    I*strip=PTR(I,B*N),*target=PTR(I,B*N),*stored=PTR(I,B*N),*addr=PTR(I,B*N),*addr_ref=PTR(I,B*N);
    fill(rt,r,B,N,0,addr_ref);
    /* Resolve address and storage references. */
    RUN(ncc_e17q_strip,N,B,&N,&ac,&info,&strip);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&strip,&q2);
        I*c=strip;
        strip=q2;
        q2=c;
    }
    RUN(ncc_e17q_addr_keys,N,B,&N,&T,&ac,&info,&decl,&reference,&strip,&fk,&target);
    sort(rt,r,B,N,fk,sorted,arank,tmp,ptmp);
    RUN(ncc_e17q_storage_join,N,B,&N,&T,&meta,&decl,&types,&arrays,&lr,&sorted,&stored,&status);
    RUN(ncc_e17s_addr_refs,N,B,&N,&target,&reference,&decl,&types,&lr,&arrays,&stored,&glob,&addr,&addr_ref);
    I*ic=PTR(I,B*N),*icp=PTR(I,B*(N+1)),*initowners=PTR(I,B*IC*2);
    RUN(ncc_e17v_init_counts,N,B,&N,&meta,&info,&types,&arrays,&lr,&matrix,&ic);
I *fc=PTR(I,B*N),*un=PTR(I,B*N),*limit=PTR(I,B*N),*afp=PTR(I,
        B*(N+1)),*afperm=PTR(I,B*N),*afrank=PTR(I,B*N),*leafcount=PTR(I,
        B*N),*leafok=PTR(I,B*N),*sum=PTR(I,B*N),*bad=PTR(I,B*N),*aprefix=PTR(I,
        B*(N+1)),*general=PTR(I,B*N),*shape=PTR(I,B*N*3),*shape2=PTR(I,
        B*N*3),*aggbrace=PTR(I,B*N),*aggleaf=PTR(I,B*N);
    const I*fields=layout->fields,*tags=t->tags,*arity=s->ast.arity,*trank=s->ast.rank,*inv=s->ast.sorted;
    fill(rt,r,B,N,0,fc);
    fill(rt,r,B,N,0,un);
    /* Bound aggregate initialization and determine initializer shape. */
    RUN(ncc_e17q_agg_keys,N,B,&N,&M,&ac,&nodes,&desc,&cst,&tags,&fields,&fk,&fc,&un);
    sort(rt,r,B,N,fk,sorted,afperm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,N,B,&N,&afperm,&afrank);
    RUN(ncc_e17q_agg_limit,N,B,&N,&fc,&un,&limit);
    I *aa=fc,*ab=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&aa,&ab);
        I*c=aa;
        aa=ab;
        ab=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&aa,&afp);
    fill(rt,r,B,N,0,leafcount);
    fill(rt,r,B,N,0,leafok);
    for(int round=0;round<8;round++){
        fill(rt,r,B,N,0,sum);
        fill(rt,r,B,N,0,bad);
        RUN(ncc_e17q_agg_reduce,N,B,&N,&fields,&types,&arrays,&lr,&afp,&afrank,&limit,&leafcount,&leafok,&sum,&bad);
        RUN(ncc_e17q_agg_finish,N,B,&N,&lr,&sum,&bad,&leafcount,&leafok);
    }
    RUN(ncc_e17q_agg_weights,N,B,&N,&fields,&types,&arrays,&afp,&afperm,&limit,&leafcount,&fk);
    aa=fk;
    ab=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&aa,&ab);
        I*c=aa;
        aa=ab;
        ab=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&aa,&aprefix);
    RUN(ncc_e17q_agg_candidate,N,B,&N,&meta,&info,&types,&arrays,&lr,&leafcount,&leafok,&general,&ic);
    RUN(ncc_e17q_agg_seed,N,B,&N,&ac,&nodes,&first,&arrays,&general,&shape);
    for(int round=0;round<9;round++){
        RUN(ncc_e17q_agg_step,N,B,&N,&T,&S,&ac,&nodes,&first,&arity,&trank,&types,&arrays,&afp,&afperm,&limit,&lex,&src,&shape,&shape2);
        I*c=shape;
        shape=shape2;
        shape2=c;
    }
    RUN(ncc_e17q_agg_check,N,B,&N,&ac,&nodes,&arity,&types,&arrays,&limit,&expr,&shape,&aggbrace,&aggleaf,&status);
    copy(rt,r,sorted,ic,(size_t)B*N*8);
    I*ia=sorted,*ib=tmp;
    for(I step=1;step<N;step*=2){
        RUN(ncc_e2_scan,N,B,&N,&step,&mode,&ia,&ib);
        I*c=ia;
        ia=ib;
        ib=c;
    }
    RUN(ncc_e2_exclusive,N+1,B,&N,&ia,&icp);
    const I*cc=i->cc;
    I*has=PTR(I,B*N);
    fill(rt,r,B,N,0,has);
    const I*literal=l->literal;
    RUN(ncc_e17q_designator,M,B,&M,&cc,&cst,&status,&N,&T,&ac,&nodes,&desc,&arrays,&ic,&general,&matrix,&terms,&literal,&has);
    const I*labels=s->labels;
    I*prev=PTR(I,B*N),*tail=PTR(I,B*N),*loop=PTR(I,B*N),*cf=PTR(I,B*N),*dead=PTR(I,B*K);
    fill(rt,r,B,N,-1,prev);
    fill(rt,r,B,N,-1,tail);
    fill(rt,r,B,K,0,dead);
    /* Compute control-flow and designator masks. */
    RUN(ncc_e17af_seed,N,B,&N,&ac,&nodes,&next,&prev,&tail,&loop);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&loop,&q2);
        I*c=loop;
        loop=q2;
        q2=c;
    }
    RUN(ncc_e17af_flags,N,B,&N,&ac,&nodes,&decl,&info,&sw,&labels,&loop,&cf);
    I*dot=PTR(I,B*N),*mut=PTR(I,B*N*6),*mut_lhs=PTR(I,B*N);
    fill(rt,r,B,N,0,mut_lhs);
    RUN(ncc_e17ag_dot_seed,N,B,&N,&info,&dot);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&dot,&q2);
        I*c=dot;
        dot=q2;
        q2=c;
    }
    RUN(ncc_e17ag_masks,N,B,&N,&M,&ac,&info,&expr,&desc,
        &cst,&types,&reference,&ref,&arrays,&glob,&stored,&strip,
        &readonly,&dot,&member,&lr,&ctx,&mut,&mut_lhs);
    RUN(ncc_e17ad_plan_masks,N,B,&N,&ac,&nodes,&decl,&types,
        &reference,&prior,&arrays,&lr,&member,&ctx,&signatures,&info,
        &expr,&dfs,&meta,&ref,&fid,&vid,&vp,&store,&kids,&argc,&sep,
        &owner,&stored,&addr,&addr_ref,&ic,&aggbrace,&shape,&glob,
        &matrix,&mtab,&msize,&mcount,&semantic,&extra,&call,&cf,
        &mut,&mut_lhs,&readonly,&dot,&flags,&local,&own,&q,&returns,
        &last,&rend,&status,&tags,&strip);
    RUN(ncc_e17ag_values,N,B,&N,&nodes,&info,&expr,&mut,&flags,&own);
    RUN(ncc_e17ah_values,N,B,&N,&flags,&own);
    I spw=T+1,*marks=PTR(I,B*spw),*cover=PTR(I,B*spw);
    fill(rt,r,B,spw,0,marks);
    /* Resolve declaration and variadic scope marks. */
    RUN(ncc_e17s_spec_marks,N,B,&N,&M,&T,&signatures,&glob,&decl,&cst,&marks);
    for(I j=1;j<spw;j*=2){
        RUN(ncc_e2_scan,spw,B,&spw,&j,&mode,&marks,&cover);
        I*c=marks;
        marks=cover;
        cover=c;
    }
    I *vmarks=PTR(I,B*spw),*vcover=PTR(I,B*spw);
    fill(rt,r,B,spw,0,vmarks);
    RUN(ncc_e17ao_variadic_marks,N,B,&N,&M,&T,&signatures,&decl,&nodes,&types,&fvar,&fcount,&cst,&vmarks);
    for(I j=1;j<spw;j*=2){
        RUN(ncc_e2_scan,spw,B,&spw,&j,&mode,&vmarks,&vcover);
        I*c=vmarks;
        vmarks=vcover;
        vcover=c;
    }
    RUN(ncc_e17af_gate,N>T?N:T,B,&N,&T,&ac,&tc,&terms,&counts,
        &nodes,&decl,&next,&types,&term,&flags,&sw,&loop,&expr_status,
        &static_status,&marks,&vmarks,&status);
    for(I j=1;j<=N;j*=2){
        RUN(ncc_e17c_jump,N,B,&N,&q,&q2);
        I*c=q;
        q=q2;
        q2=c;
    }
    RUN(ncc_e17c_plan_value,N,B,&N,&expr,&flags,&q,&own,&value);
    /* Collect and order plan slots. */
    RUN(ncc_e17u_slots,N,B,&N,&E,&info,&expr,&types,&reference,
        &decl,&dfs,&flags,&local,&value,&kids,&signatures,&arrays,
        &lr,&member,&glob,&matrix,&msize,&slots,&keys,&counts);
    RUN(ncc_e17ag_slots,N,B,&N,&E,&info,&expr,&reference,&dfs,&mut,&local,&value,&glob,&slots,&keys,&counts);
    RUN(ncc_e17ae_design_slots,N,B,&N,&E,&flags,&expr,&reference,&signatures,&dfs,&slots,&keys,&counts,&status);
    RUN(ncc_e17ae_slots,N,B,&N,&E,&call,&cal,&expr,&dfs,&value,&slots,&keys,&counts,&status);
    RUN(ncc_e17q_cast_slot,N,B,&N,&E,&cast,&ordinal,&dfs,&value,&slots,&keys,&counts,&status);
    RUN(ncc_e17v_aux,IC,B,&N,&E,&IC,&icp,&nodes,&info,&types,
        &expr,&first,&trank,&inv,&dfs,&value,&general,&arrays,&lr,
        &leafcount,&afp,&aprefix,&afperm,&shape,&aggleaf,&matrix,
        &initowners,&slots,&keys,&counts,&status,&M,&T,&desc,&cst,
        &terms,&literal,&next,&has);
    RUN(ncc_e17af_slots,N,B,&N,&E,&info,&nodes,&dfs,&flags,&term,&prev,&tail,&kids,&sw,&expr,&value,&slots,&keys,&counts,&decl,&types,&nr);
    RUN(ncc_e17ah_slots,N,B,&N,&E,&info,&expr,&dfs,&flags,&local,&value,&slots,&keys,&counts);
    RUN(ncc_e17ai_string_slots,N,B,&N,&E,&info,&expr,&own,&dfs,&glob,&slots,&keys,&counts);
    sort(rt,r,B,E,keys,sorted,perm,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,E,B,&E,&perm,&rank);
    I *bk=PTR(I,B*K),*bp=PTR(I,B*K),*br=PTR(I,B*K),*markers=PTR(I,
        B*4*N),*mp=PTR(I,B*4*N),*mk=PTR(I,B*4*N),*mv=PTR(I,B*4*N),*ek=PTR(I,
        B*2*E),*ep=PTR(I,B*2*E);
    /* Build blocks and emit plan events and edges. */
    RUN(ncc_e17af_block_keys,N,B,&N,&flags,&dfs,&info,&decl,&fid,&sw,&bk,&counts);
    sort(rt,r,B,K,bk,sorted,bp,tmp,ptmp);
    RUN(ncc_e17c_plan_slot_inverse,K,B,&K,&bp,&br);
    RUN(ncc_e17i_markers,N,B,&N,&flags,&dfs,&info,&kids,&br,&markers,&mv);
    RUN(ncc_e17af_markers,N,B,&N,&flags,&dfs,&info,&sw,&br,&markers,&mv);
    sort(rt,r,B,4*N,markers,mk,mp,tmp,ptmp);
    RUN(ncc_e17i_block_rows,K,B,&N,&counts,&bp,&fid,&decl,&blocks);
    RUN(ncc_e17ae_emit,2*E,B,&N,&E,&IC,&initowners,&counts,
        &fp,&varp,&fid,&decl,&types,&flags,&slots,&perm,&rank,&keys,
        &br,&mk,&mp,&mv,&blocks,&vt,&origins,&ev,&args,&targets,
        &mem,&order,&edges,&status);
    RUN(ncc_e17ae_direct_scatter,N,B,&N,&E,&owner,&ordinal,&cast,&flags,&value,&slots,&rank,&ev,&args,&status);
    RUN(ncc_e17ae_scatter,N,B,&N,&E,&owner,&ordinal,&cast,&call,&value,&slots,&rank,&ev,&args,&status);
    RUN(ncc_e17ag_origins,E,B,&N,&E,&counts,&perm,&nodes,&info,&mut,&ev);
    RUN(ncc_e17af_targets,E,B,&N,&E,&counts,&perm,&nodes,&flags,&sw,&labels,&loop,&br,&targets,&ev);
    RUN(ncc_e17ah_events,E,B,&N,&E,&counts,&varp,&perm,&flags,&info,&expr,&dfs,&br,&mk,&mp,&mv,&vt,&targets,&ev);
    RUN(ncc_e17af_dead,N,B,&N,&flags,&term,&br,&dead);
    RUN(ncc_e17i_terminate,E,B,&E,&K,&counts,&ev,&blocks);
    RUN(ncc_e17i_edge_keys,2*E,B,&E,&counts,&targets,&ek,&counts);
    sort(rt,r,B,2*E,ek,sorted,ep,tmp,ptmp);
    RUN(ncc_e17af_edges,2*E,B,&E,&K,&counts,&ev,&targets,&ep,&edges,&blocks,&dead,&status);
    RUN(ncc_e17q_value_event,N,B,&N,&E,&value,&rank,&ve);
    RUN(ncc_e17i_counts,1,B,&status,&counts);
    out->plan=(E2Plan){
        B,K,N,N,E,2*E,1,16*N,32*N,33*E,4*(16*N+E),counts,blocks,vp,vt,ev,args,targets,mem,edges,order,origins};
    if(r->error){
        int e=r->error;
        e2_release(rt,r);
        return e;
    }
    return 0;
}

