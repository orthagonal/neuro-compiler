int build_frontend_plan(const E2Runtime*rt,const FrontendInput*i,const I*pow,PlannedSourceCompilation*c){
    if(!rt||!i||!pow||!c)return 1;
    memset(c,0,sizeof*c);
    int e=run_resident_frontend(rt,i,&c->front);
    if(e)return e;
    c->completed=1;
    FrontendResult*f=&c->front;
    StructureAnalysisInput v={i->B,f->ast.N,f->partition.NC,i->T,f->ast.count,f->partition.count,f->lex.count,f->ast.nodes,f->ast.desc,f->partition.rows,f->meta.terms,f->meta.spell};
    SemanticAnalysis*a=&c->analysis;
    e=analyze_semantics(rt,&v,&f->structure,&f->types,&f->literals,i->N,f->lex.rows,i->source,pow,a);
    if(e)goto fail;
    c->completed=2;
    e=analyze_control_statements(rt,&v,&f->structure,&f->types,&f->literals,a,i->N,f->lex.rows,i->source,&c->control);
    if(e)goto fail;
    c->completed=3;
    TypeAnalysis patch=f->types;
    patch.types=a->fp.types;
    patch.refs=a->fp.refs;
    e=e17ai_static(rt,&v,&f->structure,&f->literals,&patch,a,c->control.assertions.values,e17ad_static_capacity(i->N),&c->static_data);
    if(e)goto fail;
    c->completed=4;
    MemberExpressionAnalysis*x=&c->expressions;
    ControlStatementAnalysis*ct=&c->control;
    {E2Result*r=&x->storage;
        I N=v.N,B=v.B;
        const I*info=a->expr.info,*rows=a->expr.rows,*extra=a->expr.extra,*en=a->enums.rows,*as=ct->assertions.rows,*swrows=ct->switches.rows;
        I*out_info=x->info=PTR(I,B*N*14),*out_rows=x->rows=PTR(I,B*N*8),*sem=c->semantic=PTR(I,B*N*3);
        x->member=a->expr.member;
        U*status=x->status=PTR(U,B);
        const I*decimal=a->floats.complete,*strings=a->strings.complete,*fp=a->fp.complete,*sw=ct->switches.complete,*ro=ct->readonly.complete;
        RUN(ncc_e17ad_prepare,N,B,&N,&info,&rows,&extra,&en,&as,&swrows,&out_info,&out_rows,&sem);
        RUN(ncc_e17ad_status,1,B,&decimal,&strings,&fp,&sw,&ro,&status);
        c->completed=5;
        if(r->error){
            e=r->error;
            goto fail;
        }}
e=e17ad_plan(rt,&v,&f->structure,&patch,&f->literals,
        &a->sig,&a->layout,x,&c->static_data,&a->arrays,&a->fp,a->expr.extra,
        ct->readonly.rows,c->semantic,ct->switches.rows,ct->terminates,
        ct->noreturn_calls,i->N,f->lex.rows,i->source,&c->plan);
    if(e)goto fail;
    c->completed=6;
    {E2Result*r=&c->plan.storage;
        I B=i->B;
        const I*partition=f->partition.status;
        const U*meta=f->meta.status,*token=f->token.status,*ast=f->ast.status,*structure=f->structure.status,*layout=a->layout.status,*signature=a->sig.status;
        U*status=c->plan.status;
        I*counts=(I*)c->plan.plan.counts;
        RUN(ncc_e17c_plan_upstream,1,B,&partition,&meta,&token,&ast,&structure,&layout,&signature,&status);
        RUN(ncc_e17i_counts,1,B,&status,&counts);
        if(r->error){
            e=r->error;
            goto fail;
        }}
    return 0;
    fail:e17ad_release(rt,c);
    return e;
}
