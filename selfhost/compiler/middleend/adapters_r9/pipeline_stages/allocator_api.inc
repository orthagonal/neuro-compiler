}
int e2_run(const E2Runtime*rt,const E2SSA*s,int passes,E2Result*r){
    return e6_run_internal(rt,s,passes,r,0,0,NULL,NULL,NULL,NULL);
}
int e2_machine_release(const E2Runtime *rt,E2Machine*m){
    return e2_release(rt,&m->storage);
}
