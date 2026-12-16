#!/usr/bin/env python3
"""Enable the integrated, optimized native CLI in the clean workspace."""
from pathlib import Path
import argparse
import os
import sys

MARK = '/* NCC_PRODUCTION_CLI_DEFAULTS_V1 */'

def replace_once(s, old, new):
    if s.count(old) != 1:
        raise RuntimeError('Unrecognized CLI source; no files changed: ' + old[:100])
    return s.replace(old, new, 1)

def patch(s):
    if MARK in s:
        return s
    s = replace_once(s, '#include <time.h>', '#include <time.h>\n#ifdef _WIN32\n#define WIN32_LEAN_AND_MEAN\n#include <windows.h>\n#include <direct.h>\n#include <io.h>\n#endif')
    start = s.index('static void usage(FILE *stream){')
    end = s.index('\nstatic int compile_object(', start)
    s = s[:start] + r'''static void usage(FILE *stream){
 fputs("Usage: neurocc INPUT.c|INPUT.i OUTPUT.obj\n"
       "       neurocc [--wide] -c INPUT.c|INPUT.i -o OUTPUT.obj [FUNCTIONS]\n"
       "Windows x64; integrated GPU compiler and recovered neural optimizers always enabled.\n"
       "Simple profile: one function, raw C up to 512 bytes, 128-token parser window.\n"
       "Use a new output filename; use --wide for larger preprocessed input.\n"
       "Run neurocc --verify from the native asset directory to check assets.\n",stream);
}
''' + s[end:]
    s = replace_once(s, ' io->cooperative=1;\n io->exclusive=1;\n if(wide){', ''' io->exclusive=1;
 /* Use the qualified small integrated profile; the wide profile uses the
  * cooperative frontend. These are allocation bounds, not CPU parsing. */
 io->large=1;
 io->parser_window=128;
 io->token_cap=256;
 io->cst_cap=512;
 io->cfg_cap=32;
 if(wide){
  io->cooperative=1;''')
    s = replace_once(s, ' char *args[]={argv[1],argv[3],count};\n if(verify())return 1;', r''' char *args[]={argv[1],argv[3],count};
#ifdef _WIN32
 /* Resolve caller-relative filenames before moving to the asset directory.
  * The clean workspace builds build/neurocc.exe next to selfhost/. */
 char input[32768],output[32768],exe[32768],assets[32768];
 if(!_fullpath(input,argv[1],sizeof input)||!_fullpath(output,argv[3],sizeof output)){
  fprintf(stderr,"cannot resolve input or output path\n");return 2;
 }
 args[0]=input;args[1]=output;
 if(_access("assets/transformation_banks/blocks_emit_masks/assets/frontend.i64",0)!=0){
  DWORD n=GetModuleFileNameA(NULL,exe,(DWORD)sizeof exe);
  if(!n||n>=sizeof exe){fprintf(stderr,"cannot resolve compiler executable path\n");return 2;}
  char *slash=strrchr(exe,'\\');if(!slash){fprintf(stderr,"cannot locate compiler directory\n");return 2;}
  *slash=0;
  int len=snprintf(assets,sizeof assets,"%s\\..\\selfhost",exe);
  if(len<0||(size_t)len>=sizeof assets||_chdir(assets)){
   fprintf(stderr,"cannot locate compiler assets beside build directory\n");return 2;
  }
 }
#endif
 if(verify())return 1;''')
    s = replace_once(s, 'int main(int argc,char**argv){IO io={0};const char*override=NULL;int j=1,rc=1;', '''''' + MARK + '''
int main(int argc,char**argv){IO io={0};const char*override=NULL;int j=1,rc=1;
 io.recover=io.k5win=io.k5live=1;''')
    s = replace_once(s, ' if(!strcmp(argv[1],"-c"))return compile_object', ''' if(argc==3&&argv[1][0]!='-'&&argv[2][0]!='-'){
  char *args[]={"-c",argv[1],"-o",argv[2]};
  return compile_object(&io,4,args,0);
 }
 if(!strcmp(argv[1],"-c"))return compile_object''')
    s = replace_once(s, 'int integrated=!strncmp(argv[j],"--compile-integrated-",21);int win=', 'int win=')
    s = replace_once(s, 'sched=integrated||strstr(argv[j],"-r11")!=NULL,defuse=integrated||strstr(argv[j],"-defuse")!=NULL,apply=integrated||strstr(argv[j],"-apply")!=NULL,packed=integrated||strstr(argv[j],"-packed")!=NULL;', 'sched=1,defuse=1,apply=1,packed=1;')
    return s

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path.cwd())
    args=ap.parse_args(); p=args.root/'selfhost/compiler/cli/gate_backend_plan_trace/preview.c'
    try:
        old=p.read_text(encoding='utf-8'); new=patch(old)
        if old==new:
            print('Production CLI defaults already installed.');return 0
        tmp=p.with_suffix('.cli-tmp');tmp.write_text(new,encoding='utf-8');os.replace(tmp,p)
        print('Production CLI defaults installed. All compile entry points now enable recovered optimizers. Rebuild with build.ps1.')
        return 0
    except (OSError,ValueError,RuntimeError) as e:
        print(e,file=sys.stderr);return 1
if __name__=='__main__':sys.exit(main())
