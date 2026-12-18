#ifndef NCC_E17X_DECIMAL_H
#define NCC_E17X_DECIMAL_H
#include "compiler/frontend/legacy/ast_lexer/lexer.h"
typedef struct {E2Result storage;E2I *rows,*count,*complete;} E17XDecimal;
/* table is a device-resident immutable 711 x 8 signed 64-bit tensor.
 * rows = valid,bits,type,double_bits,double_valid; capacity is physical. */
int e17x_decimal(const E2Runtime*,E2I,E2I,E2I,E2I,const E2I*,const E2I*,const E2I*,const unsigned char*,const E2I*,E17XDecimal*);
int e17x_decimal_target(const E2Runtime*,E2I,E2I,E2I,E2I,const E2I*,const E2I*,const E2I*,const unsigned char*,const E2I*,int,E17XDecimal*);
int e17x_decimal_release(const E2Runtime*,E17XDecimal*);
#endif
