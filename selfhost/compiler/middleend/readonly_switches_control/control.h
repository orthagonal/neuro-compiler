#ifndef NCC_E17AA_CONTROL_H
#define NCC_E17AA_CONTROL_H
#include "compiler/middleend/constants_integer_fold/constants.h"
/* switch rows: switch,owner,label,case,default,stmt,outer,bits,control_type,
 * ordinal,test_ordinal,count,tests,default_count,default_label,ignore,
 * break_owner,terminal_dep. */
typedef struct {E2Result storage;E2I *rows,*complete;} E17AASwitch;
int e17aa_switch(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E17ZEnums*,const E2I*,const E2I*,const E2I*,E17AASwitch*);
int e17aa_switch_release(const E2Runtime*,E17AASwitch*);
/* readonly input: expression type, member binding, array-valid, element-qualifier,
 * row-pointer slice mask (one lane per node). Layout/array descriptors are
 * projected to these fields by the caller. */
typedef struct {E2Result storage;E2I *rows,*complete;} E17AAReadonly;
int e17aa_readonly(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E2I*,const E2I*,const E2I*,E17AAReadonly*);
int e17aa_readonly_release(const E2Runtime*,E17AAReadonly*);
#endif
