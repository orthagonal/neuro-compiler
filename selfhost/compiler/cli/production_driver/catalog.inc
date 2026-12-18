static int catalog(IO*x,const unsigned char*src,size_t n,int win,E17BIPreprocess*out){
 enum{MAX=1048576,NAME=256};E2I files=1+x->headers,len[65]={0};unsigned char names[65*NAME]={0};void*data[65]={0};size_t stride=n,total=n;int rc=1;unsigned char*raw=NULL;
 if(!n||n>MAX)return 1;data[0]=(void*)src;len[0]=(E2I)n;
 for(int j=0;j<x->headers;j++){const char*name=x->header_name[j];size_t z=strlen(name),sz=0;if(!z||z>=NAME)goto done;for(int k=0;k<j;k++)if(!strcmp(name,x->header_name[k]))goto done;memcpy(names+(j+1)*NAME,name,z);data[j+1]=readfile(x->header_path[j],MAX,&sz);if(!data[j+1])goto done;len[j+1]=(E2I)sz;if(sz>stride)stride=sz;if(total>MAX-sz)goto done;total+=sz;}
 /* Allow repeated includes within a bounded flat workspace. Expansion is
  * device-side and fails closed if this conservative bound is exhausted. */
 /* Reserve macro expansion bytes in PP_BYTES (currently 1 MiB). */
 E2I flat=(E2I)total*4+4096;if(flat<2048)flat=2048;if(flat>MAX-65536)flat=MAX-65536;
 raw=calloc((size_t)files,stride);if(!raw)goto done;for(E2I j=0;j<files;j++)memcpy(raw+(size_t)j*stride,data[j],(size_t)len[j]);
 void*d=upload(x,raw,(size_t)files*stride),*l=upload(x,len,(size_t)files*sizeof(E2I)),*nm=upload(x,names,(size_t)files*NAME);if(d&&l&&nm)rc=e17bk_preprocess(x->rt,d,l,nm,files,(E2I)stride,flat,x->source_cap?x->source_cap:512,win,out);
 done:for(int j=1;j<files;j++)free(data[j]);free(raw);return rc;}
