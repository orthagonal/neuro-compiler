#ifndef NCC_E17B_LAYOUT_H
#define NCC_E17B_LAYOUT_H
#include "compiler/middleend/core/runtime.h"
typedef struct {E2Result storage;E2I *fields,*rows,*counts;unsigned *status;} E17BLayout;
/* E37 layout.py LP64 subset. Row order: record candidate, valid, size, align,
 * field valid, offset, size, align, object valid, size, align. Status bit 0
 * means incomplete candidate record. Not complete C17 semantic validity. */
int e17b_layout(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Literals*,const E4Types*,int,E2I,E17BLayout*);
int e17b_layout_release(const E2Runtime*,E17BLayout*);
int e17b_front_layout(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*);
typedef struct {E2Result storage;E2I *rows,*parameter_order,*parameter_ptr;unsigned *status;} E17BSignatures;
/* declaration, definition, valid, static, extern, variadic, parameter,
 * parameter rank, parameter count, definition target. E37 bounded types. */
int e17b_signatures(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,int,E2I,E17BSignatures*);
int e17b_signatures_arrays(const E2Runtime*,const E3StructureInput*,const E3Structure*,const E4Types*,int,E2I,E17BSignatures*,const E2I*);
int e17b_signatures_release(const E2Runtime*,E17BSignatures*);
int e17b_front_semantics(const E2Runtime*,const E17Input*,E17Frontend*,E17BLayout*,E17BSignatures*);
#endif
