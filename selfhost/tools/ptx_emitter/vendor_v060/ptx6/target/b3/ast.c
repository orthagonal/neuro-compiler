#include "ast.h"
#include "../front_limits.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int rd(FILE *f,void *p,size_t size,size_t n){return fread(p,size,n,f)==n;}
static int skip(FILE *f,I n){return n>=0&&n<100000000&&fseek(f,(long)n,SEEK_CUR)==0;}
static I *arr(I n){return calloc((size_t)n,sizeof(I));}
void b3_ast_free(Ast *a){if(a->word)for(I i=0;i<a->t;i++)free(a->word[i]);free(a->word);free(a->source);free(a->spans);free(a->cst);free(a->nodes);free(a->desc);free(a->first);free(a->next);free(a->cf);free(a->cn);memset(a,0,sizeof *a);}
static int topology(I *rows,I n,I width,I parent,I order,I *first,I *next){for(I i=0;i<n;i++)first[i]=next[i]=-1;for(I i=1;i<n;i++){I p=rows[i*width+parent];if(p<0||p>=i)return 0;I *at=&first[p];while(*at>=0&&rows[*at*width+order]<rows[i*width+order])at=&next[*at];if(*at>=0&&rows[*at*width+order]==rows[i*width+order])return 0;next[i]=*at;*at=i;}return rows[parent]==-1;}
int b3_ast_read(const char *source,const char *packet,Ast *a){memset(a,0,sizeof *a);FILE *f=fopen(source,"rb"),*g=NULL;int ok=0;if(!f)return 0;a->source=malloc(1048577);if(!a->source)goto end;size_t len=fread(a->source,1,1048577,f);if(ferror(f)||len>1048576)goto end;a->source[len]=0;g=fopen(packet,"rb");if(!g)goto end;char magic[8];I h[4],np[2];if(!rd(g,magic,1,8)||memcmp(magic,"NCCAST17",8)||!rd(g,h,8,4)||h[0]!=1||h[1]<1||h[1]>NCC_FILE_TOKENS||h[2]<1||h[2]>NCC_FILE_NODES||h[3]!=2*h[2])goto end;a->t=h[1];a->n=h[2];a->m=h[3];a->spans=arr(4*a->t);a->cst=arr(6*a->n);a->nodes=arr(9*a->m);a->desc=arr(4*a->m);a->word=calloc((size_t)a->t,sizeof(char *));if(!a->spans||!a->cst||!a->nodes||!a->desc||!a->word)goto end;if(!rd(g,a->spans,8,4*a->t)||!skip(g,16*a->t)||!rd(g,a->cst,8,6*a->n)||!rd(g,a->nodes,8,9*a->m)||!skip(g,a->m)||!rd(g,np,8,2)||np[0]!=0||np[1]<1||np[1]>a->m||!skip(g,8*a->t+a->m)||!rd(g,a->desc,8,4*a->m)||!skip(g,24*a->m+16)||fgetc(g)!=EOF||ferror(g))goto end;a->na=np[1];
 for(I i=0;i<a->t;i++){I l=a->spans[4*i],r=a->spans[4*i+1];if(l<0||r<=l||(uint64_t)r>len||(i&&l<a->spans[4*(i-1)+1]))goto end;a->word[i]=malloc((size_t)(r-l+1));if(!a->word[i])goto end;memcpy(a->word[i],a->source+l,(size_t)(r-l));a->word[i][r-l]=0;}
 for(I i=0;i<a->n;i++)if(a->cst[6*i+1]<0||a->cst[6*i+2]<a->cst[6*i+1]||a->cst[6*i+2]>a->t)goto end;
 for(I i=0;i<a->na;i++)if(a->desc[4*i]<0||a->desc[4*i]>=a->n)goto end;
 a->first=arr(a->na);a->next=arr(a->na);a->cf=arr(a->n);a->cn=arr(a->n);if(!a->first||!a->next||!a->cf||!a->cn)goto end;ok=topology(a->nodes,a->na,9,4,5,a->first,a->next)&&topology(a->cst,a->n,6,3,4,a->cf,a->cn);
 end:if(g)fclose(g);fclose(f);if(!ok)b3_ast_free(a);return ok;}
