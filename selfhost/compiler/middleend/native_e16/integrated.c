#include "integrated.h"
int e16_compile_plan(E16Cuda*c,const E2Plan*p,const E2SymbolInput*s,E2I n,E2I m,E2I text,E2I obj,const E6Assets*a,const E15Assets*g,E2I*h,E11Candidates*q,E12Inline*w,int tile,E2I tiles,E2Compilation*out){const E2Runtime*r=e16_cuda_runtime(c);if(!r)return 1;return e15_compile_plan(r,r,r,p,s,n,m,text,obj,a,g,h,q,w,tile,tiles,out);}
