/* Single ISEL optimization-bank boundary. The unified deterministic selector
 * supplies the only rewrite IDs; the native template executor only commits
 * transactions for those IDs. All graph matching and edits stay on device.
 */
#ifdef NCC_R20_INLINE
extern int ncc_unified_isel_select(const E2SSA *s,int *template_masks);
extern int ncc_unified_isel_upload_templates(E2I *device_templates);

static void run_isel_phase_bank(const E2Runtime *rt,const E2SSA *s,E2Result *r,
    const BackendOptimizationAssets *asset,int win64,const LiveSchedulingAssets *schedule,
    const I *headers,const I *operands,const I *total,I capacity)
{
    const I *guard=schedule?schedule->region_guard:NULL;
    int enabled=(win64||(schedule&&schedule->region_guard&&schedule->identity_guard))
        &&!getenv("NCC_DISABLE_UNIFIED_ISEL");
    (void)asset;
    if(enabled&&!r->error&&r->O>0){
        int *phase_masks=NULL;
        E2I *templates=NULL;
        int rc=rt->alloc(rt->user,(void**)&phase_masks,(size_t)s->C*sizeof(int));
        if(!rc&&!phase_masks)rc=1;
        if(!rc)rc=rt->alloc(rt->user,(void**)&templates,(size_t)24*15*sizeof(E2I));
        if(!rc&&!templates)rc=1;
        if(!rc)rc=ncc_unified_isel_upload_templates(templates);
        if(!rc)rc=ncc_unified_isel_select(s,phase_masks);
        if(!rc&&getenv("NCC_ISEL_UNIFIED_DIAGNOSTICS")&&rt->read_bytes){
            int *host=(int*)malloc((size_t)s->C*sizeof(int));
            if(host&&!rt->read_bytes(rt->user,host,phase_masks,(size_t)s->C*sizeof(int))){
                E2I selected=0,slots=0;
                for(E2I i=0;i<s->C;i++)if(host[i]){selected++;for(int b=0;b<24;b++)slots+=(host[i]>>b)&1;}
                fprintf(stderr,"unified ISEL exact selector: selected SSA roots=%lld template IDs=%lld\n",
                    (long long)selected,(long long)slots);
            }
            free(host);
        }
        if(!rc){
            UnifiedIselTemplates unified={templates,NULL};
            rc=apply_unified_isel_templates(rt,s,r,&unified,guard,phase_masks);
        }
        if(templates){int e=rt->release(rt->user,templates);if(!rc)rc=e;}
        if(phase_masks){int e=rt->release(rt->user,phase_masks);if(!rc)rc=e;}
        if(rc)r->error=rc;
    }
    capture_mir_stage(rt,"post_unified_isel",headers,operands,total,capacity);
}
#endif
