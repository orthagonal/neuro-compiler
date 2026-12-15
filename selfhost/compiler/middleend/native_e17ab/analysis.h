#ifndef NCC_E17AB_ANALYSIS_H
#define NCC_E17AB_ANALYSIS_H
#include "compiler/middleend/native_e17w/fp.h"
#include "compiler/middleend/native_e17x/decimal.h"
#include "compiler/middleend/native_e17y/strings.h"
#include "compiler/middleend/native_e17z/constants.h"
#include "compiler/middleend/native_e17t/array.h"
#include "compiler/middleend/native_e17e/memory.h"
/* New expressions use native FP, enum, string and decimal tables. Extra rows:
 * direct-call, function-designator, builtin-inf, unevaluated. */
typedef struct {E2Result storage;E2I *info,*rows,*member,*extra,*complete;} E17ABExpressions;
typedef struct {E17WFP fp;E17BLayout layout;E17BSignatures sig;E17TArrays arrays;E17EMembers members;E17XDecimal floats;E17YStrings strings;E17ZEnums enums;E2Result designators;E2I*designator;E17ABExpressions expr;int completed;} E17ABAnalysis;
int e17ab_analyze(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,E2I,const E2I*,const unsigned char*,const E2I*,E17ABAnalysis*);
int e17ab_release(const E2Runtime*,E17ABAnalysis*);
#endif
