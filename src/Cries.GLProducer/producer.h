#ifndef CRIES_GL_PRODUCER_H
#define CRIES_GL_PRODUCER_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "observer.h"

typedef struct {
 uint32_t abi,recording,read_only,coverage_incomplete,history_lost;
 uint64_t calls,draw_calls,swap_calls,created_contexts,recognized_matrix_draws;
 uint64_t context_mismatches,overlapping_calls,pointer_conflicts,unwrapped_symbols;
 uint64_t write_plans; /* Default zero; optional gated join counts actual plans. */
} CvProducerReport;

/* Explicitly initialized OUTSIDE DllMain. No hook installation or injection.
   Ordinary catalog entries have transform_accepted forcibly cleared. A separate
   test-only build can admit only its baked owned executable and frozen synthetic
   source policy; that path is not a game policy or a deployment artifact.
   Caller must keep this DLL loaded while any resolved wrapper can be invoked. */
CV_API int CvProducerStart(const CvObservedCatalog *diagnostic_catalog,size_t count);
/* Resolver seam: pass the exact original pointer returned to the caller.
   Known functions get typed forwarders. Uncovered names return unchanged and
   mark coverage incomplete. A second different pointer is never substituted. */
CV_API FARPROC CvProducerResolve(const char *name,FARPROC original);
CV_API void CvProducerStop(void);
CV_API int CvProducerReportGet(CvProducerReport *report,size_t bytes);
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
#include "submitted_record.h"
/* Optional diagnostic resolver-seam build only, not a runtime control channel.
   Read must execute on the actual owning GL thread. Coverage loss refuses the
   whole result; these calls never enable input, a transform or an animation. */
CV_API int CvProducerSubmittedBegin(uint64_t duration_ms);
CV_API void CvProducerSubmittedEnd(void);
CV_API int CvProducerSubmittedRead(CvSubmittedSnapshot *out,size_t bytes);
/* Explicit diagnostic FIFO. Begin/Drain/Report/Cancel can run outside the GL
   thread under the producer gate. Only core draw wrappers produce records.
   No file writes or disk/IPC wait occurs on the renderer thread. */
CV_API int CvProducerSubmittedRecordBegin(uint64_t request,uint64_t duration_ms);
CV_API int CvProducerSubmittedRecordReport(uint64_t request,CvSubmittedRecordReport *out,size_t bytes);
CV_API unsigned CvProducerSubmittedRecordDrain(uint64_t request,CvSubmittedRecord *out,size_t bytes);
CV_API void CvProducerSubmittedRecordCancel(uint64_t request);
#endif
typedef struct {uint32_t kind;char name[96];uint64_t requests;} CvResolvedSymbol;
CV_API unsigned CvProducerSymbolCount(void);
CV_API unsigned CvProducerSymbolOverflow(void);
CV_API int CvProducerSymbolGet(unsigned index,CvResolvedSymbol *output,size_t bytes);
CV_API uint64_t CvProducerSymbolCalls(unsigned index);
typedef struct {
 uint32_t captured,history_lost_before,first_thread,second_thread;
 uint64_t first_context,second_context,first_group,second_group;
 char first_function[48],second_function[48];
} CvProducerOverlap;
CV_API int CvProducerOverlapGet(CvProducerOverlap *output,size_t bytes);
/* Pair counters, separate from overlapping_calls (incoming call count).
   policy_enabled=1 for context-local observation, 2 for experimental serial
   submission. Both are read-only diagnostic builds; neither grants FOV facts. */
typedef struct {
 uint32_t abi,policy_enabled;
 uint64_t independent_pairs,conflicting_pairs,unknown_pairs,capacity_failures;
} CvProducerConcurrency;
CV_API int CvProducerConcurrencyGet(CvProducerConcurrency *output,size_t bytes);
CV_API int CvProducerConflictGet(CvProducerOverlap *output,size_t bytes);
/* Separate experimental coordination diagnostics; intentionally not an
   eligibility or performance flag. Callable while a native dispatch blocks. */
typedef struct {uint32_t abi,enabled,waiters,reserved;uint64_t contended,recursive;} CvProducerSubmission;
CV_API int CvProducerSubmissionGet(CvProducerSubmission *output,size_t bytes);
#ifdef CV_HOST_RESET_DIAGNOSTIC
/* Explicit build-only getter, raw packet/cache counts; no application flags. */
CV_API int CvProducerResetReportGet(void *output,size_t bytes);
#endif
#ifdef CV_HOST_VIEWMODEL_APPLICATION
CV_API int CvProducerApplicationReportGet(void *output,size_t bytes);
#endif
#endif
