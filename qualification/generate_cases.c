#define GENERATE_GPU_CASES
#include "test_effects.c"
int main(void){cases=fopen("gpu_cases.bin","wb");assert(cases);GI hdr[3]={0x52323048,sizeof(Unit),0};assert(fwrite(hdr,sizeof hdr,1,cases)==1);assert(original_fixture_main()==0);effects_main();hdr[2]=num_cases;rewind(cases);assert(fwrite(hdr,sizeof hdr,1,cases)==1);assert(!fclose(cases));printf("GPU fixture records: %d; Unit bytes: %zu\n",num_cases,sizeof(Unit));return 0;}
