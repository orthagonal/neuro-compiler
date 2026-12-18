#ifndef NCC_RUNTIME_CODEANALYSIS_SOURCEANNOTATIONS_H
#define NCC_RUNTIME_CODEANALYSIS_SOURCEANNOTATIONS_H

/*
 * The MSVC Code Analysis declaration model is host-tool metadata.  It is
 * intentionally empty in the device-visible catalog: SAL annotations remain
 * available through sal.h, while analyzer-only C++ attributes and helper
 * records must not enter the C17 device grammar.
 */

#endif
