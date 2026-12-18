#ifndef NCC_E17Z_CONSTANTS_H
#define NCC_E17Z_CONSTANTS_H
#include "compiler/frontend/legacy/type_forest/literals.h"
/* rows: declaration, member, values, reference, bits, ignore. */
typedef struct {E2Result storage;E2I *rows;} E17ZEnums;
int e17z_enums(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,const E4Literals*,E17ZEnums*);
int e17z_enums_release(const E2Runtime*,E17ZEnums*);
/* Assertions use the original expression opcode/immediate and declaration type-expression mask. */
typedef struct {E2Result storage;E2I *rows,*values;} E17ZAssertions;
int e17z_assertions(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E2I*,const E2I*,const E2I*,const E2I*,E17ZAssertions*);
int e17z_assertions_release(const E2Runtime*,E17ZAssertions*);
#endif
