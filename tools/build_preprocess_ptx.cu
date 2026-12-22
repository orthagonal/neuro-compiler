#define NCC_CUDA_BRIDGE
#include "../selfhost/compiler/shared/device_abi/device.h"
// NVCC on Windows lacks the C frontend's checked arithmetic builtins.
// Compute low bits unsigned to avoid signed overflow in the bridge itself.
__device__ bool pp_add(I a,I b,I*out){
    *out=(I)((unsigned long long)a+(unsigned long long)b);
    return ((a^*out)&(b^*out))<0;
}
__device__ bool pp_sub(I a,I b,I*out){
    *out=(I)((unsigned long long)a-(unsigned long long)b);
    return ((a^b)&(a^*out))<0;
}
__device__ bool pp_mul(I a,I b,I*out){
    *out=(I)((unsigned long long)a*(unsigned long long)b);
    return __mul64hi(a,b)!=(*out<0?-1LL:0LL);
}
#define __builtin_add_overflow pp_add
#define __builtin_sub_overflow pp_sub
#define __builtin_mul_overflow pp_mul
#define _Static_assert static_assert
#define ncc_ptx_ctaid_x() ((unsigned)blockIdx.x)
#define ncc_ptx_ctaid_y() ((unsigned)blockIdx.y)
#define ncc_ptx_ntid_x() ((unsigned)blockDim.x)
#define ncc_ptx_tid_x() ((unsigned)threadIdx.x)
#define ncc_ptx_atomic_or_u32 atomicOr
#define ncc_ptx_atomic_or_u64 atomicOr
#define ncc_ptx_atomic_cas_u64 atomicCAS
#define ncc_ptx_atomic_add_u64 atomicAdd
#define ncc_ptx_atomic_exch_u64 atomicExch
#define static static __device__
#define void __device__ void
#define ncc_bi_clear ncc_bi_clear_impl
#define ncc_bi_marks ncc_bi_marks_impl
#define ncc_bi_splice ncc_bi_splice_impl
#define ncc_bi_normalize ncc_bi_normalize_impl
#define ncc_bi_directives ncc_bi_directives_impl
#define ncc_bi_activate ncc_bi_activate_impl
#define ncc_bi_expand ncc_bi_expand_impl
#define ncc_bi_expand_pass ncc_bi_expand_pass_impl
#define ncc_bk_normalize ncc_bk_normalize_impl
#define ncc_bk_flatten ncc_bk_flatten_impl
#define ncc_bi_pack ncc_bi_pack_impl
#define ncc_bi_finish ncc_bi_finish_impl
#define ncc_bi_gate ncc_bi_gate_impl
#define ncc_cb_plain_validate ncc_cb_plain_validate_impl
#define ncc_cb_plain_copy ncc_cb_plain_copy_impl
#include "../selfhost/compiler/backend/coff_pe/preprocess_expand_expand_impl/preprocess.c"
#undef ncc_bi_clear
#undef ncc_bi_marks
#undef ncc_bi_splice
#undef ncc_bi_normalize
#undef ncc_bi_directives
#undef ncc_bi_activate
#undef ncc_bi_expand
#undef ncc_bi_expand_pass
#undef ncc_bk_normalize
#undef ncc_bk_flatten
#undef ncc_bi_pack
#undef ncc_bi_finish
#undef ncc_bi_gate
#undef ncc_cb_plain_validate
#undef ncc_cb_plain_copy
#undef void
#undef static

extern "C" __global__ void ncc_bi_clear(I cap,unsigned char*out,unsigned*status,I*length){ncc_bi_clear_impl(cap,out,status,length);}
extern "C" __global__ void ncc_bi_marks(I N,const unsigned char*s,I*keep,unsigned*status){ncc_bi_marks_impl(N,s,keep,status);}
extern "C" __global__ void ncc_bi_splice(I N,const unsigned char*s,const I*keep,const I*prefix,unsigned char*out,I*length){ncc_bi_splice_impl(N,s,keep,prefix,out,length);}
extern "C" __global__ void ncc_bi_normalize(I N,const unsigned char*s,const I*length,unsigned char*out,unsigned*status){ncc_bi_normalize_impl(N,s,length,out,status);}
extern "C" __global__ void ncc_bi_directives(I N,const unsigned char*s,const I*length,I*rows,const unsigned*status){ncc_bi_directives_impl(N,s,length,rows,status);}
extern "C" __global__ void ncc_bi_activate(I N,int win,const unsigned char*s,I*rows,unsigned*status,unsigned char*scratch){ncc_bi_activate_impl(N,win,s,rows,status,scratch);}
extern "C" __global__ void ncc_bi_expand(I N,I CAP,int win,const unsigned char*s,const I*rows,I*counts,unsigned char*lines,unsigned*status,unsigned char*scratch){ncc_bi_expand_impl(N,CAP,win,s,rows,counts,lines,status,scratch);}
extern "C" __global__ void ncc_bi_expand_pass(I N,I CAP,I lanes,int win,int emit,const unsigned char*s,const I*rows,I*counts,const I*prefix,unsigned char*out,unsigned*status,unsigned char*scratch){ncc_bi_expand_pass_impl(N,CAP,lanes,win,emit,s,rows,counts,prefix,out,status,scratch);}
extern "C" __global__ void ncc_bk_normalize(I files,I stride,const unsigned char*raw,const I*lens,unsigned char*spliced,unsigned char*normal,I*nl,unsigned*status){ncc_bk_normalize_impl(files,stride,raw,lens,spliced,normal,nl,status);}
extern "C" __global__ void ncc_bk_flatten(I files,I stride,I capacity,int win,const unsigned char*normal,const I*nl,const unsigned char*names,unsigned char*flat,I*rows,unsigned*status,unsigned char*scratch){ncc_bk_flatten_impl(files,stride,capacity,win,normal,nl,names,flat,rows,status,scratch);}
extern "C" __global__ void ncc_bi_pack(I N,I CAP,const I*counts,const I*prefix,const unsigned char*lines,unsigned char*out,unsigned*status){ncc_bi_pack_impl(N,CAP,counts,prefix,lines,out,status);}
extern "C" __global__ void ncc_bi_finish(I N,const I*prefix,const unsigned*status,I*length){ncc_bi_finish_impl(N,prefix,status,length);}
extern "C" __global__ void ncc_bi_gate(const unsigned*pre,unsigned*status,I*count,unsigned char*valid){ncc_bi_gate_impl(pre,status,count,valid);}
extern "C" __global__ void ncc_cb_plain_validate(I N,I CAP,int win,const unsigned char*s,const I*ns,unsigned*status){ncc_cb_plain_validate_impl(N,CAP,win,s,ns,status);}
extern "C" __global__ void ncc_cb_plain_copy(I CAP,const unsigned char*s,const I*ns,const unsigned*status,unsigned char*out,I*length){ncc_cb_plain_copy_impl(CAP,s,ns,status,out,length);}
