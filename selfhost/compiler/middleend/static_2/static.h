#ifndef NCC_E17R_STATIC_H
#define NCC_E17R_STATIC_H
#include "compiler/middleend/layout_signatures/layout.h"
typedef struct {E2Result storage;E2I *rows,*globals,*counts;unsigned char*data;unsigned*status;} StaticDataAnalysis;
int analyze_static_data(const E2Runtime*,const StructureAnalysisInput*,const SyntaxStructure*,const LiteralAnalysis*,const TypeAnalysis*,const RecordLayoutAnalysis*,E2I,StaticDataAnalysis*);
int release_static_data_analysis(const E2Runtime*,StaticDataAnalysis*);
#endif
