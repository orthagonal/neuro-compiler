/* Offline fixture generator: serial reference plus exact indexed parity. */
#define R20_FIXTURE_ONLY
#include "test_effects.c"
#undef gplan
static void emit(FILE *f, Unit *s,int site,int expected){
 static Unit ref,got,copy;static R20GPlan p,q;memcpy(&copy,s,sizeof copy);memset(&ref,0xa5,sizeof ref);memset(&got,0xa5,sizeof got);
 gplan(view(s),view(&ref),site,1,&p);parallel_plan(view(s),view(&got),site,1,&q);
 assert(p.ok==expected&&q.ok==expected);for(int i=0;i<N;i++){gwrite(view(s),view(&ref),&p,i);gwrite(view(s),view(&got),&q,i);}
 assert(!memcmp(&ref,&got,sizeof ref)&&!memcmp(&copy,s,sizeof copy));GI meta[3]={site,1,expected};assert(fwrite(s,sizeof *s,1,f)==1&&fwrite(meta,sizeof meta,1,f)==1&&fwrite(&ref,sizeof ref,1,f)==1);
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"wb");assert(f);GI hdr[3]={0x5232304d45LL,sizeof(Unit),24};assert(fwrite(hdr,sizeof hdr,1,f)==1);static Unit s,bad;int yes=0,no=0;
 for(int join=0;join<2;join++)for(int nested=0;nested<2;nested++){
 int site=effects(&s,join,nested);emit(f,&s,site,1);yes++;
 bad=s;for(int i=0,j=bad.c[5]-1;i<j;i++,j--)for(int k=0;k<2;k++){GI x=bad.e[2*i+k];bad.e[2*i+k]=bad.e[2*j+k];bad.e[2*j+k]=x;}for(int i=0,j=bad.c[4]-1;i<j;i++,j--)for(int k=0;k<3;k++){GI x=bad.ph[3*i+k];bad.ph[3*i+k]=bad.ph[3*j+k];bad.ph[3*j+k]=x;}emit(f,&bad,site,1);yes++;
 int j=-1;for(int i=0;i<s.c[4];i++)if(s.ph[3*i]==2){j=i;break;}assert(j>=0);
 bad=s;phi(&bad,bad.ph[3*j],bad.ph[3*j+1],bad.ph[3*j+2]);emit(f,&bad,site,0);no++;
 bad=s;for(int i=j;i<bad.c[4]-1;i++)for(int k=0;k<3;k++)bad.ph[3*i+k]=bad.ph[3*(i+1)+k];bad.c[4]--;emit(f,&bad,site,0);no++;
 bad=s;bad.ph[3*j+1]=6;emit(f,&bad,site,0);no++;
 bad=s;bad.ph[3*j+2]=3;emit(f,&bad,site,0);no++;
 }
 assert(yes==8&&no==16);fclose(f);printf("Memory edge/PHI cases: %d accepted, %d rejected, exact serial/indexed parity and source preservation\n",yes,no);}
