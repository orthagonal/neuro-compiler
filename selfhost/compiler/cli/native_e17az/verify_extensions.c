#include <stdio.h>
#include <string.h>
#include "compiler/middleend/native_e17al/sha256.h"
#include "extension_manifest.h"
int main(void){for(size_t i=0;i<sizeof(ext_files)/sizeof(ext_files[0]);i++){char got[65];if(ak_sha256_file(ext_files[i].path,got)||strcmp(got,ext_files[i].sha)){fprintf(stderr,"missing or changed extension asset: %s\n",ext_files[i].path);return 1;}}printf("verified %zu extension assets/n",sizeof(ext_files)/sizeof(ext_files[0]));return 0;}
