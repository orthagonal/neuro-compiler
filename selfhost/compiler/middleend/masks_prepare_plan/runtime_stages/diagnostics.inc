static void stage_dump(const E2Runtime*rt,const char*name,const void*p,size_t n){
    const char*d=getenv("NCC_PLAN_STAGE_DUMP_DIR");
    if(!d||!*d||!rt||!rt->read_bytes||!p||!n)return;
    static unsigned seq;
    char path[4096];
    int z=snprintf(path,sizeof path,"%s/%04u_%s.bin",d,seq++,name);
    if(z<0||(size_t)z>=sizeof path)return;
    void*h=malloc(n);
    if(!h)return;
    if(!rt->read_bytes(rt->user,h,p,n)){
        FILE*f=fopen(path,"wb");
        if(f){
            fwrite(h,1,n,f);
            fclose(f);
        }}
    free(h);
}
static const E2Runtime*diag_rt;
static const U*diag_status;
static unsigned diag_last;
static void stage_hook(const E2Runtime*rt,const char*name,unsigned lanes,unsigned batch,void**a){
    if(!getenv("NCC_PLAN_STAGE_DUMP_DIR"))return;
    void*p;
    if(!strcmp(name,"ncc_e17u_slots")||!strcmp(name,"ncc_e17ag_slots")){
        I e;
        memcpy(&e,a[1],sizeof e);
        int q=!strcmp(name,"ncc_e17u_slots")?19:10;
        memcpy(&p,a[q],sizeof p);
        stage_dump(rt,!strcmp(name,"ncc_e17u_slots")?"slots_after_u":"slots_after_ag",p,(size_t)e*batch*7*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17ad_plan_masks")){
        size_t n=(size_t)lanes*batch;
        memcpy(&p,a[2],sizeof p);
        stage_dump(rt,"plan_nodes",p,n*9*sizeof(I));
        memcpy(&p,a[3],sizeof p);
        stage_dump(rt,"plan_decl",p,n*11*sizeof(I));
        memcpy(&p,a[4],sizeof p);
        stage_dump(rt,"plan_types",p,n*9*sizeof(I));
        memcpy(&p,a[5],sizeof p);
        stage_dump(rt,"plan_reference",p,n*3*sizeof(I));
        memcpy(&p,a[6],sizeof p);
        stage_dump(rt,"plan_prior",p,n*sizeof(I));
        memcpy(&p,a[7],sizeof p);
        stage_dump(rt,"plan_arrays",p,n*8*sizeof(I));
        memcpy(&p,a[8],sizeof p);
        stage_dump(rt,"plan_layout",p,n*11*sizeof(I));
        memcpy(&p,a[9],sizeof p);
        stage_dump(rt,"plan_member",p,n*2*sizeof(I));
        memcpy(&p,a[10],sizeof p);
        stage_dump(rt,"plan_ctx",p,n*sizeof(I));
        memcpy(&p,a[11],sizeof p);
        stage_dump(rt,"plan_sig",p,n*10*sizeof(I));
        memcpy(&p,a[12],sizeof p);
        stage_dump(rt,"plan_info",p,n*14*sizeof(I));
        memcpy(&p,a[13],sizeof p);
        stage_dump(rt,"plan_expr",p,n*8*sizeof(I));
        memcpy(&p,a[14],sizeof p);
        stage_dump(rt,"plan_dfs",p,n*2*sizeof(I));
        memcpy(&p,a[15],sizeof p);
        stage_dump(rt,"plan_meta",p,n*sizeof(I));
        memcpy(&p,a[16],sizeof p);
        stage_dump(rt,"plan_ref",p,n*sizeof(I));
        memcpy(&p,a[17],sizeof p);
        stage_dump(rt,"plan_fid",p,n*sizeof(I));
        memcpy(&p,a[18],sizeof p);
        stage_dump(rt,"plan_vid",p,n*sizeof(I));
        memcpy(&p,a[19],sizeof p);
        stage_dump(rt,"plan_vp",p,(n+1)*sizeof(I));
        memcpy(&p,a[20],sizeof p);
        stage_dump(rt,"plan_store",p,n*sizeof(I));
        memcpy(&p,a[26],sizeof p);
        stage_dump(rt,"plan_addr",p,n*sizeof(I));
        memcpy(&p,a[27],sizeof p);
        stage_dump(rt,"plan_addr_ref",p,n*sizeof(I));
        memcpy(&p,a[28],sizeof p);
        stage_dump(rt,"plan_initcount",p,n*sizeof(I));
        memcpy(&p,a[29],sizeof p);
        stage_dump(rt,"plan_aggbrace",p,n*sizeof(I));
        memcpy(&p,a[30],sizeof p);
        stage_dump(rt,"plan_shape",p,n*3*sizeof(I));
        memcpy(&p,a[31],sizeof p);
        stage_dump(rt,"plan_glob",p,n*7*sizeof(I));
        memcpy(&p,a[32],sizeof p);
        stage_dump(rt,"plan_matrix",p,n*3*sizeof(I));
        memcpy(&p,a[36],sizeof p);
        stage_dump(rt,"plan_semantic",p,n*3*sizeof(I));
        memcpy(&p,a[37],sizeof p);
        stage_dump(rt,"plan_extra",p,n*4*sizeof(I));
        memcpy(&p,a[39],sizeof p);
        stage_dump(rt,"plan_cf",p,n*sizeof(I));
        memcpy(&p,a[40],sizeof p);
        stage_dump(rt,"plan_mut",p,n*6*sizeof(I));
        memcpy(&p,a[41],sizeof p);
        stage_dump(rt,"plan_mut_lhs",p,n*sizeof(I));
        memcpy(&p,a[42],sizeof p);
        stage_dump(rt,"plan_readonly",p,n*sizeof(I));
        memcpy(&p,a[43],sizeof p);
        stage_dump(rt,"plan_dot",p,n*sizeof(I));
        memcpy(&p,a[44],sizeof p);
        stage_dump(rt,"flags_after_plan_masks",p,n*sizeof(I));
        memcpy(&p,a[45],sizeof p);
        stage_dump(rt,"plan_tags",p,n*sizeof(I));
        memcpy(&p,a[46],sizeof p);
        stage_dump(rt,"plan_strip",p,n*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17s_plan_decl")){
        memcpy(&p,a[9],sizeof p);
        stage_dump(rt,"plan_decl_counts",p,(size_t)batch*6*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17i_counts")){
        memcpy(&p,a[1],sizeof p);
        stage_dump(rt,"counts_after_i_counts",p,(size_t)batch*6*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17i_block_rows")){
        memcpy(&p,a[5],sizeof p);
        stage_dump(rt,"blocks_after_rows",p,(size_t)lanes*batch*20*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17ae_emit")){
        size_t e=(size_t)lanes/2*batch,n=(e-384)/11;
        memcpy(&p,a[15],sizeof p);
        stage_dump(rt,"br_before_emit",p,n*5*sizeof(I));
        memcpy(&p,a[19],sizeof p);
        stage_dump(rt,"blocks_before_emit",p,n*5*4*sizeof(I));
        memcpy(&p,a[12],sizeof p);
        stage_dump(rt,"perm_before_emit",p,e*sizeof(I));
        memcpy(&p,a[13],sizeof p);
        stage_dump(rt,"rank_before_emit",p,e*sizeof(I));
        memcpy(&p,a[14],sizeof p);
        stage_dump(rt,"keys_before_emit",p,e*sizeof(I));
        memcpy(&p,a[16],sizeof p);
        stage_dump(rt,"mk_before_emit",p,n*4*sizeof(I));
        memcpy(&p,a[17],sizeof p);
        stage_dump(rt,"mp_before_emit",p,n*4*sizeof(I));
        memcpy(&p,a[18],sizeof p);
        stage_dump(rt,"mv_before_emit",p,n*4*sizeof(I));
        memcpy(&p,a[22],sizeof p);
        stage_dump(rt,"ev_after_emit",p,e*7*sizeof(I));
        memcpy(&p,a[23],sizeof p);
        stage_dump(rt,"args_after_emit",p,e*32*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17i_terminate")){
        size_t n=((size_t)lanes-384)/11;
        memcpy(&p,a[6],sizeof p);
        stage_dump(rt,"blocks_after_terminate",p,n*5*4*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17ae_direct_scatter")){
        size_t e=(size_t)lanes*batch;
        memcpy(&p,a[9],sizeof p);
        stage_dump(rt,"ev_after_direct",p,e*7*sizeof(I));
        memcpy(&p,a[10],sizeof p);
        stage_dump(rt,"args_after_direct",p,e*32*sizeof(I));
    }
    if(!strcmp(name,"ncc_e17ae_scatter")){
        size_t e=(size_t)lanes*batch;
        memcpy(&p,a[9],sizeof p);
        stage_dump(rt,"ev_after_scatter",p,e*7*sizeof(I));
        memcpy(&p,a[10],sizeof p);
        stage_dump(rt,"args_after_scatter",p,e*32*sizeof(I));
    }
    if(diag_rt==rt&&diag_status&&rt->read_bytes){
        unsigned v=0;
        if(!rt->read_bytes(rt->user,&v,diag_status,4)&&v!=diag_last){
            fprintf(stderr,"plan status after %s: 0x%x\n",name,v);
            diag_last=v;
        }}
}
