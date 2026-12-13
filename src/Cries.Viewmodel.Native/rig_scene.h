#ifndef CRIES_RIG_SCENE_H
#define CRIES_RIG_SCENE_H
#include "skinned_preview.h"
#include <stddef.h>
#define CV_RIG_PARTS 8u
#define CV_RIG_FRAMES 600u
#define CV_RIG_BYTES (64u*1024u*1024u)
/* Validated borrowed views into one immutable caller-owned CGS blob. This is
   resource decoding only, never host geometry/action/suppression admission. */
typedef struct {
 const CvSkinVertex *vertices;const uint32_t *indices;const float *palettes;
 uint32_t vertex_count,index_count,bones;float color[3];
} CvRigPart;
typedef struct {
 uint32_t version,count,frames,width,height;float projection[16];
 const uint32_t *visibility;CvRigPart parts[CV_RIG_PARTS];
} CvRigScene;
int CvRigSceneDecode(const void*,size_t,CvRigScene*);
uint32_t CvRigSceneVisibility(const CvRigScene*,uint32_t frame);
const float *CvRigScenePalette(const CvRigScene*,uint32_t part,uint32_t frame);
/* Endpoint-inclusive samples. Clip duration is explicit milliseconds; this
   function has no clock, user input, game-state inference or action detection. */
/* Sub-frame position: the pose to draw is frame + (next-frame)*alpha, so playback is smooth at any display rate. */
int CvRigSceneBlend(uint32_t frames,uint32_t duration_ms,uint64_t elapsed_ms,unsigned loop,uint32_t *frame,uint32_t *next,float *alpha);
int CvRigSceneFrame(uint32_t frames,uint32_t duration_ms,uint64_t elapsed_ms,
 unsigned loop,uint32_t *frame,unsigned *finished);
#endif
