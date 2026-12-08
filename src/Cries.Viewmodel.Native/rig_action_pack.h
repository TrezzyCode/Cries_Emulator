#ifndef CRIES_RIG_ACTION_PACK_H
#define CRIES_RIG_ACTION_PACK_H
#include "rig_scene.h"
enum {CV_RIG_IDLE=1,CV_RIG_DRAW=2,CV_RIG_ATTACK=3,CV_RIG_ATTACK2=4,CV_RIG_HEAVY=5,CV_RIG_INSPECT=6};
typedef struct {uint32_t id,duration_ms,loop;CvRigScene scene;} CvRigAction;
typedef struct {uint32_t count;CvRigAction actions[6];} CvRigActionPack;
/* Immutable resource decoder only. No input hook, native action recognition,
   renderer transaction, original-model hiding or game-file mutation. */
int CvRigActionPackDecode(const void*,size_t,CvRigActionPack*);
const CvRigAction *CvRigActionFind(const CvRigActionPack*,uint32_t id);
int CvRigActionSample(const CvRigAction*,uint64_t elapsed_ms,uint32_t *frame,
 uint32_t *visibility,unsigned *finished);
#endif
