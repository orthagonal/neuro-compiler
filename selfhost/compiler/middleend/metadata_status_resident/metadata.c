#include "legacy/e17_history/native_e2/device.h"
/* Convert already-native row layouts into the original E37 structure-of-arrays
 * metadata. Each lane owns one row; no sorting, inference or host decisions. */
void ncc_e17au_metadata(I N,I T,const U*status,const I*lex,const I*sig,const I*ordinary,const I*types,const I*strings,const I*fp,I*spans,unsigned char*flags,I*values,unsigned char*valid,I*offset,I*length,I*shortfp){
 I j=lane_id();if(*status)return;
 if(j<T){spans[2*j]=lex[4*j];spans[2*j+1]=lex[4*j+1];}
 if(j<N){for(int k=0;k<7;k++)flags[k*N+j]=sig[10*j+k]!=0;
 values[j]=sig[10*j+7];values[N+j]=sig[10*j+8];values[2*N+j]=sig[10*j+9];values[3*N+j]=ordinary[6*j+2];values[4*N+j]=types[9*j+1];values[5*N+j]=types[9*j+3];
 valid[j]=strings[3*j]!=0;offset[j]=strings[3*j+1];length[j]=strings[3*j+2];}
 if(j<256)for(int k=0;k<6;k++)shortfp[6*j+k]=fp[34*j+k];
}
