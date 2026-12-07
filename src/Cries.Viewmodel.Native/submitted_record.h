#ifndef CRIES_SUBMITTED_RECORD_H
#define CRIES_SUBMITTED_RECORD_H
#include "submitted_transform.h"
#include <stddef.h>
#define CV_SUBMITTED_QUEUE 512u
#define CV_SUBMITTED_TOTAL 16384u
#define CV_SUBMITTED_DRAIN 64u
enum {CV_SUBMITTED_OFF=0,CV_SUBMITTED_ACTIVE=1,CV_SUBMITTED_EXPIRED=2,
 CV_SUBMITTED_CAPACITY=3,CV_SUBMITTED_CANCELLED=4,CV_SUBMITTED_LOST=5,CV_SUBMITTED_STOPPED=6};
typedef struct {
 uint64_t request,ordinal,draw,tick;
 uint32_t thread,role,mode,count,indexed,reserved;
 unsigned char vertex[32],fragment[32];
 CvSubmittedSnapshot snapshot;
} CvSubmittedRecord;
typedef struct {
 uint32_t abi,status,owner,queued;
 uint64_t request,started,deadline,last_tick,observed,recorded,drained,missing,ignored,dropped;
} CvSubmittedRecordReport;
typedef struct {
 CvSubmittedRecordReport report;
 uint64_t last_request,last_draw;
 uint32_t head;
 CvSubmittedRecord records[CV_SUBMITTED_QUEUE];
} CvSubmittedRecorder;
/* Caller serializes all calls; the record core performs no OS/GL/heap/file or
   IPC operations. Only the optional owning draw-thread seam feeds snapshots.
   A queue-full or total-budget stop is explicit, never a fabricated full run. */
int CvSubmittedRecordArm(CvSubmittedRecorder*,uint32_t owner,uint64_t request,uint64_t now,uint64_t deadline);
void CvSubmittedRecordPoll(CvSubmittedRecorder*,uint64_t now,int coverage_ok);
void CvSubmittedRecordObserve(CvSubmittedRecorder*,uint64_t now,uint64_t draw,uint32_t thread,
 uint32_t role,uint32_t mode,int count,int indexed,const unsigned char vertex[32],
 const unsigned char fragment[32],const CvSubmittedSnapshot*);
void CvSubmittedRecordCancel(CvSubmittedRecorder*);
void CvSubmittedRecordStop(CvSubmittedRecorder*);
unsigned CvSubmittedRecordDrain(CvSubmittedRecorder*,uint32_t owner,uint64_t request,CvSubmittedRecord*,unsigned capacity);
#endif
