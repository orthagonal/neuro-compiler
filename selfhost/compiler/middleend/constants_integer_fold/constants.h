#ifndef NCC_E17Z_CONSTANTS_H
#define NCC_E17Z_CONSTANTS_H
#include "compiler/frontend/legacy/type_forest/literals.h"
/* rows: declaration, member, values, reference, bits, ignore. */
typedef struct {E2Result storage;E2I *rows;} EnumAnalysis;
int analyze_enums(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const TypeAnalysis*,const LiteralAnalysis*,EnumAnalysis*);
int release_enum_analysis(const E2Runtime*,EnumAnalysis*);
/* Assertions use the original expression opcode/immediate and declaration type-expression mask. */
typedef struct {E2Result storage;E2I *rows,*values;} StaticAssertionAnalysis;
int analyze_static_assertions(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const E2I*,const E2I*,const E2I*,const E2I*,StaticAssertionAnalysis*);
int e17z_assertions_release(const E2Runtime*,StaticAssertionAnalysis*);
#endif
