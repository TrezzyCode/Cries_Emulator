#ifndef CRIES_VIEWMODEL_RUNTIME_PROFILE_H
#define CRIES_VIEWMODEL_RUNTIME_PROFILE_H
#include "viewmodel.h"
#include <stddef.h>
/* Process-local requested settings only. Never supplies identity, admission or
   CV_REQUIRED_FLAGS. The draw provider must still establish every normal gate.
   No JSON, allocation, timers or disk I/O on a render thread. */
typedef struct {uint32_t abi,reserved;uint64_t revision;CvSettings settings;} CvProfileSnapshot;
CV_API int CvProfileRead(CvProfileSnapshot *output,size_t bytes);
/* Compare-and-publish prevents older control work overwriting a newer update.
   Default revision zero is disabled. A successful update increments revision.
   Invalid/stale input leaves the complete prior snapshot unchanged. */
CV_API int CvProfilePublish(const CvSettings *settings,size_t bytes,uint64_t expected_revision);
#endif
