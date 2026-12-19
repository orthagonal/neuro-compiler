static const ResidentTensorLeaf*find_packet_leaf(const ResidentTensorPacket*,const char*);
static void capture_fixed_packet_leaf(const E2Runtime*t,const char*dir,int index,const ResidentTensorLeaf*l){
    if(!t||!t->read_bytes||!dir||!*dir||!l||!l->data||!l->storage_bytes)return;
    char path[1024];
    if(snprintf(path,sizeof path,"%s\\leaf_%02d.bin",dir,index)<0||strlen(path)>=sizeof path)return;
    void*b=malloc(l->storage_bytes);
    if(!b)return;
    if(!t->read_bytes(t->user,b,l->data,l->storage_bytes)){
        FILE*f=fopen(path,"wb");
        if(f){
            fwrite(b,1,l->storage_bytes,f);
            fclose(f);
        }}
    free(b);
}
static void capture_mir_stage(const E2Runtime*t,const char*tag,const void*h,const void*o,const I*count,I cap){
    const char*dir=getenv("NCC_MIR_STAGE_DUMP_DIR");
    if(!t||!t->read_bytes||!dir||!*dir||!h||!o||!count||cap<1)return;
    if(t->sync(t->user))return;
    I n=0;
    if(t->read_bytes(t->user,&n,count,8)||n<0||n>cap)return;
    char hp[1024],op[1024],cp[1024];
    if(snprintf(hp,sizeof hp,"%s\\%s_headers.i64",dir,tag)<0||snprintf(op,sizeof op,"%s\\%s_operands.i64",dir,tag)<0||snprintf(cp,sizeof cp,"%s\\%s_count.i64",dir,tag)<0||strlen(hp)>=sizeof hp||strlen(op)>=sizeof op||strlen(cp)>=sizeof cp)return;
    size_t hb=(size_t)n*16*8,ob=(size_t)n*14*8;
    void*hh=malloc(hb?hb:1),*oo=malloc(ob?ob:1);
    if(!hh||!oo){
        free(hh);
        free(oo);
        return;
    }
    int ok=!t->read_bytes(t->user,hh,h,hb)&&!t->read_bytes(t->user,oo,o,ob);
    if(ok){
        FILE*f=fopen(hp,"wb");
        if(f){
            fwrite(hh,1,hb,f);
            fclose(f);
        }else ok=0;
        f=fopen(op,"wb");
        if(f){
            fwrite(oo,1,ob,f);
            fclose(f);
        }else ok=0;
        f=fopen(cp,"wb");
        if(f){
            fwrite(&n,1,8,f);
            fclose(f);
        }else ok=0;
    }
    free(hh);
    free(oo);
    if(ok)fprintf(stderr,"MIR stage %s count=%lld\\n",tag,(long long)n);
}
