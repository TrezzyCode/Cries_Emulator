#ifndef CRIES_SKINNED_COMPOSITE_H
#define CRIES_SKINNED_COMPOSITE_H
#include "skinned_target.h"
/* Owned-scene experiment only. Blends one READY private premultiplied-color
   target into the caller's current viewport, preserving destination alpha,
   depth and stencil. No original model suppression or live admission. */
typedef struct CvSkinComposite CvSkinComposite;
CvSkinComposite *CvSkinCompositeCreate(CvSkinResolve);
typedef struct {int drawn,restored;} CvSkinCompositeReport;
int CvSkinCompositeDrawChecked(CvSkinComposite*,CvSkinTarget*,unsigned flags,CvSkinCompositeReport*);
int CvSkinCompositeDraw(CvSkinComposite*,CvSkinTarget*,unsigned flags);
int CvSkinCompositeDestroy(CvSkinComposite*);
#endif
