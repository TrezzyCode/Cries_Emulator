#ifndef CRIES_TRAINING_SESSION_H
#define CRIES_TRAINING_SESSION_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "viewmodel.h"
#include "training_policy.h"
/* Pagefile-backed control/status, separate cache lines and single writers.
   A user-confirmed bounded training lease is NOT automatic game-mode detection. */
typedef struct {
 uint32_t magic,schema,owner_pid;float offset_z;uint64_t deadline;
 volatile LONG control_sequence;uint32_t control_flags;uint64_t lease,revision;
 struct {uint32_t enabled;float offset_x,offset_y,target_vertical_degrees;} settings;
 unsigned char padding[64];
 volatile LONG status_sequence;uint32_t native_pid;uint64_t heartbeat;uint32_t native_flags,reason;
 uint64_t applied,restored,refused,requested_revision,applied_revision,qualified_revision,source_matches,coverage;
 unsigned char diagnostic[32],tail[8];
} CvTrainingChannel;
enum {CV_TRAINING_ARMED=1,CV_TRAINING_STOP=2,CV_TRAINING_HOST=1,CV_TRAINING_HEALTHY=2,CV_TRAINING_LEASE=4,CV_TRAINING_FAULT=8,CV_TRAINING_WRITE_FAULT=16};
/* Startup only: opens a nonce-named mapping, pins live controller image and
   original player/renderer identity. Failure grants no role/mode permission. */
void CvTrainingInitialize(void);
int CvTrainingRefresh(void);
uint64_t CvTrainingRevision(void);
void CvTrainingPublish(int healthy,int faulted,uint32_t reason,uint64_t applied,uint64_t restored,uint64_t refused,uint64_t source_matches,uint64_t coverage,int qualified,int changed);
void CvTrainingNote(const char *name);
void CvTrainingCacheHits(uint64_t hits,uint32_t prefix_failure);
/* Optional, bounded extra mapping: controller drains records; no native file IO.
   Records classify draws/phase ends and preserve actual animation camera data. */
void CvTrainingRecord(unsigned kind,unsigned program,uint64_t context,unsigned reason,const CvFacts *facts,const CvTrainingCameraMetrics *metrics,unsigned applied,unsigned restored,unsigned apply_reason);
void CvTrainingDetails(uint64_t sources,uint64_t packets,uint64_t rejected,uint64_t calibrations,uint64_t refused,uint64_t stage,uint64_t scenes,uint64_t candidate_flags);
#endif
