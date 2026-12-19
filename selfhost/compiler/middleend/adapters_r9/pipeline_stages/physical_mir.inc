if(r->error){
    int err=r->error;
    e2_release(rt,r);
    return err;
}
return 0;
