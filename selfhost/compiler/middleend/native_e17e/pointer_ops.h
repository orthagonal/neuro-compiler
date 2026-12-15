#ifndef NCC_E17E_POINTER_OPS_H
#define NCC_E17E_POINTER_OPS_H
#include "legacy/e17_history/native_e2/device.h"
/* Literal E37 conversions.py numeric B3 ABI. */
static int ncc_dev_e17e_fp(I t){return t>=2097152&&t<2097408;}
static int ncc_dev_e17e_ptr(I t){I low=t%16777216;return t>=0&&t<134217728&&(low==16||(low>=18&&low<=27)||(low>1048576&&low<2097152)||(t>=16777216&&ncc_dev_e17e_fp(low)));}
static int ncc_dev_e17e_scalar(I t){return t>=2&&t<=11;}
static int ncc_dev_e17e_int(I t){return t>=2&&t<=9;}
static I ncc_dev_e17e_pointee(I t){return ncc_dev_e17e_ptr(t)?(t>=16777216?t-16777216:t>1048576?1048576-t:t-16):-1;}
static I ncc_dev_e17e_pointer_to(I t){return ncc_dev_e17e_ptr(t)||ncc_dev_e17e_fp(t)?t+16777216:t< -1?1048576-t:ncc_dev_e17e_scalar(t)||t==0?t+16:-1;}
static I ncc_dev_e17e_conv(I s,I d,I z){int p=ncc_dev_e17e_ptr(s),q=ncc_dev_e17e_ptr(d),fp=ncc_dev_e17e_fp(s),fq=ncc_dev_e17e_fp(d);int v=(fp&&fq&&s==d)||(ncc_dev_e17e_int(s)&&fq&&z)||(ncc_dev_e17e_scalar(s)&&ncc_dev_e17e_scalar(d))||(p&&q&&(s==16||d==16||s==d))||(ncc_dev_e17e_int(s)&&q&&z);return v?(s==d?0:p?57:q||fq?3:34):-1;}
static I ncc_dev_e17e_explicit(I s,I d,I z){return (ncc_dev_e17e_ptr(s)&&(ncc_dev_e17e_ptr(d)||d==8||d==9))||(ncc_dev_e17e_fp(s)&&s==d)?57:ncc_dev_e17e_conv(s,d,z);}
#endif
