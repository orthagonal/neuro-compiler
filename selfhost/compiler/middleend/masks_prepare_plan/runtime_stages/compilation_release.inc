int e17ad_release(const E2Runtime*rt,PlannedSourceCompilation*c){
    if(!rt||!c)return 1;
    int e=0,k;
#define DROP(n,call) if(c->completed>=n){k=(call);if(!e)e=k;}
    DROP(8,e2_compile_release(rt,&c->compiled));
    DROP(7,e2_release(rt,&c->symbols));
    DROP(6,release_expression_plan(rt,&c->plan));
    DROP(5,e17e_expressions_release(rt,&c->expressions));
    DROP(4,release_static_data_analysis(rt,&c->static_data));
    DROP(3,release_control_analysis(rt,&c->control));
    DROP(2,release_semantic_analysis(rt,&c->analysis));
    DROP(1,release_frontend_result(rt,&c->front));
#undef DROP
    memset(c,0,sizeof*c);
    return e;
}
