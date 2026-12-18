#include "compiler/shared/device_abi/device.h"
// Allocated MIR additions: 132 reload, 133 spill/store, 134 copy,
// 135 sign extension, 136 zero extension, 137/138 outgoing stack down/up.
static I ncc_dev_e2_rw_bits(I t){if(t==2||t==3||t==12)return 8;if(t==4||t==5)return 16;if(t==6||t==7||t==10)return 32;return t?64:0;}
static int ncc_dev_e2_rw_fp(I t){return t==10||t==11;}
static int ncc_dev_e2_rw_sign(I t){return t==2||t==4||t==6||t==8;}
/* Writer state is per-lane device storage, never an escaping local pointer.
 * count/write recipe is unchanged; emit=0 only increments the counter. */
void ncc_dev_e2_rw_put(const I *orig,I *oh,I *oa,I offset,I limit,I *wn,U *error,int emit,I code,I w,I def,I k0,I v0,I k1,I v1,I k2,I v2){
 I j=offset+(*wn);(*wn)++;if(!emit)return;if(j>=limit){ncc_ptx_atomic_or_u32(error,16u);return;}
 for(int k=0;k<16;k++)oh[16*j+k]=orig[k];oh[16*j]=code;oh[16*j+1]=w;oh[16*j+11]=def;
 oh[16*j+10]=code==132?1:code==133?2:0;oh[16*j+14]=oh[16*j+15]=0;
 for(int k=0;k<14;k++)oa[14*j+k]=0;
 oa[14*j]=k0;oa[14*j+1]=v0;oa[14*j+2]=k1;oa[14*j+3]=v1;oa[14*j+4]=k2;oa[14*j+5]=v2;
}
void ncc_dev_e2_rw_orig(I *oh,I *oa,I offset,I limit,I *wn,U *error,int emit,const I*z,const I*o){I j=offset+(*wn);(*wn)++;if(!emit)return;if(j>=limit){ncc_ptx_atomic_or_u32(error,16u);return;}for(int k=0;k<16;k++)oh[16*j+k]=z[k];for(int k=0;k<14;k++)oa[14*j+k]=o[k];}
void ncc_dev_e2_rw_copy(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I w,I d,I v){if(d!=v)ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,134,w,d,2,d,2,v,0,0);}
void ncc_dev_e2_rw_reload(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I v,I r,const I*home,const I*width,const I*slot,const I*rows,I V){if(home[v]<0){if(slot[v]==-3){if(v<0||v>=V||slot[V+v]<0){ncc_ptx_atomic_or_u32(error,64u);return;}ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,3,64,r,2,r,14,slot[V+v],0,0);}else if(slot[v]==-2)ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,47,32,r,2,r,4,rows[7*v+5],0,0);else ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,132,width[v],r,2,r,13,slot[v],0,0);}}
void ncc_dev_e2_rw_save(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I v,I r,const I*home,const I*width,const I*slot){if(home[v]<0)ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,133,width[v],-1,13,slot[v],2,r,0,0);else ncc_dev_e2_rw_copy(orig,oh,oa,offset,limit,wn,error,emit,width[v],home[v],r);}
#define PUT(code,w,def,k0,v0,k1,v1,k2,v2) ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,(I)(code),(I)(w),(I)(def),(I)(k0),(I)(v0),(I)(k1),(I)(v1),(I)(k2),(I)(v2))
#define COPY(w,d,s) ncc_dev_e2_rw_copy(orig,oh,oa,offset,limit,wn,error,emit,(I)(w),(I)(d),(I)(s))
#define ORIGINAL(h,a) ncc_dev_e2_rw_orig(oh,oa,offset,limit,wn,error,emit,h,a)
#define RELOAD(v,r,home,width,slot) ncc_dev_e2_rw_reload(orig,oh,oa,offset,limit,wn,error,emit,(I)(v),(I)(r),home,width,slot,rows,(I)(V))
#define SAVE(v,r,home,width,slot) ncc_dev_e2_rw_save(orig,oh,oa,offset,limit,wn,error,emit,(I)(v),(I)(r),home,width,slot)
static I ncc_dev_e2_rw_location(I v,const I*home,const I*bank,int which){return home[v]>=0?home[v]:(bank[v]?16+which:10+which);}
static I ncc_dev_e2_rw_find_edge(I key,I G,const I*sorted,const I*permutation){I lo=0,hi=G;while(lo<hi){I mid=(lo+hi)/2;if(sorted[mid]<key)lo=mid+1;else hi=mid;}return lo<G&&sorted[lo]==key?permutation[lo]:-1;}

void ncc_e2_rw_edge_keys(I G,I K,const I*count,const I*edges,const unsigned char*valid,I*keys){I b=batch_id(),j=lane_id();if(j>=G)return;keys[b*G+j]=valid[b]&&j<count[3*b]?edges[(b*G+j)*2]*K+edges[(b*G+j)*2+1]:0x7fffffffffffffffLL;}

void ncc_dev_e2_rw_param(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I*scratch,I C,I V,I K,I G,I R,const I*z,const I*source,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*edgekeys,const I*edgeperm,const I*edgeoffsets){
 I code=z[0],def=z[11],row=z[2];
 if(code==128||code==73){
  I dest=ncc_dev_e2_rw_location(def,home,bank,0),kind=source[2],value=source[3];
  if(home[def]<0){
   if(kind==7){PUT(132,z[1],10,2,10,15,value,0,0);PUT(133,z[1],-1,13,record[def],2,10,0,0);}
   else PUT(133,z[1],-1,13,record[def],2,kind==6?16+value:value,0,0);
   return;
  }
  if(kind==7)PUT(132,z[1],dest,2,dest,15,value,0,0);
  else COPY(z[1],dest,kind==6?16+value:value);
  SAVE(def,dest,home,width,record);return;
 }

}
void ncc_dev_e2_rw_call(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I*scratch,I C,I V,I K,I G,I R,const I*z,const I*source,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*edgekeys,const I*edgeperm,const I*edgeoffsets){
 I code=z[0],def=z[11],row=z[2];
 if(code==7||code==8||code==9){
  I stack=source[7];if(stack)PUT(137,0,-1,4,stack,0,0,0,0);
  for(int lane=code==8?1:0;lane<32;lane++){
   I v=args[row*32+lane];if(v<0)continue;I packed=abi[row*32+lane],kind=packed>>32,value=packed&0xffffffffLL;
   I t=rows[7*v+1],sw=ncc_dev_e2_rw_bits(t),source_reg=home[v]>=0?home[v]:kind==7?10:ncc_dev_e2_rw_location(v,home,bank,0),dest=kind==5?value:kind==6?16+value:10;
   // Direct reload into an ABI register avoids an extra scratch-register move.
   RELOAD(v,kind==7?source_reg:dest,home,width,record);
   if(home[v]<0&&kind!=7)source_reg=dest;
   if(!ncc_dev_e2_rw_fp(t)&&sw<32){PUT(ncc_dev_e2_rw_sign(t)?135:136,32,dest,2,dest,2,source_reg,4,sw);sw=32;source_reg=dest;}
   if(kind==7)PUT(133,sw,-1,16,value,2,source_reg,0,0);
   else COPY(sw,dest,source_reg);
   if(kind==6&&source[9]){const int win_gpr[]={1,2,8,9};COPY(sw,win_gpr[value],dest);}
  }
  I target=source[3],targetkind=source[2];
  if(code==8){I v=target;target=ncc_dev_e2_rw_location(v,home,bank,1);RELOAD(v,target,home,width,record);targetkind=2;}
  /* Win64 has no SysV AL argument-count register.  The historical Python
   * compiler specializes this instruction away before emitting the native
   * rewriter; keep the same target-specific recipe here. */
  I *h=scratch,*a=scratch+16;for(int k=0;k<16;k++)h[k]=z[k];for(int k=0;k<14;k++)a[k]=source[k];
  h[11]=def>=0?(bank[def]?16:0):-1;a[0]=def>=0?2:0;a[1]=def>=0?h[11]:0;
  a[2]=targetkind;a[3]=target;a[4]=0;a[5]=0; // virtual call-table row is consumed.
  ORIGINAL(h,a);if(def>=0)SAVE(def,h[11],home,width,record);
  if(stack)PUT(138,0,-1,4,stack,0,0,0,0);return;
 }
}
void ncc_dev_e2_rw_ret(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I*scratch,I C,I V,I K,I G,I R,const I*z,const I*source,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*edgekeys,const I*edgeperm,const I*edgeoffsets){
 I code=z[0],def=z[11],row=z[2];
 if(code==12){
  I *h=scratch,*a=scratch+16;for(int k=0;k<16;k++)h[k]=z[k];for(int k=0;k<14;k++)a[k]=source[k];
  if(a[0]==1){I v=a[1],dest=bank[v]?16:0;RELOAD(v,dest,home,width,record);if(home[v]>=0)COPY(width[v],dest,home[v]);a[0]=a[2]=2;a[1]=a[3]=dest;}
  ORIGINAL(h,a);return;
 }
}
void ncc_dev_e2_rw_general(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I*scratch,I C,I V,I K,I G,I R,const I*z,const I*source,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*edgekeys,const I*edgeperm,const I*edgeoffsets){
 I code=z[0],def=z[11],row=z[2];

 I *h=scratch,*a=scratch+16;for(int k=0;k<16;k++)h[k]=z[k];for(int k=0;k<14;k++)a[k]=source[k];
 for(int slot=0;slot<7;slot++){
  I kind=a[2*slot],v=a[2*slot+1];
  if(kind==1){int isdef=slot==0&&def>=0;int ordinal=slot-(def>=0?1:0);int scratch=ordinal>0?1:0;
   I reg=ncc_dev_e2_rw_location(v,home,bank,isdef?0:scratch);if(!isdef)RELOAD(v,reg,home,width,record);a[2*slot]=2;a[2*slot+1]=reg;
  }else if(kind==11){a[2*slot]=14;a[2*slot+1]=record[V+v];}
  else if(kind==3&&G){I e=ncc_dev_e2_rw_find_edge(z[4]*K+v,G,edgekeys,edgeperm);if(e>=0&&edgeoffsets[e+1]>edgeoffsets[e])a[2*slot+1]=K+e;}
 }
 I dest=def>=0?a[1]:-1;
 if(code>=90&&code<=93){COPY(z[1],0,a[3]);a[3]=0;dest=(code==92||code==93)?2:0;a[1]=dest;}
 if(code>=94&&code<=96){COPY(32,1,a[5]);a[5]=1;}
 if((z[10]&64)&&def>=0){COPY(z[1],dest,a[3]);a[3]=dest;}
 h[11]=dest;ORIGINAL(h,a);
 if(def>=0){if(record[def]==-2){if(!(code==47&&def<C&&rows[7*def]==3&&(source[2]==4)))ncc_ptx_atomic_or_u32(error,64u);}else SAVE(def,dest,home,width,record);}

}
void ncc_dev_e2_rw_body_recipe(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I*scratch,I C,I V,I K,I G,I R,const I*z,const I*source,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*edgekeys,const I*edgeperm,const I*edgeoffsets){
 I code=z[0],def=z[11];if(code==2)return;
 if(def>=0&&record[def]==-3){
  if(code==3&&def<C&&rows[7*def]==35&&source[2]==11&&source[3]==def&&record[V+def]>=0)return;
  ncc_ptx_atomic_or_u32(error,64u);return;
 }
 if(def>=0&&record[def]==-2){
  if(code==47&&def<C&&rows[7*def]==3&&source[2]==4)return;
  ncc_ptx_atomic_or_u32(error,64u);return;
 }
 if(code==128||code==73)ncc_dev_e2_rw_param(orig,oh,oa,offset,limit,wn,error,emit,scratch,C,V,K,G,R,z,source,home,bank,width,record,rows,args,abi,edgekeys,edgeperm,edgeoffsets);
 else if(code==7||code==8||code==9)ncc_dev_e2_rw_call(orig,oh,oa,offset,limit,wn,error,emit,scratch,C,V,K,G,R,z,source,home,bank,width,record,rows,args,abi,edgekeys,edgeperm,edgeoffsets);
 else if(code==12)ncc_dev_e2_rw_ret(orig,oh,oa,offset,limit,wn,error,emit,scratch,C,V,K,G,R,z,source,home,bank,width,record,rows,args,abi,edgekeys,edgeperm,edgeoffsets);
 else ncc_dev_e2_rw_general(orig,oh,oa,offset,limit,wn,error,emit,scratch,C,V,K,G,R,z,source,home,bank,width,record,rows,args,abi,edgekeys,edgeperm,edgeoffsets);
}

void ncc_e2_rw_body_pass(I C,I O,I V,I K,I G,I R,I H,const I*count,const I*h,const I*a,
 const I*home,const I*bank,const I*width,const I*record,const I*rows,const I*args,const I*abi,
 const I*keys,const I*perm,const I*edgeoffsets,const unsigned char*valid,const I*offsets,
 I*length,I*out_h,I*out_a,U*errors,int emit,I *scratch){
 I b=batch_id(),j=lane_id();if(j>=O)return;
 if(!valid[b]||j>=count[b]){if(!emit)length[b*O+j]=0;return;}
 I*wn=length+b*O+j;*wn=0;
 ncc_dev_e2_rw_body_recipe(h+(b*O+j)*16,out_h+b*H*16,out_a+b*H*14,emit?offsets[b*(O+1)+j]:0,H,wn,errors+b,emit,scratch+(b*O+j)*30,C,V,K,G,R,h+(b*O+j)*16,a+(b*O+j)*14,home+b*V,bank+b*V,width+b*V,record+b*R,rows+b*C*7,args+b*C*32,abi+b*C*32,keys+b*G,perm+b*G,edgeoffsets+b*(G+1));
}

// Two phi phases are stably grouped per edge: snapshot every source, then
// commit every destination. Critical edges get explicit generated edge blocks.
void ncc_e2_rw_edge_plan(I C,I V,I K,I G,I P,I T,const I*phi,const I*rows,const I*counts,
 const unsigned char*mask,const I*home,const I*keys,const I*perm,const unsigned char*valid,
 I*taskkeys,I*length,I*edge_active,U*errors){
 I b=batch_id(),j=lane_id();if(j>=T)return;
 taskkeys[b*T+j]=0x7fffffffffffffffLL;length[b*T+j]=0;if(!valid[b]||j>=2*P)return;
 I q=j%P,phase=j/P;if(q>=counts[3*b+1]||!mask[b*P+q])return;
 I d=phi[(b*P+q)*3],pred=phi[(b*P+q)*3+1],s=phi[(b*P+q)*3+2],dest=rows[(b*C+d)*7+2];
 I e=ncc_dev_e2_rw_find_edge(pred*K+dest,G,keys+b*G,perm+b*G);if(e<0){ncc_ptx_atomic_or_u32(errors+b,32u);return;}
 if(mask[b*P+q]==2){if(phase)return;taskkeys[b*T+j]=(e*3)*(P+1)+q;length[b*T+j]=1;}else{taskkeys[b*T+j]=(e*3+phase)*(P+1)+q;length[b*T+j]=home[b*V+(phase?d:s)]<0?2:1;}ncc_ptx_atomic_exch_u64((unsigned long long*)(edge_active+b*G+e),1ull);
}
void ncc_e2_rw_edge_jumps(I G,I P,I T,const I*active,I*keys,I*length){I b=batch_id(),j=lane_id();if(j<G&&active[b*G+j]){keys[b*T+2*P+j]=(j*3+2)*(P+1);length[b*T+2*P+j]=1;}}
static void ncc_dev_e2_rw_direct_phi(const I*orig,I*oh,I*oa,I offset,I limit,I*wn,U*error,int emit,I d,I s,const I*home,const I*width,const I*record){
 if(home[d]>=0&&home[s]>=0){ncc_dev_e2_rw_copy(orig,oh,oa,offset,limit,wn,error,emit,width[d],home[d],home[s]);return;}
 if(home[d]>=0){ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,132,width[d],home[d],2,home[d],13,record[s],0,0);return;}
 ncc_dev_e2_rw_put(orig,oh,oa,offset,limit,wn,error,emit,133,width[s],-1,13,record[d],2,home[s],0,0);
}
void ncc_e2_rw_edge_emit(I C,I V,I K,I G,I P,I R,I T,I O,I H,const I*taskperm,const I*offsets,const I*bodyoffsets,
 const I*phi,const I*rows,const I*edges,const I*blocks,const I*home,const I*bank,const I*width,const I*record,const I*sortedkeys,
 const unsigned char*valid,I*out_h,I*out_a,U*errors,I *scratch,I *state,const unsigned char*mask){
 I b=batch_id(),j=lane_id();if(j>=T||!valid[b])return;
 I start=offsets[b*(T+1)+j],end=offsets[b*(T+1)+j+1];if(start==end)return;
 I task=taskperm[b*T+j],edge=sortedkeys[b*T+j]/(3*(P+1));I *local=scratch+(b*T+j)*16;for(int k=0;k<16;k++)local[k]=0;
 local[2]=-1;local[4]=K+edge;local[5]=blocks[(b*K+edges[(b*G+edge)*2])*4];local[11]=-1;local[13]=-1;
 // Jump tasks may exist with P>0 only; derive their function from the first
 // phi destination on the edge instead of looking at a padded source row.
 const I*orig=local;I*oh=out_h+b*H*16,*oa=out_a+b*H*14,offset=bodyoffsets[b*(O+1)+O]+start,limit=H,*wn=state+b*T+j;*wn=0;U*error=errors+b;int emit=1;
 if(task>=2*P){PUT(10,0,-1,3,edges[(b*G+edge)*2+1],0,0,0,0);if(offset<H)oh[16*offset+10]=4;return;}
 I q=task%P,phase=task/P,d=phi[(b*P+q)*3],s=phi[(b*P+q)*3+2],v=phase?d:s;
 if(mask[b*P+q]==2){if(phase)return;ncc_dev_e2_rw_direct_phi(orig,oh,oa,offset,limit,wn,error,emit,d,s,home+b*V,width+b*V,record+b*R);return;}
 I reg=home[b*V+v]>=0?home[b*V+v]:bank[b*V+v]?16:10;
 I tmp=record[b*R+V+C+q],slot=record[b*R+v];
 if(!phase){if(home[b*V+s]<0)PUT(132,width[b*V+s],reg,2,reg,13,slot,0,0);PUT(133,width[b*V+s],-1,13,tmp,2,reg,0,0);}
 else {PUT(132,width[b*V+d],reg,2,reg,13,tmp,0,0);if(home[b*V+d]<0)PUT(133,width[b*V+d],-1,13,slot,2,reg,0,0);}
}
void ncc_e2_rw_finish(I B,I O,I H,I K,I G,I T,const I*bodyoffsets,const I*edgeoffsets,const I*originalblocks,
 const I*edgeblocks,const I*edges,const I*blocks,const unsigned char*allocated_valid,const U*errors,I*total,unsigned char*valid,
 I*boundaries,I*functions,U*alloc_status){
 I b=batch_id(),j=lane_id();
 if(j==0){I n=bodyoffsets[b*(O+1)+O]+edgeoffsets[b*(T+1)+T];if(n>H)alloc_status[b]|=16u;alloc_status[b]|=errors[b];int ok=allocated_valid[b]&&!alloc_status[b]&&n<=H;valid[b]=ok;total[b]=ok?n:0;}
 if(j<=K)boundaries[b*(K+G+1)+j]=bodyoffsets[b*(O+1)+originalblocks[b*(K+1)+j]];
 if(j<K)functions[b*(K+G)+j]=blocks[(b*K+j)*4];
 if(j<=G&&j>0)boundaries[b*(K+G+1)+K+j]=bodyoffsets[b*(O+1)+O]+edgeblocks[b*(G+1)+j];
 if(j<G){I pred=edges[(b*G+j)*2];functions[b*(K+G)+K+j]=pred>=0&&pred<K?blocks[(b*K+pred)*4]:-1;}
}
