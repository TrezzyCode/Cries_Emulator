#ifndef CRIES_RIG_PLAYER_H
#define CRIES_RIG_PLAYER_H
#include "rig_action_pack.h"
#include "skinned_composite.h"
/* Owned-context/offscreen component. All parts share one selected clip/frame.
   No host draw classifier, native arm suppression or game action detection. */
typedef struct CvRigPlayer CvRigPlayer;
typedef struct {uint32_t action,frame,visibility;unsigned finished;CvSkinTargetDrawReport render;} CvRigPlaybackReport;
/* Copies and validates the bounded resource, then uploads common meshes once.
   The resource copy belongs to the player; callers cannot mutate live palettes. */
CvRigPlayer *CvRigPlayerCreate(CvSkinResolve,const void*,size_t,unsigned width,unsigned height);
int CvRigPlayerRender(CvRigPlayer*,uint32_t action,uint64_t elapsed_ms,const float projection[16],unsigned scope_flags,CvRigPlaybackReport*);
unsigned CvRigPlayerTexture(CvRigPlayer*);
unsigned CvRigPlayerPartCount(CvRigPlayer*);
unsigned CvRigPlayerActionCount(CvRigPlayer*);
uint32_t CvRigPlayerActionDuration(CvRigPlayer*,uint32_t action);
unsigned CvRigPlayerLastRefusal(CvRigPlayer*);
int CvRigPlayerCompositeChecked(CvRigPlayer*,CvSkinComposite*,unsigned scope_flags,CvSkinCompositeReport*);
int CvRigPlayerComposite(CvRigPlayer*,CvSkinComposite*,unsigned scope_flags);
int CvRigPlayerDestroy(CvRigPlayer*);
#endif

