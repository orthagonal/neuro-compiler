#include "compiler/shared/device_abi/device.h"
#include "../../b3/ops.h"
#include "../../b456/ids.h"
typedef I BI;
// Standalone x86-64 SysV constrained MIR. Numeric ABI is documented in MIR.md.

static BI ncc_dev_e2_mir_width(BI t){if(t==2||t==3||t==12)return 8;if(t==4||t==5)return 16;if(t==6||t==7||t==10)return 32;if(t==8||t==9||t==11||(t>=16&&t!=((BI)1<<52)))return 64;return 0;}
static int ncc_dev_e2_mir_floating(BI t){return t==10||t==11;}
static int ncc_dev_e2_mir_signed_type(BI t){return t==2||t==4||t==6||t==8;}
static BI ncc_dev_e2_mir_elem_size(BI t){
    if(t>=16777216&&t<134217728)return ncc_dev_e2_mir_width(t-16777216)/8;
    if(t>=18&&t<=28)return ncc_dev_e2_mir_width(t-16)/8;
    return 0;
}
static int ncc_dev_e2_mir_condition(BI op){const int c[]={4,5,12,14,15,13,2,6,7,3};return c[op-OP_eq];}
static int ncc_dev_e2_mir_result_code(BI op,BI t,BI xt,BI yt){
    BI w=ncc_dev_e2_mir_width(t),sw=ncc_dev_e2_mir_width(xt),yw=ncc_dev_e2_mir_width(yt);int d=w==8?0:w==16?1:w==32?2:w==64?3:-1;
    switch(op){
    case OP_mem_start:return 0;
    case OP_phi:return t==1?0:M_PHI;
    case OP_arg:return ncc_dev_e2_mir_floating(t)?M_NCC_FPARG:128;
    case OP_const:return ncc_dev_e2_mir_floating(t)?129:(d>=0?M_MOV8ri+13*d:0);
    case OP_copy:return M_COPY;
    case OP_alloca:return M_NCC_STACKADDR;
    case OP_gep:return M_NCC_GEP;
    case OP_ptrdiff:return M_NCC_PTRDIFF;
    case OP_fieldptr:return M_LEA64r;
    case OP_funcaddr:return M_NCC_FUNCADDR;
    case OP_globaladdr:return M_NCC_GLOBALADDR;
    case OP_extaddr:return M_NCC_EXTADDR;
    case OP_call:return M_NCC_CALL;
    case OP_icall:return M_NCC_ICALL;
    case OP_extcall:return M_NCC_EXTCALL;
    case OP_ret:return M_RET64;
    case OP_unreachable:return 130;
    case OP_br:return M_JMP_1;
    case OP_cbr:return ncc_dev_e2_mir_floating(xt)?131:M_CMP8ri+13*(sw==8?0:sw==16?1:sw==32?2:3);
    case OP_bool:case OP_lnot:return ncc_dev_e2_mir_floating(xt)?(op==OP_bool?M_NCC_FPBOOL:M_NCC_FPLNOT):M_CMP8ri+13*(sw==8?0:sw==16?1:sw==32?2:3);
    case OP_cast:case OP_ptrcast:
        if(ncc_dev_e2_mir_floating(xt)&&t==12)return M_NCC_FPBOOL;
        if(ncc_dev_e2_mir_floating(xt)||ncc_dev_e2_mir_floating(t))return M_NCC_FPCAST;
        if(t==12)return M_NCC_BOOLCAST;
        if(w==sw)return M_COPY;
        if(sw==32&&w==64)return ncc_dev_e2_mir_signed_type(xt)?M_NCC_SEXT32:M_SUBREG_TO_REG;
        if(sw==64&&w==32)return M_NCC_TRUNC64;
        return M_NCC_CAST;
    case OP_load:case OP_vload:case OP_abi_load:return d>=0?M_MOV8rm+13*d:0;
    case OP_store:case OP_vstore:case OP_abi_store:return yw?M_MOV8mr+13*(yw==8?0:yw==16?1:yw==32?2:3):0;
    case OP_sdiv:return M_NCC_SDIV;case OP_udiv:return M_NCC_UDIV;
    case OP_srem:return M_NCC_SREM;case OP_urem:return M_NCC_UREM;
    case OP_shl:return M_NCC_SHL;case OP_ashr:return M_NCC_ASHR;case OP_lshr:return M_NCC_LSHR;
    }
    if(op>=OP_eq&&op<=OP_uge)return M_CMP8rr+13*(sw==8?0:sw==16?1:sw==32?2:3);
    if(op>=OP_fadd&&op<=OP_fge)return M_NCC_FADD+op-OP_fadd;
    if(d>=0)switch(op){
    case OP_add:return M_ADD8rr+13*d;case OP_sub:return M_SUB8rr+13*d;
    case OP_mul:return M_IMUL8rr+13*d;case OP_and:return M_AND8rr+13*d;
    case OP_or:return M_OR8rr+13*d;case OP_xor:return M_XOR8rr+13*d;
    case OP_neg:return M_NEG8r+13*d;case OP_not:return M_NOT8r+13*d;
    }
    return -1;
}

void ncc_e2_mir_rank_events(BI C,BI E,const BI *counts,const BI *order,const U *producer,BI *rank,U *status){
    BI b=batch_id(),j=lane_id();
    BI n=counts[8*b],nl=counts[8*b+1],ne=counts[8*b+3];
    if(j>=E||producer[b])return;
    if(n<0||n>C||nl<0||nl>n||ne<0||ne>E||nl+ne!=n){if(!j)ncc_ptx_atomic_or_u32(status+b,1u);return;}
    if(j<ne){BI i=order[b*E+j];if(i<nl||i>=n){ncc_ptx_atomic_or_u32(status+b,2u);return;}
        unsigned long long old=ncc_ptx_atomic_cas_u64((unsigned long long*)(rank+b*C+i),~0ull,(unsigned long long)(nl+j));
        if(old!=~0ull)ncc_ptx_atomic_or_u32(status+b,2u);
    }
}

void ncc_e2_mir_plan_rows(BI C,BI E,BI K,BI F,const BI *counts,const BI *rows,const BI *args,
    const unsigned char *live,const BI *targets,const BI *call,const BI *rank,
    const U *producer,BI *keys,BI *length,BI *parameter_types,U *status){
    BI b=batch_id(),i=lane_id();int lane=0;
    if(i>=C)return;
    BI q=b*C+i,n=counts[8*b],nl=counts[8*b+1],nb=counts[8*b+2],ne=counts[8*b+3],nf=counts[8*b+7];
    if(!lane){keys[q]=0x7fffffffffffffffLL;length[q]=0;}
    if(producer[b]||n<0||n>C||nl<0||nl>n||ne<0||ne>E||nl+ne!=n||nb<0||nb>K||nf<0||nf>F){if(!i&&!lane&&!producer[b])ncc_ptx_atomic_or_u32(status+b,1u);return;}
    if(i>=n)return;
    rows+=b*C*7;args+=b*C*32;live+=b*C;targets+=b*C*2;call+=b*C;
    BI op=rows[7*i],t=rows[7*i+1],block=rows[7*i+2],f=rows[7*i+3];
    BI r=i<nl?i:rank[q];int bad=block<0||block>=nb||f<0||f>=nf||r<0||r>=n;
    for(int lane2=0;lane2<32;lane2++){BI a=args[32*i+lane2];bad|=a< -1||a>=n;if(a>=0&&a<n&&live[i])bad|=!live[a]||rows[7*a+3]!=f;}
    if(bad){if(!lane)ncc_ptx_atomic_or_u32(status+b,2u);return;}
    if(!lane)keys[q]=block*(C+1)+r;
    if(!live[i])return;
    if(lane)return;
    BI x=args[32*i],y=args[32*i+1],xt=x>=0?rows[7*x+1]:0,yt=y>=0?rows[7*y+1]:0;
    int code=ncc_dev_e2_mir_result_code(op,t,xt,yt);BI len=1;
    if(op<0||op>=OP_COUNT||code<0){ncc_ptx_atomic_or_u32(status+b,4u);return;}
    if(op==OP_mem_start||(op==OP_phi&&t==1)){length[q]=0;return;}
    if(!code){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    // Required operands and type constraints, checked before expansion gathers.
    int unary=op==OP_copy||op==OP_neg||op==OP_not||op==OP_bool||op==OP_lnot||op==OP_cast||op==OP_ptrcast||op==OP_fieldptr||op==OP_load||op==OP_vload||op==OP_abi_load||op==OP_fneg||op==OP_cbr;
    int binary=(op>=OP_add&&op<=OP_uge)||op==OP_gep||op==OP_ptrdiff||op==OP_store||op==OP_vstore||op==OP_abi_store||(op>=OP_fadd&&op<=OP_fge&&op!=OP_fneg);
    if((unary&&x<0)||(binary&&(x<0||y<0))){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    if((op>=OP_eq&&op<=OP_uge)||((op==OP_bool||op==OP_lnot)&&!ncc_dev_e2_mir_floating(xt)))len=4;
    if(op==OP_cbr)len=3;
    if(op==OP_ptrdiff)len=3;
    if(op==OP_gep||op==OP_ptrdiff){BI scale=ncc_dev_e2_mir_elem_size(op==OP_gep?t:xt);if(!scale||(op==OP_gep&&ncc_dev_e2_mir_width(yt)!=64)){ncc_ptx_atomic_or_u32(status+b,8u);return;}}
    if(op==OP_alloca){BI size=(t>1048576&&t<2097152)?1:ncc_dev_e2_mir_elem_size(t);if(size<1||rows[7*i+5]<1||rows[7*i+5]>0x7fffffffffffffffLL/size){ncc_ptx_atomic_or_u32(status+b,8u);return;}}
    if(op==OP_br||op==OP_cbr){for(int j=0;j<(op==OP_br?1:2);j++){BI dest=targets[2*i+j];if(dest<0||dest>=nb){ncc_ptx_atomic_or_u32(status+b,2u);return;}}}
    if((op==OP_call||op==OP_funcaddr)&&(call[i]<0||call[i]>=nf)){ncc_ptx_atomic_or_u32(status+b,2u);return;}
    if(op==OP_icall&&x<0){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    if((op==OP_sdiv||op==OP_udiv||op==OP_srem||op==OP_urem||op==OP_shl||op==OP_ashr||op==OP_lshr)&&ncc_dev_e2_mir_width(t)<32){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    if(op==OP_arg){BI arg=rows[7*i+5];if(arg<0||arg>=32||!ncc_dev_e2_mir_width(t)){ncc_ptx_atomic_or_u32(status+b,8u);return;}
        unsigned long long old=ncc_ptx_atomic_cas_u64((unsigned long long*)(parameter_types+(b*F+f)*32+arg),0ull,(unsigned long long)t);
        if(old)ncc_ptx_atomic_or_u32(status+b,8u);
    }
    if((op>=OP_fadd&&op<=OP_fge)&&(!ncc_dev_e2_mir_floating(xt)||(op!=OP_fneg&&!ncc_dev_e2_mir_floating(yt)))){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    if((op==OP_cast||op==OP_ptrcast)&&(!ncc_dev_e2_mir_width(t)||!ncc_dev_e2_mir_width(xt))){ncc_ptx_atomic_or_u32(status+b,8u);return;}
    length[q]=len;
}

// Header fields: code,width,source,step,block,function,type,payload,mem,call,
// flags,def,source_type,condition,implicit_use,implicit_def.
void ncc_dev_e2_mir_put(BI *zh,BI *zo,const BI *rows,const BI *args,const BI *mem,const BI *call,BI i,BI step,BI code,BI w,BI def,BI use,BI defs){BI *hh=zh+16*step;for(int jj=0;jj<16;jj++)hh[jj]=0;hh[0]=code;hh[1]=w;hh[2]=i;hh[3]=step;hh[4]=rows[7*i+2];hh[5]=rows[7*i+3];hh[6]=rows[7*i+1];hh[7]=rows[7*i+5];hh[8]=mem[i];hh[9]=call[i];hh[11]=def;hh[12]=args[32*i]>=0?rows[7*args[32*i]+1]:0;hh[13]=-1;hh[14]=use;hh[15]=defs;for(int jj=0;jj<14;jj++)zo[14*step+jj]=0;}
void ncc_dev_e2_mir_operand(BI *zo,BI step,BI slot,BI kind,BI value){BI pp=14*step+2*slot;zo[pp]=kind;zo[pp+1]=value;}
#define put(z,step,code,w,def,use,defs) ncc_dev_e2_mir_put(zh,zo,rows,args,mem,call,i,(BI)(step),(BI)(code),(BI)(w),(BI)(def),(BI)(use),(BI)(defs))
#define operand(z,step,slot,kind,value) ncc_dev_e2_mir_operand(zo,(BI)(step),(BI)(slot),(BI)(kind),(BI)(value))
#define flags(z,step,bits) {zh[16*(step)+10]=(bits);}
#define cc(z,step,cond) {zh[16*(step)+13]=(cond);}
void ncc_e2_mir_expand_rows(BI C,BI E,BI F,BI O,const BI *counts,const BI *rows,const BI *args,
    const unsigned char *live,const BI *targets,const BI *mem,const BI *call,
    const BI *permutation,const BI *offsets,const BI *parameter_types,const U *producer,
    BI *headers,BI *operands,BI *abi,const U *status,U *errors){
    BI b=batch_id(),j=lane_id();int lane=0;
    if(j>=C||producer[b]||status[b])return;
    BI n=counts[8*b],i=permutation[b*C+j],start=offsets[b*(C+1)+j],end=offsets[b*(C+1)+j+1];
    if(i>=n||start==end)return;
    if(end>O){if(!lane)ncc_ptx_atomic_or_u32(errors+b,16u);return;}
    rows+=b*C*7;args+=b*C*32;targets+=b*C*2;mem+=b*C;call+=b*C;abi+=b*C*32;
    BI op=rows[7*i],t=rows[7*i+1],x=args[32*i],y=args[32*i+1];BI xt=x>=0?rows[7*x+1]:0,yt=y>=0?rows[7*y+1]:0;
    BI w=ncc_dev_e2_mir_width(t),sw=ncc_dev_e2_mir_width(xt),yw=ncc_dev_e2_mir_width(yt),tmp=n+2*i;int code=ncc_dev_e2_mir_result_code(op,t,xt,yt);
    // Calls retain every virtual operand in SSA args, with explicit ABI locations.
    int iscall=op==OP_call||op==OP_icall||op==OP_extcall;
    int first=op==OP_icall?1:0;
    const int regs[]={7,6,2,1,8,9};int gr=0,fr=0,spills=0;
    for(int lane2=0;lane2<32;lane2++){BI arg=args[32*i+lane2];int present=iscall&&lane2>=first&&arg>=0;int isfp=present&&ncc_dev_e2_mir_floating(rows[7*arg+1]);BI loc=-1;if(present){if(isfp){if(fr<8)loc=((BI)6<<32)+fr;else {loc=((BI)7<<32)+8*spills;spills++;}fr++;}else {if(gr<6)loc=((BI)5<<32)+regs[gr];else {loc=((BI)7<<32)+8*spills;spills++;}gr++;}}abi[32*i+lane2]=loc;}
    BI *zh=headers+(b*O+start)*16,*zo=operands+(b*O+start)*14;
    const BI FLAGS=1LL<<32;BI clobber=0x0fc7LL|((BI)0xffff<<16)|FLAGS;
    int cmp=(op>=OP_eq&&op<=OP_uge)||((op==OP_bool||op==OP_lnot)&&!ncc_dev_e2_mir_floating(xt));
    if(cmp){
        put(&z,0,M_MOV32ri,32,tmp,0,0);operand(&z,0,0,1,tmp);operand(&z,0,1,4,0);
        put(&z,1,M_MOV32ri,32,tmp+1,0,0);operand(&z,1,0,1,tmp+1);operand(&z,1,1,4,1);
        put(&z,2,code,sw,-1,0,FLAGS);operand(&z,2,0,1,x);operand(&z,2,1,(op==OP_bool||op==OP_lnot)?4:1,(op==OP_bool||op==OP_lnot)?0:y);
        put(&z,3,M_CMOV32rr,32,i,FLAGS,0);operand(&z,3,0,1,i);operand(&z,3,1,1,tmp);operand(&z,3,2,1,tmp+1);cc(&z,3,op==OP_bool?5:op==OP_lnot?4:ncc_dev_e2_mir_condition(op));flags(&z,3,64);return;
    }
    if(op==OP_cbr){
        put(&z,0,code,sw,-1,0,FLAGS);operand(&z,0,0,1,x);operand(&z,0,1,4,0);
        put(&z,1,M_JCC_1,0,-1,FLAGS,0);operand(&z,1,0,3,targets[2*i]);cc(&z,1,5);flags(&z,1,4);
        put(&z,2,M_JMP_1,0,-1,0,0);operand(&z,2,0,3,targets[2*i+1]);flags(&z,2,4);return;
    }
    if(op==OP_ptrdiff){
        BI scale=ncc_dev_e2_mir_elem_size(xt);put(&z,0,M_SUB64rr,64,tmp,0,FLAGS);operand(&z,0,0,1,tmp);operand(&z,0,1,1,x);operand(&z,0,2,1,y);flags(&z,0,64);
        put(&z,1,M_MOV64ri,64,tmp+1,0,0);operand(&z,1,0,1,tmp+1);operand(&z,1,1,4,scale);
        put(&z,2,M_NCC_SDIV,64,i,5,5|FLAGS);operand(&z,2,0,1,i);operand(&z,2,1,1,tmp);operand(&z,2,2,1,tmp+1);return;
    }
    BI def=(w&&op!=OP_store&&op!=OP_vstore&&op!=OP_abi_store)?i:-1;
    put(&z,0,code,w,def,0,0);if(def>=0)operand(&z,0,0,1,i);
    if((op>=OP_add&&op<=OP_uge&&!(op>=OP_sdiv&&op<=OP_urem))||op==OP_neg||op==OP_not||(op>=OP_fadd&&op<=OP_fdiv))flags(&z,0,64);
    if((op>=OP_add&&op<=OP_uge)||op==OP_neg||op==OP_bool||op==OP_lnot||op==OP_cast||op==OP_ptrcast||(op>=OP_feq&&op<=OP_fge))zh[15]=FLAGS;
    if(op==OP_arg){
        int ordinal=(int)rows[7*i+5],ng=0,nf=0,ns=0;const BI *pt=parameter_types+(b*F+rows[7*i+3])*32;
        for(int k=0;k<ordinal;k++){if(!pt[k]){ncc_ptx_atomic_or_u32(errors+b,8u);return;}if(ncc_dev_e2_mir_floating(pt[k])){if(nf++>=8)ns++;}else if(ng++>=6)ns++;}
        BI kind=ncc_dev_e2_mir_floating(t)?(nf<8?6:7):(ng<6?5:7),loc=kind==7?16+ns*8:kind==6?nf:regs[ng];
        operand(&z,0,1,kind,loc);flags(&z,0,8);return;
    }
    if(op==OP_const){operand(&z,0,1,4,rows[7*i+5]);return;}
    if(op==OP_phi){operand(&z,0,1,10,i);flags(&z,0,16);return;}
    if(op==OP_alloca){BI size=(t>1048576&&t<2097152)?1:ncc_dev_e2_mir_elem_size(t);operand(&z,0,1,11,i);operand(&z,0,2,4,size*rows[7*i+5]);operand(&z,0,3,4,16);return;}
    if(op==OP_funcaddr||op==OP_globaladdr||op==OP_extaddr){operand(&z,0,1,op==OP_funcaddr?9:8,op==OP_funcaddr?call[i]:rows[7*i+5]);return;}
    if(iscall){
        operand(&z,0,1,op==OP_icall?1:op==OP_call?9:8,op==OP_icall?x:op==OP_call?call[i]:rows[7*i+5]);
        operand(&z,0,2,12,i);operand(&z,0,3,4,((spills*8+15)/16)*16);operand(&z,0,4,4,fr>8?8:fr);
        flags(&z,0,1|2|8);zh[15]=clobber;return;
    }
    if(op==OP_ret){operand(&z,0,0,x>=0?1:0,x>=0?x:0);if(x>=0)operand(&z,0,1,ncc_dev_e2_mir_floating(xt)?6:5,0);flags(&z,0,4|8);return;}
    if(op==OP_br){operand(&z,0,0,3,targets[2*i]);flags(&z,0,4);return;}
    if(op==OP_unreachable){flags(&z,0,4);return;}
    if(op==OP_load||op==OP_vload||op==OP_abi_load){operand(&z,0,1,1,x);operand(&z,0,2,4,1);operand(&z,0,3,4,0);flags(&z,0,1|(op==OP_vload?32:0));return;}
    if(op==OP_store||op==OP_vstore||op==OP_abi_store){operand(&z,0,0,1,x);operand(&z,0,1,1,y);zh[1]=yw;flags(&z,0,2|(op==OP_vstore?32:0));return;}
    operand(&z,0,1,1,x);
    if(op==OP_gep){operand(&z,0,2,1,y);operand(&z,0,3,4,ncc_dev_e2_mir_elem_size(t));return;}
    if(op==OP_fieldptr){operand(&z,0,2,4,rows[7*i+5]);return;}
    if(op==OP_cast||op==OP_ptrcast){operand(&z,0,2,4,xt);operand(&z,0,3,4,t);return;}
    if(op==OP_sdiv||op==OP_udiv||op==OP_srem||op==OP_urem){zh[14]=5;zh[15]=5|FLAGS;}
    if(op==OP_shl||op==OP_lshr||op==OP_ashr)zh[14]=2;
    if((op>=OP_add&&op<=OP_uge)||(op>=OP_fadd&&op<=OP_fge&&op!=OP_fneg))operand(&z,0,2,1,y);

}

void ncc_e2_mir_finalize(BI B,BI C,BI O,const BI *offsets,const U *producer,U *status,const U *errors,BI *total){
    BI b=lane_id();if(b>=B)return;
    status[b]|=errors[b];
    total[b]=producer[b]||status[b]||offsets[b*(C+1)+C]>O?0:offsets[b*(C+1)+C];
}
