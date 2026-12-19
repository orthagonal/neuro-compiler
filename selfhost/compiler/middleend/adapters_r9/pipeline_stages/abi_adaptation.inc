if(win64&&!r->error){
    I*wn=PTR(I,B),*outgoing=PTR(I,B*C);
    unsigned char*wv=PTR(unsigned char,B);
    RUN(ncc_ba_ssa_count,1,B,&counts,&wn);
    if(!r->error){
        const ResidentTensorLeaf *decl=find_packet_leaf(original,
            "/metadata/symbols/signature_index/declaration"),*vari=find_packet_leaf(original,
            "/metadata/symbols/signature_index/variadic"),*fpv=find_packet_leaf(original,
            "/metadata/types/function_pointer_variadic"),*fpc=find_packet_leaf(original,
            "/metadata/types/function_pointer_count");
        if(decl&&vari&&fpv&&fpc&&decl->rank==2&&vari->rank==2&&fpv->rank==2&&fpc->rank==1&&decl->dim[0]==(size_t)B&&vari->dim[0]==(size_t)B&&fpv->dim[0]==(size_t)B&&fpc->dim[0]==(size_t)B&&decl->dim[1]==vari->dim[1]&&decl->dtype==E17AP_BOOL&&vari->dtype==E17AP_BOOL&&fpv->dtype==E17AP_I64&&fpc->dtype==E17AP_I64){
            E17AXCallMetadata meta={(I)decl->dim[1],(I)fpv->dim[1],decl->data,vari->data,fpv->data,fpc->data};
            I*flags=PTR(I,B*C);
            if(!r->error)r->error=e17ax_adapt_mir_extended(rt,B,C,O,wn,rows,args,live,abi,outgoing,total,headers,operands,ms,wv,&meta,flags);
        }
        else r->error=e17ax_adapt_mir(rt,B,C,O,wn,rows,args,live,abi,outgoing,total,headers,operands,ms,wv);
    }
    capture_mir_stage(rt,"post_adapt",headers,operands,total,O);
}
 /* Python g4b17r hands the allocator the post-adaptation MIR directly. The
  * native schedule/rotation transaction belongs to other explicitly scheduled
  * modes and would reorder this mode's MIR before RA. */
if(schedule&&!r->error&&!(win64&&B==1))r->error=schedule_live_instructions(rt,s,r,schedule);
 /* R19 consumes original SSA identities. E17bf supplies the device-side
  * function protection mask before allowing R11 deletion in ELF mode. */
if(schedule&&schedule->defuse_stats&&!r->error){
    if(schedule->defuse_apply&&!win64&&!schedule->region_guard)r->error=1;
    else r->error=rewrite_live_def_use_guarded_mode(rt,s,r,&schedule->defuse,
        schedule->defuse_stats,schedule->defuse_apply,schedule?schedule->region_guard:NULL,
        schedule->identity_guard);
}
 /* The historical g4b17r Python driver has no R16 MIR rotation pass. Keep
  * this native path at the same pre-RA MIR boundary; R16 remains available
  * only to the separate native modes that explicitly select it. */
capture_mir_stage(rt,"pre_ra",headers,operands,total,O);
