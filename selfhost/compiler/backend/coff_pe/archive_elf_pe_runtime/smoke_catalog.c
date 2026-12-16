/* Minimal host lane smoke, not GPU execution or full regression. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler/backend/coff_pe/preprocess_expand_expand_impl/preprocess.c"
static unsigned lane;
unsigned ncc_ptx_ctaid_x(void){return 0;}unsigned ncc_ptx_ctaid_y(void){return 0;}unsigned ncc_ptx_ntid_x(void){return 1;}unsigned ncc_ptx_tid_x(void){return lane;}
unsigned ncc_ptx_atomic_or_u32(unsigned*s,unsigned v){unsigned a=*s;*s|=v;return a;}
int main(void){enum{F=4,N=2048,C=512};B *raw=calloc(F,N),*sp=calloc(F,N),*normal=calloc(F,N),*flat=calloc(N,1),*names=calloc(F,256),*lines=calloc(N,C),*scratch=calloc(PP_LANES,PP_WORK_BYTES);I *rows=calloc(N*ROW,8),*counts=calloc(N,8),*prefix=calloc(N+1,8);if(!raw||!sp||!normal||!flat||!names||!lines||!scratch||!rows||!counts||!prefix)return 2;
 const char *src[]={"#define BASE 4\n#if 0\n#include \"missing.h\"\n#endif\n#include \"dir/a.h\"\n#include \"dir/a.h\"\nint f(void){return SCALE(BASE);}\n", "#ifndef A_H\n#define A_H\n#include \"b.h\"\n#define SCALE(x) ((x)*FACTOR)\n#endif\n", "#define FACTOR 3\n", "#define FACTOR 99\n"};const char*ns[]={"","dir/a.h","dir/b.h","b.h"};I len[F],nl[F];for(int k=0;k<F;k++){len[k]=strlen(src[k]);memcpy(raw+k*N,src[k],len[k]);memcpy(names+k*256,ns[k],strlen(ns[k]));}B out[C];I length;U status=0;
 for(lane=0;lane<C;lane++)ncc_bi_clear(C,out,&status,&length);for(lane=0;lane<F;lane++)ncc_bk_normalize(F,N,raw,len,sp,normal,nl,&status);lane=0;ncc_bk_flatten(F,N,N,0,normal,nl,names,flat,rows,&status,scratch);for(lane=0;lane<PP_LANES;lane++)ncc_bi_expand_pass(N,C,PP_LANES,0,0,flat,rows,counts,prefix,out,&status,scratch);for(I k=0;k<N;k++)prefix[k+1]=prefix[k]+counts[k];for(lane=0;lane<PP_LANES;lane++)ncc_bi_expand_pass(N,C,PP_LANES,0,1,flat,rows,counts,prefix,out,&status,scratch);lane=0;ncc_bi_finish(N,prefix,&status,&length);
 const char *expected="int f ( void ) { return ( ( 4 ) * 3 ) ; }\n";int ok=!status&&length==(I)strlen(expected)&&!memcmp(out,expected,length);printf("include catalog smoke: %s; status=%u; bytes=%lld\n",ok?"PASS":"FAIL",status,length);if(length>0&&length<=C)fwrite(out,1,length,stdout);
 free(raw);free(sp);free(normal);free(flat);free(names);free(lines);free(scratch);free(rows);free(counts);free(prefix);return !ok;}
