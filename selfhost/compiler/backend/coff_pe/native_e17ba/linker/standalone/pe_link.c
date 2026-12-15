/* Experimental standalone hosted-C17 AMD64 COFF -> PE32+ linker.
 * Host libc is used for file I/O/allocation; no Python or external linker.
 * Trusted ordinary .obj and SysV/COFF ar members; explicit named imports.
 */
#include <stdint.h>
#include <stddef.h>
#ifdef NL_PE_UCRT
#include "pe_ucrt.h"
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
#include <limits.h>
#include "../c17/core.h"
#define PAGE 4096u
#define FILE_ALIGN 512u
#define LIMIT (1u<<28)
#define BASE UINT64_C(0x140000000)
#define MAXOBJ 8192u
#define MAXIMP 1024u
#define MAPCAP (1u<<20)
#define MAXREL (1u<<20)
enum {TEXT,RO,DATA,BSS,XDATA,PDATA,IDATA,RELOC,NGROUP};
static const char *names[]={".text",".rdata",".data",".bss",".xdata",".pdata",".idata",".reloc"};
static const uint32_t flags[]={0x60000020,0x40000040,0xc0000040,0xc0000080,0x40000040,0x40000040,0xc0000040,0x42000040};
static void die(const char *s,const char *d){fputs("neurold-native-pe: ",stderr);fputs(s,stderr);if(d){fputs(": ",stderr);fputs(d,stderr);}fputc(10,stderr);exit(1);}
static void check(int ok,const char *s,const char *d){if(!ok)die(s,d);}
static void *mem(size_t n,size_t w){check(!w||n<=SIZE_MAX/w,"allocation overflow",0);void *p=calloc(n?n:1,w?w:1);check(p!=0,"allocation failed",0);return p;}
static uint64_t rd(const unsigned char *p,size_t n){uint64_t v=0;for(size_t i=0;i<n;i++)v|=(uint64_t)p[i]<<(8*i);return v;}
static void wr(unsigned char *p,uint64_t v,size_t n){for(size_t i=0;i<n;i++)p[i]=(unsigned char)(v>>(8*i));}
static uint64_t align(uint64_t x,uint64_t a){return (x+a-1)&~(a-1);}
static int span(uint64_t a,uint64_t z,uint64_t n){return a<=n&&z<=n-a;}
static int eq(const char *a,const char *b){return !strcmp(a,b);}
static int prefix(const char *a,const char *b){return !strncmp(a,b,strlen(b));}
static char *strncopy(const unsigned char *p,size_t n){char *s=mem(n+1,1);memcpy(s,p,n);return s;}
static const char *longname(const unsigned char *p,size_t n,size_t i){check(i>=4&&i<n&&memchr(p+i,0,n-i)!=0,"COFF string range",0);return (const char*)p+i;}
static const char *shortname(const unsigned char *p){size_t n=0;while(n<8&&p[n])n++;return strncopy(p,n);}
typedef struct Sec {const char *name,*key;uint32_t size,raw,rel,nrel,ch,al,rva;int group,keep,sel,leader;uint32_t parent;size_t node;} Sec;
typedef struct Sym {const char *name;uint32_t val;int sec,storage,aux,valid;size_t owner;} Sym;
typedef struct {const char *path;const unsigned char *p;size_t len,ns,ny;Sec *s;Sym *y;int archive,selected;} Obj;
typedef struct {const char *name;Sym *sym;Sec *comdat;size_t provider;} Global;
typedef struct {const char *dll,*name;int used,bare;size_t group;uint32_t iat,ilt,stub,hint;} Import;
typedef struct {const char *dll;size_t count;uint32_t ilt,iat,name;} Dll;
typedef struct {uint32_t rva,size,raw,rs,index;} Group;
static Obj objs[MAXOBJ];static size_t no;
static Global globals[MAPCAP];
static Import imports[MAXIMP];static size_t ni;static Dll dlls[MAXIMP];static size_t nd;
static Group groups[NGROUP];static unsigned char *image,*mask;static uint32_t *fixups;static size_t nf,nr;
static int aslr;
static uint64_t hash(const char *s){uint64_t h=UINT64_C(14695981039346656037);while(*s){h^=(unsigned char)*s++;h*=UINT64_C(1099511628211);}return h;}
static Global *global(const char *name,int create){size_t a=(size_t)hash(name)&(MAPCAP-1);for(size_t i=0;i<MAPCAP;i++,a=(a+1)&(MAPCAP-1)){Global *g=globals+a;if(!g->name){if(!create)return 0;g->name=name;g->provider=MAXOBJ;return g;}if(eq(g->name,name))return g;}die("symbol table limit",name);return 0;}
static int group(const char *s,uint32_t ch){if(prefix(s,".debug")||eq(s,".llvm_addrsig"))return -1;for(int i=0;i<6;i++)if(eq(names[i],s))return i;if(ch&0x800)return -1;die("unsupported section",s);return -1;}
static void parse(const char *path,const unsigned char *p,size_t n,int ar){
 check(no<MAXOBJ&&n>=20&&rd(p,2)==0x8664&&rd(p+16,2)==0&&rd(p+18,2)==0,"ordinary AMD64 COFF required",path);
 size_t ns=(size_t)rd(p+2,2),sp=(size_t)rd(p+8,4),ny=(size_t)rd(p+12,4);check(ns&&span(20,ns*40,n)&&sp>=20+ns*40&&span(sp,(uint64_t)ny*18+4,n),"COFF header range",path);
 size_t st=sp+ny*18,sl=(size_t)rd(p+st,4);check(sl>=4&&span(st,sl,n),"COFF strings",path);
 Obj *o=objs+no;o->path=path;o->p=p;o->len=n;o->ns=ns;o->ny=ny;o->s=mem(ns+1,sizeof(Sec));o->y=mem(ny,sizeof(Sym));o->archive=ar;o->selected=!ar;
 for(size_t j=1;j<=ns;j++){const unsigned char *q=p+20+(j-1)*40;Sec *s=o->s+j;s->name=shortname(q);if(s->name[0]=='/'){size_t off=0;const char *t=s->name+1;check(*t!=0,"bad long section name",path);while(*t){check(*t>='0'&&*t<='9',"bad long section name",path);off=off*10+(size_t)(*t++-'0');}s->name=longname(p+st,sl,off);}s->size=(uint32_t)rd(q+16,4);s->raw=(uint32_t)rd(q+20,4);s->rel=(uint32_t)rd(q+24,4);s->nrel=(uint32_t)rd(q+32,2);s->ch=(uint32_t)rd(q+36,4);s->keep=1;
  check(!prefix(s->name,".drectve")&&!prefix(s->name,".tls")&&!prefix(s->name,".CRT")&&!prefix(s->name,".gfids")&&!prefix(s->name,".giats")&&!prefix(s->name,".sxdata"),"unsupported COFF metadata",s->name);
  s->group=group(s->name,s->ch);unsigned ac=(s->ch>>20)&15;check(ac<=13&&s->size<LIMIT&&!(s->ch&0x01000000)&&!(s->ch&0x20000000&&s->ch&0x80000000),"section flags/size",path);s->al=ac?1u<<(ac-1):1;
  if(s->group!=BSS)check(span(s->raw,s->size,n)&&(!s->size||s->raw),"section raw range",path);else check(!s->nrel,"BSS relocation",path);
  check(span(s->rel,(uint64_t)s->nrel*10,n)&&(!s->nrel||s->rel),"relocation table range",path);
 }
 for(size_t j=0;j<ny;){const unsigned char *q=p+sp+j*18;Sym *y=o->y+j;size_t a=q[17];check(a<ny-j,"symbol aux range",path);y->name=rd(q,4)?shortname(q):longname(p+st,sl,(size_t)rd(q+4,4));y->val=(uint32_t)rd(q+8,4);unsigned sec=(unsigned)rd(q+12,2);y->sec=sec>=32768?(int)sec-65536:(int)sec;y->storage=q[16];y->aux=(int)a;y->owner=no;y->valid=1;
  check(y->sec<=(int)ns&&y->sec>=-2&&y->storage!=105,"symbol section or weak external unsupported",y->name);if(y->storage==2&&y->sec==0)check(!y->val,"COFF common unsupported",y->name);
  if(y->sec>0){Sec *s=o->s+y->sec;check(y->val<=s->size,"symbol value range",y->name);if(s->ch&0x1000){if(y->storage==3&&a==1&&eq(y->name,s->name)){const unsigned char *aux=q+18;check(!s->sel,"duplicate COMDAT record",s->name);s->sel=aux[14];s->parent=(uint32_t)(rd(aux+12,2)|(rd(aux+16,2)<<16));check(s->sel==1||s->sel==2||s->sel==3||s->sel==5||s->sel==6,"unsupported COMDAT policy",s->name);}else if(s->sel&&s->sel!=5&&!s->leader){check(y->storage==2||y->storage==3,"COMDAT leader class",y->name);s->leader=1;if(y->storage==2)s->key=y->name;}}}
  j+=a+1;
 }
 for(size_t j=1;j<=ns;j++){Sec *s=o->s+j;if(s->ch&0x1000)check(s->sel&&(s->sel==5||s->leader),"missing COMDAT record or leader",s->name);for(size_t k=0;k<s->nrel;k++){const unsigned char *q=p+s->rel+k*10;size_t i=(size_t)rd(q+4,4);check(i<ny&&o->y[i].valid,"relocation symbol index",path);}}
 no++;
}
static void load(const char *path){FILE *f=fopen(path,"rb");check(f!=0,"open",path);check(!fseek(f,0,SEEK_END),"seek",path);long size=ftell(f);check(size>0&&(uint64_t)size<LIMIT&&!fseek(f,0,SEEK_SET),"input size",path);size_t n=(size_t)size;unsigned char *p=mem(n,1);check(fread(p,1,n,f)==n&&!fclose(f),"read",path);
 if(n<8||memcmp(p,"!<arch>\n",8)){parse(path,p,n,0);return;}
 int64_t count=nl_archive(p,n,0,0);check(count>=0,"archive header",path);int64_t *r=mem((size_t)count*3,8);check(nl_archive(p,n,r,(size_t)count*3)==count,"archive decode",path);const unsigned char *lt=0;size_t ltn=0;
 for(int64_t i=0;i<count;i++){const unsigned char *h=p+r[3*i],*b=p+r[3*i+1];size_t z=(size_t)r[3*i+2],hn=16;while(hn&&h[hn-1]==' ')hn--;check(hn&&(!(z&1)||b[z]=='\n'),"archive member metadata",path);if(hn==1&&h[0]=='/')continue;if(hn==2&&h[0]=='/'&&h[1]=='/'){lt=b;ltn=z;continue;}if(hn==7&&!memcmp(h,"/SYM64/",7))continue;const char *label=path;
  if(h[0]=='/'){size_t x=0;for(size_t j=1;j<hn;j++){check(h[j]>='0'&&h[j]<='9',"archive long name",path);x=x*10+(size_t)(h[j]-'0');}check(lt&&x<ltn,"archive long name offset",path);size_t j=x;while(j<ltn&&lt[j]&&lt[j]!='\n')j++;check(j<ltn,"archive long name end",path);label=strncopy(lt+x,j-x);}else{check(h[0]!='#',"BSD archive unsupported",path);label=strncopy(h,hn);}
  check(z>=20&&rd(b,2)==0x8664,"only ordinary COFF archive members; use --import for DLLs",label);parse(label,b,z,1);
 }free(r);
}
static void rebuild(void){/* Explicit rebuild keeps COMDAT winners and demands consistent after each archive activation. */
 memset(globals,0,sizeof(globals));for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;s->keep=1;if(!s->key||s->sel==5)continue;Global *g=global(s->key,1);Sec *a=g->comdat;if(!a){g->comdat=s;continue;}check(a->sel==s->sel&&s->sel!=1,"duplicate/incompatible COMDAT",s->key);check(s->sel!=3||s->size==a->size,"COMDAT SAME_SIZE",s->key);if(s->sel==6&&s->size>a->size){a->keep=0;g->comdat=s;}else s->keep=0;}}
 for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(s->sel!=5)continue;size_t p=s->parent,k=0;while(p&&p<=o->ns&&o->s[p].sel==5&&k++<o->ns)p=o->s[p].parent;check(p&&p<=o->ns&&o->s[p].sel&&o->s[p].sel!=5,"associative COMDAT parent/cycle",s->name);s->keep=o->s[p].keep;}
  for(size_t j=0;j<o->ny;j++){Sym *y=o->y+j;if(!y->valid||y->storage!=2||!y->sec)continue;if(y->sec>0&&(!o->s[y->sec].keep||o->s[y->sec].group<0))continue;check(y->sec!=-2,"debug external symbol",y->name);Global *g=global(y->name,1);check(!g->sym,"duplicate strong symbol",y->name);g->sym=y;}}
 for(size_t i=0;i<no;i++){Obj *o=objs+i;if(o->selected)continue;for(size_t j=0;j<o->ny;j++){Sym *y=o->y+j;if(!y->valid||y->storage!=2||!y->sec)continue;Global *g=global(y->name,1);if(!g->sym&&g->provider==MAXOBJ)g->provider=i;}}
}
static size_t find_import(const char *s){const char *name=prefix(s,"__imp_")?s+6:s;for(size_t i=0;i<ni;i++)if(eq(imports[i].name,name))return i;return ni;}
static void select_all(const char *entry){for(;;){rebuild();size_t best=MAXOBJ;Global *e=global(entry,0);if(e&&!e->sym&&e->provider<MAXOBJ)best=e->provider;
 for(size_t i=0;i<no&&best==MAXOBJ;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns&&best==MAXOBJ;j++){Sec *s=o->s+j;if(!s->keep||s->group<0)continue;for(size_t k=0;k<s->nrel;k++){const unsigned char *q=o->p+s->rel+10*k;if(!rd(q+8,2))continue;Sym *y=o->y+rd(q+4,4);if(y->storage!=2)continue;Global *g=global(y->name,0);if(g&&!g->sym&&g->provider<MAXOBJ){best=g->provider;break;}}}}
 if(best==MAXOBJ)break;objs[best].selected=1;}
 for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(!s->keep||s->group<0)continue;check(s->nrel<=MAXREL-nr,"relocation limit",0);nr+=s->nrel;for(size_t k=0;k<s->nrel;k++){const unsigned char *q=o->p+s->rel+10*k;if(!rd(q+8,2))continue;Sym *y=o->y+rd(q+4,4);if(y->storage!=2)continue;Global *g=global(y->name,0);if(g&&g->sym)continue;size_t a=find_import(y->name);check(a<ni,"unresolved external",y->name);imports[a].used=1;if(!prefix(y->name,"__imp_"))imports[a].bare=1;}}}
}
static uint32_t import_layout(uint32_t base){uint64_t p;for(size_t i=0;i<ni;i++){Import *a=imports+i;if(!a->used)continue;size_t j=0;while(j<nd&&!eq(dlls[j].dll,a->dll))j++;if(j==nd){dlls[nd++].dll=a->dll;}a->group=j;dlls[j].count++;}if(!nd)return 0;p=align(base+20*(nd+1),8);for(size_t j=0;j<nd;j++){dlls[j].ilt=(uint32_t)p;p+=8*(dlls[j].count+1);}for(size_t j=0;j<nd;j++){dlls[j].iat=(uint32_t)p;p+=8*(dlls[j].count+1);}for(size_t j=0;j<nd;j++){Dll *d=dlls+j;size_t k=0;for(size_t i=0;i<ni;i++){Import *a=imports+i;if(!a->used||a->group!=j)continue;a->ilt=d->ilt+8*(uint32_t)k;a->iat=d->iat+8*(uint32_t)k++;p=align(p,2);a->hint=(uint32_t)p;p+=2+strlen(a->name)+1;}d->name=(uint32_t)p;p+=strlen(d->dll)+1;}check(p<LIMIT,"import layout limit",0);return (uint32_t)(p-base);}
static void import_write(void){for(size_t j=0;j<nd;j++){Dll *d=dlls+j;unsigned char *q=image+groups[IDATA].rva+20*j;wr(q,d->ilt,4);wr(q+12,d->name,4);wr(q+16,d->iat,4);strcpy((char*)image+d->name,d->dll);}for(size_t j=0;j<ni;j++){Import *a=imports+j;if(!a->used)continue;wr(image+a->ilt,a->hint,8);wr(image+a->iat,a->hint,8);strcpy((char*)image+a->hint+2,a->name);if(a->bare){unsigned char *p=image+a->stub;p[0]=0xff;p[1]=0x25;wr(p+2,(uint64_t)a->iat-a->stub-6,4);p[6]=p[7]=0x90;}}}
#ifdef NL_PE_NEURAL
#include "pe_placement.h"
#endif
static uint32_t layout(void){uint64_t p=PAGE;uint32_t ix=0;for(int g=0;g<IDATA;g++){uint64_t base=p;
#ifdef NL_PE_NEURAL
 if(g==TEXT&&pe_order){for(size_t i=0;i<pe_count;i++){Sec *s=pe_sections[pe_order[i]];p=align(p,s->al);s->rva=(uint32_t)p;p+=s->size;check(p<LIMIT,"image size",0);}}else
#endif
 for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(!s->keep||s->group!=g||!s->size)continue;p=align(p,s->al);s->rva=(uint32_t)p;p+=s->size;check(p<LIMIT,"image size",0);}}
 if(g==TEXT)for(size_t j=0;j<ni;j++)if(imports[j].used&&imports[j].bare){p=align(p,8);imports[j].stub=(uint32_t)p;p+=8;}
 if(p>base){groups[g].rva=(uint32_t)base;groups[g].size=(uint32_t)(p-base);groups[g].index=++ix;}p=align(p,PAGE);}
 uint32_t z=import_layout((uint32_t)p);if(z){groups[IDATA].rva=(uint32_t)p;groups[IDATA].size=z;groups[IDATA].index=++ix;p=align(p+z,PAGE);}check(p<LIMIT&&groups[TEXT].size,"image size or empty text",0);return (uint32_t)p;}
typedef struct {uint64_t v;int g;} Addr;
static Addr address(Sym *y){if(y->storage==2){Global *g=global(y->name,0);if(g&&g->sym)y=g->sym;else{size_t i=find_import(y->name);check(i<ni&&imports[i].used,"unresolved external",y->name);if(prefix(y->name,"__imp_"))return (Addr){BASE+imports[i].iat,IDATA};return (Addr){BASE+imports[i].stub,TEXT};}}
 if(y->sec==-1)return (Addr){y->val,-1};Obj *o=objs+y->owner;check(y->sec>0&&y->sec<=(int)o->ns,"unresolved local",y->name);Sec *s=o->s+y->sec;check(s->keep&&s->rva&&s->group>=0,"discarded or empty target section",y->name);return (Addr){BASE+s->rva+y->val,s->group};}
static void relocations(void){for(size_t i=0;i<no;i++){Obj *o=objs+i;if(!o->selected)continue;for(size_t j=1;j<=o->ns;j++){Sec *s=o->s+j;if(!s->keep||s->group<0||!s->size)continue;if(s->group!=BSS)memcpy(image+s->rva,o->p+s->raw,s->size);for(size_t k=0;k<s->nrel;k++){const unsigned char *q=o->p+s->rel+10*k;uint32_t off=(uint32_t)rd(q,4),t=(uint32_t)rd(q+8,2);if(!t)continue;check(t<=11,"unsupported AMD64 relocation",o->path);check(s->group!=PDATA||t==3,"unsupported pdata relocation",o->path);size_t w=t==1?8:t==10?2:4;check(span(off,w,s->size)&&s->group!=BSS,"relocation field range",o->path);uint32_t loc=s->rva+off;for(size_t a=0;a<w;a++){check(!mask[loc+a],"overlapping relocation",o->path);mask[loc+a]=1;}Sym *y=o->y+rd(q+4,4);Addr a=address(y);check(a.g!=PDATA,"reference into sorted pdata unsupported",y->name);uint64_t add=rd(image+loc,w),v;
 if(t>=4&&t<=9){check(!aslr||a.g>=0,"rebased PC-relative absolute target",y->name);int64_t ad=add>=0x80000000u?(int64_t)add-INT64_C(0x100000000):(int64_t)add;int64_t x=(int64_t)a.v+ad-(int64_t)(BASE+loc+4+t-4);check(x>=INT32_MIN&&x<=INT32_MAX,"REL32 overflow",y->name);v=(uint64_t)x;}
 else if(t==1){v=a.v+add;if(aslr&&a.g>=0)fixups[nf++]=loc;}
 else if(t==2){check(!aslr||a.g<0,"rebased ADDR32 target",y->name);v=a.v+add;check(v<=UINT32_MAX,"ADDR32 overflow",y->name);}
 else{check(a.g>=0,"section relocation to absolute",y->name);v=t==3?a.v-BASE+add:t==10?groups[a.g].index+add:a.v-BASE-groups[a.g].rva+add;check(v<=(w==2?UINT16_MAX:UINT32_MAX),"section relocation overflow",y->name);}wr(image+loc,v,w);}}}}
static int cmpu32(const void *a,const void *b){uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;return x<y?-1:x>y;}
static int cmp_pdata(const void *a,const void *b){uint64_t x=rd(a,4),y=rd(b,4);return x<y?-1:x>y;}
static unsigned char *base_relocs(uint32_t *size){unsigned char *b=mem(nf*12+12,1);size_t p=0;qsort(fixups,nf,4,cmpu32);if(!nf){wr(b,groups[TEXT].rva,4);wr(b+4,12,4);*size=12;return b;}for(size_t i=0;i<nf;){size_t j=i+1;uint32_t page=fixups[i]&~(PAGE-1);while(j<nf&&(fixups[j]&~(PAGE-1))==page)j++;size_t cnt=j-i,sz=8+2*(cnt+(cnt&1));wr(b+p,page,4);wr(b+p+4,sz,4);for(size_t k=i;k<j;k++)wr(b+p+8+2*(k-i),0xa000|(fixups[k]&4095),2);p+=sz;i=j;}*size=(uint32_t)p;return b;}
static void emit(const char *out,const char *entry){select_all(entry);
#ifdef NL_PE_NEURAL
 if(pe_weights_path)pe_plan();
#endif
 uint32_t end=layout();image=mem(end,1);mask=mem(end,1);fixups=mem(nr,4);relocations();import_write();Global *e=global(entry,0);check(e&&e->sym,"missing entry",entry);Addr ent=address(e->sym);check(ent.g==TEXT&&e->sym->sec>0&&e->sym->val<objs[e->sym->owner].s[e->sym->sec].size,"entry is not text",entry);
 if(groups[PDATA].size){Group *p=groups+PDATA,*t=groups+TEXT,*x=groups+XDATA;check(p->size%12==0&&x->size,"unwind table layout",0);qsort(image+p->rva,p->size/12,12,cmp_pdata);uint64_t prev=0;for(uint32_t i=0;i<p->size;i+=12){unsigned char *r=image+p->rva+i;uint64_t a=rd(r,4),b=rd(r+4,4),c=rd(r+8,4);check(a>=t->rva&&b>a&&b<=t->rva+t->size&&a>=prev&&c>=x->rva&&c<x->rva+x->size,"invalid unwind record",0);prev=b;}}
 unsigned char *rel=0;uint32_t rsz=0;if(aslr){rel=base_relocs(&rsz);groups[RELOC].rva=end;groups[RELOC].size=rsz;end=(uint32_t)align((uint64_t)end+rsz,PAGE);check(end<LIMIT,"reloc image limit",0);}uint32_t count=0;for(int g=0;g<NGROUP;g++)if(groups[g].size)count++;
 uint32_t hs=(uint32_t)align(0x80+24+240+40*count,FILE_ALIGN),raw=hs,init=0;for(int g=0;g<NGROUP;g++){Group *r=groups+g;if(!r->size||g==BSS)continue;r->raw=raw;r->rs=(uint32_t)align(r->size,FILE_ALIGN);raw+=r->rs;if(g!=TEXT)init+=r->rs;}unsigned char *file=mem(raw,1);file[0]='M';file[1]='Z';wr(file+0x3c,0x80,4);memcpy(file+0x80,"PE\0\0",4);unsigned char *coff=file+0x84;wr(coff,0x8664,2);wr(coff+2,count,2);wr(coff+16,240,2);wr(coff+18,aslr?0x22:0x23,2);unsigned char *op=coff+20;wr(op,0x20b,2);wr(op+4,groups[TEXT].rs,4);wr(op+8,init,4);wr(op+12,align(groups[BSS].size,FILE_ALIGN),4);wr(op+16,ent.v-BASE,4);wr(op+20,groups[TEXT].rva,4);wr(op+24,BASE,8);wr(op+32,PAGE,4);wr(op+36,FILE_ALIGN,4);wr(op+40,6,2);wr(op+48,6,2);wr(op+56,end,4);wr(op+60,hs,4);wr(op+68,3,2);wr(op+70,aslr?0x160:0x100,2);wr(op+72,1<<20,8);wr(op+80,PAGE,8);wr(op+88,1<<20,8);wr(op+96,PAGE,8);wr(op+108,16,4);
 if(nd){wr(op+120,groups[IDATA].rva,4);wr(op+124,20*(nd+1),4);wr(op+208,dlls[0].iat,4);wr(op+212,dlls[nd-1].iat+8*(dlls[nd-1].count+1)-dlls[0].iat,4);}if(groups[PDATA].size){wr(op+136,groups[PDATA].rva,4);wr(op+140,groups[PDATA].size,4);}if(aslr){wr(op+152,groups[RELOC].rva,4);wr(op+156,rsz,4);}
 unsigned char *sh=op+240;for(int g=0;g<NGROUP;g++){Group *r=groups+g;if(!r->size)continue;memcpy(sh,names[g],strlen(names[g]));wr(sh+8,r->size,4);wr(sh+12,r->rva,4);wr(sh+16,r->rs,4);wr(sh+20,r->raw,4);wr(sh+36,flags[g],4);sh+=40;if(g!=BSS)memcpy(file+r->raw,g==RELOC?rel:image+r->rva,r->size);}
 FILE *f=fopen(out,"wb");check(f!=0,"output open",out);check(fwrite(file,1,raw,f)==raw&&!fclose(f),"output write",out);fputs("PE image emitted\n",stderr);
}
static void add_import(const char *s){const char *c=strchr(s,':');check(c&&c>s&&c[1]&&ni<MAXIMP,"expected dll:function",s);for(size_t j=0;j<ni;j++)check(!eq(imports[j].name,c+1),"ambiguous explicit import",c+1);imports[ni].dll=strncopy((const unsigned char*)s,(size_t)(c-s));imports[ni++].name=strncopy((const unsigned char*)c+1,strlen(c+1));}
static void import_catalog(const char *path){FILE *f=fopen(path,"rb");check(f!=0,"open import catalog",path);char b[1024];size_t n=0;unsigned char c;while(fread(&c,1,1,f)==1){if(c=='\r')continue;if(c=='\n'){if(n){b[n]=0;add_import(b);n=0;}}else{check(c>=32&&c<127&&n<sizeof(b)-1,"invalid import catalog line",path);b[n++]=(char)c;}}if(n){b[n]=0;add_import(b);}check(!fclose(f),"close import catalog",path);}
int main(int argc,char **argv){const char *out=0,*entry="mainCRTStartup";for(int i=1;i<argc;i++){const char *a=argv[i];if(eq(a,"--aslr"))aslr=1;
#ifdef NL_PE_NEURAL
 else if(eq(a,"--neural-weights")){check(++i<argc,"missing weights path",0);pe_weights_path=argv[i];}
 else if(eq(a,"--neural-candidates")){check(++i<argc,"missing candidate count",0);const char *p=argv[i];size_t v=0;while(*p>='0'&&*p<='9'&&v<=64)v=v*10+(size_t)(*p++-'0');check(!*p&&v&&v<=64,"candidate count must be 1..64",argv[i]);pe_candidates=v;}
#endif
 else if(eq(a,"-o")||eq(a,"-e")||eq(a,"--import")||eq(a,"--import-catalog")){check(++i<argc,"missing option argument",a);if(eq(a,"-o"))out=argv[i];else if(eq(a,"-e"))entry=argv[i];else if(eq(a,"--import-catalog"))import_catalog(argv[i]);else add_import(argv[i]);}else{check(a[0]!='-',"unknown option",a);load(a);}}check(out&&no,"usage: neurold-native-pe -o file.exe [-e entry] [--aslr] [--import dll:function] [--import-catalog file] objects/archives...",0);emit(out,entry);return 0;}
