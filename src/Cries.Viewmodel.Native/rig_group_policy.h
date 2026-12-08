#ifndef CRIES_RIG_GROUP_POLICY_H
#define CRIES_RIG_GROUP_POLICY_H
#include "rig_player.h"
#include "observer.h"
/* Specific default-Knife diagnostic policy. A commit requires the real checked
   four-part CS render/composite results and exact original knife proof. It
   does not grant ownership of native buffers or recognize input/game actions. */
typedef struct {CvExecutableIdentity knife;uint64_t scene,reset,draw,deadline,revision;uint32_t seen;unsigned valid;} CvRigGroup;
int CvRigGroupCommit(CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,const unsigned char knife_digest[32],
 const CvRigPlaybackReport*,const CvSkinCompositeReport*,uint64_t deadline,uint64_t revision,uint64_t now);
int CvRigGroupSameCohort(const CvRigGroup*,const CvFacts*,uint64_t deadline,uint64_t revision,uint64_t now);
/* Normalized XYZUV + uint32 indices from the checked mesh reader. Identity is
   UV/topology only; positions remain animated and must never be cached static. */
unsigned CvRigNativeArmKind(const void*,size_t,uint32_t vertices,uint32_t indices);
int CvRigGroupAcceptArm(CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,const void*,size_t,
 uint32_t vertices,uint32_t indices,uint64_t deadline,uint64_t revision,uint64_t now);
#endif
