#ifndef CRIES_SKINNED_TARGET_H
#define CRIES_SKINNED_TARGET_H
#include "skinned_preview.h"
/* Owned shared-context FIXTURE only; not a production renderer/admission gate.
   A private color/depth FBO avoids writing the caller's depth/color buffers.
   No original-draw suppression, controller or game hook exists. */
typedef struct CvSkinTarget CvSkinTarget;
typedef struct {CvSkinPreview *mesh;const float *palette;uint32_t bones;float color[3];} CvSkinTargetPart;
enum {CV_SKIN_TARGET_NO_CONDITIONAL_RENDER=1u,CV_SKIN_TARGET_NO_UNTRACKED_QUERY=2u,CV_SKIN_TARGET_SCOPE=3u};
CvSkinTarget *CvSkinTargetCreate(CvSkinResolve,unsigned width,unsigned height);
/* flags are assertions by an owned fixture with complete event history, NOT
   something that can be blindly set in a game. Known active queries, transform
   feedback, noncanonical/unsupported raster/clip states still refuse. */
typedef struct {unsigned drawn_parts;int restored,complete;} CvSkinTargetDrawReport;
/* A private target becomes READY only after the complete requested group and
   read-back verification of every changed caller state. Partial private draws
   never grant permission to composite or hide the original. */
int CvSkinTargetRenderChecked(CvSkinTarget*,const CvSkinTargetPart*,unsigned count,const float projection[16],unsigned flags,CvSkinTargetDrawReport*);
int CvSkinTargetRender(CvSkinTarget*,const CvSkinTargetPart*,unsigned count,const float projection[16],unsigned flags);
/* Exposes only a fully drawn private target in the owning current context. */
unsigned CvSkinTargetTexture(CvSkinTarget*);
/* Fixture compositor preflight only; caller scope assertions remain required. */
int CvSkinTargetCanComposite(CvSkinTarget*,unsigned flags);
unsigned CvSkinTargetLastRefusal(CvSkinTarget*);
int CvSkinTargetDestroy(CvSkinTarget*);
#endif
