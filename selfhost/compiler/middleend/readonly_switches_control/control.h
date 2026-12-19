#ifndef NCC_E17AA_CONTROL_H
#define NCC_E17AA_CONTROL_H
#include "compiler/middleend/constants_integer_fold/constants.h"
/* switch rows: switch,owner,label,case,default,stmt,outer,bits,control_type,
 * ordinal,test_ordinal,count,tests,default_count,default_label,ignore,
 * break_owner,terminal_dep. */
typedef struct {E2Result storage;E2I *rows,*complete;} SwitchAnalysis;
int analyze_switches(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const EnumAnalysis*,const E2I*,const E2I*,const E2I*,SwitchAnalysis*);
int release_switch_analysis(const E2Runtime*,SwitchAnalysis*);
/* readonly input: expression type, member binding, array-valid, element-qualifier,
 * row-pointer slice mask (one lane per node). Layout/array descriptors are
 * projected to these fields by the caller. */
typedef struct {E2Result storage;E2I *rows,*complete;} ReadonlyAnalysis;
int analyze_readonly_objects(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const E2I*,const E2I*,const E2I*,ReadonlyAnalysis*);
int e17aa_readonly_release(const E2Runtime*,ReadonlyAnalysis*);
#endif
