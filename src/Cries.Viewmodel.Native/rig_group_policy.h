#ifndef CRIES_RIG_GROUP_POLICY_H
#define CRIES_RIG_GROUP_POLICY_H
#include "rig_player.h"
#include "observer.h"
/* Specific default-Knife diagnostic policy. A commit requires the real checked
   four-part CS render/composite results and exact original knife proof. It
   does not grant ownership of native buffers or recognize input/game actions. */
typedef struct {CvExecutableIdentity knife;uint64_t scene,reset,draw,deadline,revision;uint32_t seen;unsigned valid,continuation,skin;} CvRigGroup;
int CvRigGroupCommit(CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,const unsigned char knife_digest[32],
 const CvRigPlaybackReport*,const CvSkinCompositeReport*,uint64_t deadline,uint64_t revision,uint64_t now);
/* Group commit for a structurally admitted (non-catalog) skin knife: no reviewed source, digest or
   verified-flag facts exist for it, so only the render/composite proof, lease and framebuffer-free context are checked. */
int CvRigGroupCommitSkin(CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,const CvRigPlaybackReport*,const CvSkinCompositeReport*,uint64_t deadline,uint64_t revision,uint64_t now);
int CvRigGroupSameCohort(const CvRigGroup*,const CvFacts*,uint64_t deadline,uint64_t revision,uint64_t now);
/* Normalized XYZUV + uint32 indices from the checked mesh reader. Identity is
   UV/topology only; positions remain animated and must never be cached static. */
unsigned CvRigNativeArmKind(const void*,size_t,uint32_t vertices,uint32_t indices);
int CvRigNativeArmSignature(const void*,size_t,uint32_t vertices,uint32_t indices,unsigned char digest[32]);
int CvRigNativeArmSignatureWhy(const void*,size_t,uint32_t vertices,uint32_t indices,unsigned char digest[32],unsigned *why);
/* How long the original stays after a failure: 250 ms for an isolated one, 3 s when the previous failure was under 2 s earlier (a persistent fault must not strobe). */
unsigned CvRigLatchMilliseconds(uint64_t now,uint64_t previous_failure);
int CvRigContextStale(int created,uint64_t old_handle,uint64_t old_generation,uint64_t handle,uint64_t generation);
int CvRigGroupAcceptArm(CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,const void*,size_t,
 uint32_t vertices,uint32_t indices,uint64_t deadline,uint64_t revision,uint64_t now);
/* Limited fixed-default-Knife training continuity. A real complete group is
   required; continuations never extend this 750 ms original-proof budget.
   Current arm source/camera/topology and original shader lifetime must still
   be checked by the caller. This is not current weapon/action recognition. */
typedef struct {CvRigGroup original;uint64_t verified;int32_t viewport[4];} CvRigHeld;
int CvRigHeldConfirm(CvRigHeld*,const CvRigGroup*,const CvExecutableIdentity*,const CvFacts*,uint64_t now);
unsigned CvRigHeldResumeWhy(const CvRigHeld*,const CvExecutableIdentity*,const CvFacts*,uint64_t deadline,uint64_t revision,uint64_t now);
int CvRigHeldCanResume(const CvRigHeld*,const CvExecutableIdentity*,const CvFacts*,uint64_t deadline,uint64_t revision,uint64_t now);
int CvRigHeldResume(CvRigGroup*,const CvRigHeld*,const CvExecutableIdentity*,const CvFacts*,unsigned freshly_checked_arm_kind,
 const CvRigPlaybackReport*,const CvSkinCompositeReport*,uint64_t deadline,uint64_t revision,uint64_t now);
#endif
