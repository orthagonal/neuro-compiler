#ifndef NCC_E17R_STATIC_H
#define NCC_E17R_STATIC_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *rows,*globals,*counts;unsigned char*data;unsigned*status;} E17RStatic;
int e17r_static(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E4Types*,const E17BLayout*,E2I,E17RStatic*);
int e17r_static_release(const E2Runtime*,E17RStatic*);
#endif
