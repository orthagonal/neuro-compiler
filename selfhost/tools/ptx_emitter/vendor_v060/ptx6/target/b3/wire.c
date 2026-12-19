#include "ssa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int readv(FILE *f,I **v,I n){if(n<0||n>AW*(I)B3_CAP)return 0;*v=malloc((size_t)(n?n:1)*sizeof(I));return *v&&fread(*v,sizeof(I),(size_t)n,f)==(size_t)n;}
static int readargs(FILE *f,I **v,I n,int width){if(n<0||n>B3_CAP)return 0;*v=malloc((size_t)(n?n:1)*AW*sizeof(I));if(!*v)return 0;for(I i=0;i<n;i++){if(fread(*v+i*AW,8,(size_t)width,f)!=(size_t)width)return 0;for(int j=width;j<AW;j++)(*v)[i*AW+j]=-1;}return 1;}
static int argwidth(const I *v,I n){for(I i=0;i<n;i++)for(int j=WIRE_AW1;j<AW;j++)if(v[i*AW+j]>=0)return AW;return WIRE_AW1;}
static int writeargs(FILE *f,const I *v,I n,int width){for(I i=0;i<n;i++)if(fwrite(v+AW*i,8,(size_t)width,f)!=(size_t)width)return 0;return 1;}
void b3_plan_free(Plan *p){free(p->blocks);free(p->vp);free(p->vt);free(p->ev);free(p->args);free(p->targets);free(p->mem);free(p->edges);free(p->order);free(p->origins);free(p->globals);free(p->relocs);free(p->data);memset(p,0,sizeof *p);}
int b3_plan_read(const char *path,Plan *p){memset(p,0,sizeof *p);FILE *f=fopen(path,"rb");if(!f)return 0;char magic[8];I h[6];int ok=fread(magic,1,8,f)==8&&(!memcmp(magic,"NCCPLAN1",8)||!memcmp(magic,"NCCPLAN2",8)||!memcmp(magic,"NCCPLAN3",8))&&fread(h,8,6,f)==6;if(ok){for(int j=0;j<6;j++)if(h[j]<0||h[j]>B3_CAP)ok=0;}if(ok){p->nf=h[0];p->nb=h[1];p->ne=h[2];p->nv=h[3];p->nedge=h[4];p->nu=h[5];ok=readv(f,&p->blocks,4*p->nb)&&readv(f,&p->vp,p->nf+1)&&readv(f,&p->vt,p->nv)&&readv(f,&p->ev,7*p->ne)&&readargs(f,&p->args,p->ne,magic[7]=='1'?WIRE_AW1:AW)&&readv(f,&p->targets,2*p->ne)&&readv(f,&p->mem,p->ne)&&readv(f,&p->edges,2*p->nedge)&&readv(f,&p->order,p->ne)&&readv(f,&p->origins,p->nf);if(ok&&magic[7]=='3'){I h3[3];ok=fread(h3,8,3,f)==3&&h3[0]>0&&h3[0]<=8192&&h3[1]>0&&h3[1]<=2097152&&h3[2]>=0&&h3[2]<=8192;if(ok){p->ng=h3[0];p->nd=h3[1];p->nr=h3[2];p->data=malloc((size_t)p->nd);ok=p->data&&readv(f,&p->globals,5*p->ng)&&readv(f,&p->relocs,2*p->nr)&&fread(p->data,1,(size_t)p->nd,f)==(size_t)p->nd;}}if(ok)ok=fgetc(f)==EOF&&!ferror(f);}fclose(f);if(!ok)b3_plan_free(p);return ok;}
static int writev(FILE *f,const void *v,I n,size_t size){return fwrite(v,size,n,f)==n;}
#define W(v,k) writev(f,s->v,k,8)
int b3_write(const char *path,const SSA *s){FILE *f=fopen(path,"wb");if(!f)return 0;I h[]={s->n,s->nl,s->nb,s->ne,s->nphi,s->nedge,s->nu};I n=s->n;int width=argwidth(s->args,n);int ok=1;
 if(ok)ok=fwrite(width==AW?"NCCSSA02":"NCCSSA01",1,8,f)==8;
 if(ok)ok=fwrite(h,8,7,f)==7;
 if(ok)ok=W(rows,7*n);
 if(ok)ok=writeargs(f,s->args,n,width);
 if(ok)ok=W(targets,2*n);
 if(ok)ok=W(mem,n);
 if(ok)ok=W(phi,3*s->nphi);
 if(ok)ok=W(edges,2*s->nedge);
 if(ok)ok=W(rep,n);
 if(ok)ok=W(lp,s->nb+1);
 if(ok)ok=W(order,s->ne);
 if(ok)ok=W(call,n);
 if(ok)ok=writev(f,s->reach,s->nb,1);
 if(ok)ok=writev(f,s->active,n,1);
 if(ok)ok=writev(f,s->live,n,1);
 if(ok)ok=writev(f,s->accepted,s->nu,1);if(fclose(f))ok=0;if(!ok)remove(path);return ok;}
int b3_plan_write(const char *path,const Plan *p){FILE *f=fopen(path,"wb");if(!f)return 0;I h[]={p->nf,p->nb,p->ne,p->nv,p->nedge,p->nu};
#define P(v,k) writev(f,p->v,k,8)
 int width=p->ng?AW:argwidth(p->args,p->ne);int ok=1;
 if(ok)ok=fwrite(p->ng?"NCCPLAN3":width==AW?"NCCPLAN2":"NCCPLAN1",1,8,f)==8;
 if(ok)ok=fwrite(h,8,6,f)==6;
 if(ok)ok=P(blocks,4*p->nb);
 if(ok)ok=P(vp,p->nf+1);
 if(ok)ok=P(vt,p->nv);
 if(ok)ok=P(ev,7*p->ne);
 if(ok)ok=writeargs(f,p->args,p->ne,width);
 if(ok)ok=P(targets,2*p->ne);
 if(ok)ok=P(mem,p->ne);
 if(ok)ok=P(edges,2*p->nedge);
 if(ok)ok=P(order,p->ne);
 if(ok)ok=P(origins,p->nf);if(ok&&p->ng){I h3[]={p->ng,p->nd,p->nr};ok=fwrite(h3,8,3,f)==3;
 if(ok)ok=P(globals,5*p->ng);
 if(ok)ok=P(relocs,2*p->nr);
 if(ok)ok=fwrite(p->data,1,(size_t)p->nd,f)==(size_t)p->nd;}if(fclose(f))ok=0;if(!ok)remove(path);return ok;
#undef P
}
