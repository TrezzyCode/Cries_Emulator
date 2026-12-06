#ifndef CRIES_HOST_BOOTSTRAP_H
#define CRIES_HOST_BOOTSTRAP_H
#include "import_binder.h"
typedef struct {
 uint32_t abi,stage,error,bound,patches,conflicts;
 uint32_t gl_before,gl_after_renderer,renderer_preexisting;
 uint32_t read_only,fov_applied;
 CvProducerReport producer;
} CvHostReport;
CV_API int CvHostBindPinned(HMODULE target,const unsigned char renderer_hash[32],const unsigned char host_hash[32]);
CV_API int CvHostUnbindPinned(void);
CV_API int CvHostImportsReportGet(CvImportReport *output,size_t bytes);
CV_API int CvHostFilesMatch(const unsigned char expected_player_sha256[32]);
CV_API int CvHostStart(const unsigned char expected_player_sha256[32]);
CV_API int CvHostReportGet(CvHostReport *output,size_t bytes);
#endif
