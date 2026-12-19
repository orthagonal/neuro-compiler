#ifndef NCC_LITERAL_BYTES_H
#define NCC_LITERAL_BYTES_H
#include <stddef.h>
/* Ordinary ASCII narrow literals. Reject wide/UTF prefixes and overflows. */
static int ncc_hex(unsigned char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static int ncc_literal_bytes(const char *w,int quote,unsigned char *out,size_t cap){size_t n=0;if(*w++!=quote)return -1;while(*w&&*w!=quote){unsigned v=(unsigned char)*w++;if(v=='\\'){v=(unsigned char)*w++;if(!v)return -1;if(v=='n')v=10;else if(v=='r')v=13;else if(v=='t')v=9;else if(v=='v')v=11;else if(v=='f')v=12;else if(v=='a')v=7;else if(v=='b')v=8;else if(v=='x'){int d=ncc_hex((unsigned char)*w);if(d<0)return -1;v=0;while((d=ncc_hex((unsigned char)*w))>=0){v=v*16+(unsigned)d;if(v>255)return -1;w++;}}else if(v>='0'&&v<='7'){v-='0';for(int k=0;k<2&&*w>='0'&&*w<='7';k++)v=v*8+(unsigned)(*w++-'0');}else if(v!='\\'&&v!='\''&&v!='"'&&v!='?')return -1;}if(v>255||n>=cap)return -1;out[n++]=(unsigned char)v;}if(*w!=quote||w[1])return -1;return (int)n;}
#endif
