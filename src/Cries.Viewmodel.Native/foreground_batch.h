#ifndef CV_FOREGROUND_BATCH_H
#define CV_FOREGROUND_BATCH_H
#include "observer.h"
#ifdef CV_FOREGROUND_POSE_SAMPLES
#include "pose_sample.h"
#define CV_FOREGROUND_RECORD_BYTES 464u
#else
#define CV_FOREGROUND_RECORD_BYTES 192u
#endif
#define CV_FOREGROUND_DRAWS 64u
#define CV_FOREGROUND_BATCHES 256u
enum {CV_FG_KEY_CHANGE=1,CV_FG_NONCANDIDATE=2,CV_FG_CAPACITY=3,CV_FG_ORDER=4};
typedef struct {uint64_t context,group,scene,reset;} CvForegroundKey;
typedef struct {
 uint64_t draw,program_generation,link_generation;
 uint32_t program,role,flags,mode,count,indexed,qualified,reserved;
 unsigned char vertex[32],fragment[32];float candidate_vp[16];uint64_t tick;
#ifdef CV_FOREGROUND_POSE_SAMPLES
 CvPoseSample pose;
#endif
} CvForegroundDraw;
typedef struct {
 CvForegroundKey key;uint64_t started,ended;uint32_t count,reason;
 CvForegroundDraw draws[CV_FOREGROUND_DRAWS];
} CvForegroundBatch;
typedef void (*CvForegroundEmit)(void*,const CvForegroundBatch*);
typedef struct {
 uint64_t request,deadline,last,next_start;uint32_t armed,seeded,blocked,emitted;
 CvForegroundKey seed,blocked_key;CvForegroundBatch batch;
} CvForegroundCollector;
/* Observed qualified CORE-draw subset only. No action labels, complete-frame
   claims, GL calls, permissions, allocations, renderer mutation or draw skips. */
int CvForegroundArm(CvForegroundCollector*,uint64_t request,uint64_t now,uint64_t deadline);
void CvForegroundObserve(CvForegroundCollector*,uint64_t now,const CvExecutableIdentity*,const CvFacts*,
                        unsigned mode,int count,int indexed,int qualified,CvForegroundEmit,void*);
void CvForegroundCancel(CvForegroundCollector*);
#endif
