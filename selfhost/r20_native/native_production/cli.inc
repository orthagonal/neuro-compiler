/* Normal compiler CLI. Filesystem work is host I/O, not preprocessing. */
static char*prod_dup(const char*s){size_t n=strlen(s)+1;char*p=malloc(n);if(p)memcpy(p,s,n);return p;}
static int prod_absolute(const char*path,char*out,size_t n){
#ifdef _WIN32
 return _fullpath(out,path,n)?0:1;
#else
 if(path[0]=='/')return snprintf(out,n,"%s",path)<0||strlen(path)>=n;
 char cwd[4096];if(!getcwd(cwd,sizeof cwd))return 1;int z=snprintf(out,n,"%s/%s",cwd,path);return z<0||(size_t)z>=n;
#endif
}
static int prod_assets(void){
#ifdef _WIN32
 char exe[32768];DWORD n=GetModuleFileNameA(NULL,exe,(DWORD)sizeof exe);if(!n||n>=sizeof exe)return 1;char*p=strrchr(exe,'\\');if(!p)return 1;*p=0;
 /* Locate the export root from the executable, independent of caller cwd. */
 for(int j=0;j<8;j++){char assets[32768];int z=snprintf(assets,sizeof assets,"%s\\selfhost\\r20_native",exe);if(z>0&&(size_t)z<sizeof assets){char file[32768];z=snprintf(file,sizeof file,"%s\\native_e17d\\assets\\frontend.i64",assets);if(z>0&&(size_t)z<sizeof file&&_access(file,0)==0)return _chdir(assets)!=0;}p=strrchr(exe,'\\');if(!p)break;*p=0;}
 return 1;
#else
 /* The clean export's native build is Windows. For qualification hosts,
  * support running from the asset root or the clean workspace root. */
 FILE*f=fopen("native_e17d/assets/frontend.i64","rb");if(f){fclose(f);return 0;}return chdir("selfhost/r20_native")!=0;
#endif
}
#ifndef _WIN32
#include <sys/stat.h>
extern int lstat(const char *, struct stat *);
#endif
/* Host filesystem catalog only. The device resolves and expands directives.
 * Retain root-relative names so both <b64/foo.h> and relative quoted includes
 * resolve through the existing GPU catalog lookup. Never follow directory links. */
static int prod_add_header(IO*x,const char*root,const char*name){
 size_t n=strlen(name);if(n<3||strcmp(name+n-2,".h"))return 0;
 if(n>=256){fprintf(stderr,"header logical path exceeds 255 bytes: %s\n",name);return 1;}
 if(x->headers>=64){fprintf(stderr,"local header catalog exceeds 64 entries\n");return 1;}
 size_t z=strlen(root)+n+2;char*p=malloc(z),*key=prod_dup(name);if(!p||!key){free(p);free(key);return 1;}
 snprintf(p,z,"%s/%s",root,name);x->header_name[x->headers]=key;x->header_path[x->headers++]=p;return 0;
}
static int prod_header_walk(IO*x,const char*root,const char*rel,unsigned depth){
 char dir[4096],name[256];int z=snprintf(dir,sizeof dir,"%s%s%s",root,*rel?"/":"",rel);if(z<0||(size_t)z>=sizeof dir)return 1;
#ifdef _WIN32
 char pattern[4096];z=snprintf(pattern,sizeof pattern,"%s/*",dir);if(z<0||(size_t)z>=sizeof pattern)return 1;
 WIN32_FIND_DATAA d;HANDLE h=FindFirstFileA(pattern,&d);if(h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND?0:1;int rc=0;
 do{const char*base=d.cFileName;if(base[0]=='.'||(d.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;
 z=snprintf(name,sizeof name,"%s%s%s",rel,*rel?"/":"",base);if(z<0||(size_t)z>=sizeof name){fprintf(stderr,"header catalog path too long: %s\n",base);rc=1;break;}
 if(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(depth>=16){fprintf(stderr,"header catalog depth limit: %s\n",name);rc=1;break;}rc=prod_header_walk(x,root,name,depth+1);}else rc=prod_add_header(x,root,name);
 if(rc)break;}while(FindNextFileA(h,&d));if(!rc&&GetLastError()!=ERROR_NO_MORE_FILES)rc=1;FindClose(h);return rc;
#else
 DIR*d=opendir(dir);if(!d)return 1;struct dirent*e;int rc=0;
 while((e=readdir(d))!=NULL){if(e->d_name[0]=='.')continue;
 z=snprintf(name,sizeof name,"%s%s%s",rel,*rel?"/":"",e->d_name);if(z<0||(size_t)z>=sizeof name){rc=1;break;}
 char path[4096];z=snprintf(path,sizeof path,"%s/%s",root,name);if(z<0||(size_t)z>=sizeof path){rc=1;break;}struct stat st;if(lstat(path,&st)){rc=1;break;}
 if(S_ISLNK(st.st_mode))continue;
 if(S_ISDIR(st.st_mode)){if(depth>=16){rc=1;break;}rc=prod_header_walk(x,root,name,depth+1);}else if(S_ISREG(st.st_mode))rc=prod_add_header(x,root,name);
 if(rc)break;}closedir(d);return rc;
#endif
}
static int prod_headers(IO*x,const char*path){
 char dir[32768];if(strlen(path)>=sizeof dir)return 1;strcpy(dir,path);char*p=strrchr(dir,'/');
#ifdef _WIN32
 char*q=strrchr(dir,'\\');if(q&&(!p||q>p))p=q;
#endif
 if(!p)return 1;if(p==dir){p[1]=0;}else *p=0;
#ifdef _WIN32
 if(strlen(dir)==2&&dir[1]==':'){dir[2]='\\';dir[3]=0;}
#endif
 return prod_header_walk(x,dir,"",0);
}
static void usage(FILE*stream){fputs("Usage: neurocc INPUT.c OUTPUT.obj\n       neurocc -c INPUT.c -o OUTPUT.obj\n       neurocc INPUT.i OUTPUT.o (ELF x86-64)\nGPU preprocessing, automatic allocation sizing, recovered live K5 and integrated optimizer bundle enabled.\nLocal .h files and nested headers are available to the GPU preprocessor. Full system headers are not yet supported.\n",stream);}
static int compile_object(IO*io,int argc,char**argv,int wide,const char*override){
 (void)wide;if(argc!=4||strcmp(argv[0],"-c")||strcmp(argv[2],"-o")){usage(stderr);return 2;}
 const char*ext=strrchr(argv[1],'.'),*dest=strrchr(argv[3],'.');if(!ext||(strcmp(ext,".c")&&strcmp(ext,".i"))||!dest||(strcmp(dest,".obj")&&strcmp(dest,".o"))){usage(stderr);return 2;}
 char input[32768],output[32768];if(prod_absolute(argv[1],input,sizeof input)||prod_absolute(argv[3],output,sizeof output)||!strcmp(input,output)){fprintf(stderr,"invalid input/output paths\n");return 2;}
 io->automatic=io->large=io->cooperative=io->exclusive=io->recover=io->k5win=io->k5live=1;io->raw=!strcmp(ext,".c");int win=!strcmp(dest,".obj"),rc=1;
 if(io->raw&&prod_headers(io,input)){fprintf(stderr,"cannot construct local header catalog\n");goto finish;}
 if(prod_assets()){fprintf(stderr,"cannot locate compiler runtime assets\n");goto finish;}
 if(verify())goto finish;
 rc=open_cuda(io,override,win,1,1,0);if(!rc){char*args[]={input,output,"auto"};rc=compile(io,1,args,1,0,win,1,1,1,NULL,NULL);}
 {int e=close_cuda(io);if(!rc)rc=e;}
finish:for(int j=0;j<io->headers;j++){free((void*)io->header_name[j]);free((void*)io->header_path[j]);}return rc;
}
