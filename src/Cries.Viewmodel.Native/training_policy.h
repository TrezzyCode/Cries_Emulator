#ifndef CRIES_TRAINING_POLICY_H
#define CRIES_TRAINING_POLICY_H
#include "observer.h"
/* Reviewed source annotation plus contemporaneous camera/prefix predicate.
   Does not inspect a game process or infer gameplay/menu/ADS from a file. The
   controller's bounded MANUAL training assertion and actual producer ownership
   are separate requirements, certified by the host adapter before application. */
CV_API int CvTrainingCameraCandidate(const CvFacts *facts,const CvExecutableIdentity *executable);
typedef CvCameraRelation CvTrainingCameraMetrics;
/* Same predicate, with read-only failure/metric diagnostics. Zero qualifies;
   1 identity,2 prefix/state,3 source,4 scene,5 candidate,6 center,7 focal,8 basis. */
CV_API unsigned CvTrainingCameraReason(const CvFacts *facts,const CvExecutableIdentity *executable,CvTrainingCameraMetrics *metrics);
CV_API unsigned CvTrainingCatalog(CvObservedCatalog *out,size_t capacity);
/* Explicit reviewed local variants only. No role from telemetry. Both observer
   annotation and camera policy are changed as one producer-gated transaction. */
CV_API int CvTrainingReplaceVariants(CvObserver *observer,const CvObservedCatalog *entries,size_t count);
#endif
