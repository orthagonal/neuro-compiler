#ifndef E4_LITERALS_H
#define E4_LITERALS_H
#include "types.h"
#include "legacy/e17_history/native_e3/lexer.h"
typedef struct {E2Result storage;E2I *literal,*array,*element;} E4Literals;
int e4_literals(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E3Lex*,E2I,const unsigned char*,E4Literals*);
int e4_literals_target(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E3Lex*,E2I,const unsigned char*,int,E4Literals*);
int e4_literals_release(const E2Runtime*,E4Literals*);
#endif
