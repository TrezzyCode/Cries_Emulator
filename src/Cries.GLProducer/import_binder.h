#ifndef CRIES_GL_IMPORT_BINDER_H
#define CRIES_GL_IMPORT_BINDER_H
#include "producer.h"
typedef struct {uint32_t abi,bound,patches,conflicts,fixture_only;} CvImportReport;
/* Owned-QA target only: current main executable named producer-probe.exe,
   exact on-disk SHA256 supplied by test runner, before any recorded GL call.
   This build deliberately REFUSES HD-Player/HD-Opengl-Native binding. */
CV_API int CvImportsBindOwned(HMODULE target,const unsigned char sha256[32]);
CV_API int CvImportsUnbindOwned(void);
CV_API int CvImportsReportGet(CvImportReport *output,size_t bytes);
#endif
