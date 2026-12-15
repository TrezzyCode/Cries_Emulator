#include "rig_group_policy.h"
#include "knife_rig_relation.h"
#include "training_policy.h"
#include <math.h>
#include <string.h>
static int hex(const unsigned char *value,const char *h){static const char d[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(h[2*i]!=d[value[i]>>4]||h[2*i+1]!=d[value[i]&15])return 0;return 1;}
static int lease(uint64_t deadline,uint64_t revision,uint64_t now){return revision&&deadline>now&&deadline-now<=60000;}
static int facts(const CvExecutableIdentity *e,const CvFacts *f,unsigned role){
 return e&&f&&e->identity.share_group&&e->identity.context_generation&&e->identity.program_generation&&e->identity.link_generation&&e->identity.program&&!e->identity.pending_delete&&f->role==role&&(f->verified_flags&127u)==127u&&CvTrainingCameraCandidate(f,e);
}
unsigned CvRigLatchMilliseconds(uint64_t now,uint64_t previous_failure){
 return previous_failure&&now>=previous_failure&&now-previous_failure<2000?3000u:250u;
}
/* True when CS resources were fully created for an earlier GL context and the current draw is on a different one (the game relaunched inside the same host process). The old objects must be abandoned, never deleted by name on the new context, and then created again. */
int CvRigContextStale(int created,uint64_t old_handle,uint64_t old_generation,uint64_t handle,uint64_t generation){
 return created&&old_handle&&old_generation&&handle&&generation&&(old_handle!=handle||old_generation!=generation);
}
int CvRigGroupCommit(CvRigGroup *g,const CvExecutableIdentity *e,const CvFacts *f,const unsigned char digest[32],const CvRigPlaybackReport *render,const CvSkinCompositeReport *composite,uint64_t deadline,uint64_t revision,uint64_t now){
 if(!g)return 0;memset(g,0,sizeof(*g));
 if(!CvKnifeRigKnifeSource(e)||!facts(e,f,CV_WEAPON)||!CvKnifeRigKnifePayload(digest)||!render||render->action<1||render->action>6||render->frame>=CV_RIG_FRAMES||render->visibility!=15||render->render.drawn_parts!=15||render->render.complete!=1||render->render.restored!=1||!composite||composite->drawn!=1||composite->restored!=1||!lease(deadline,revision,now))return 0;
 g->knife=*e;g->scene=f->scene_sequence;g->reset=f->reset_sequence;g->draw=f->draw_sequence;g->deadline=deadline;g->revision=revision;g->valid=1;return 1;
}
int CvRigGroupCommitSkin(CvRigGroup *g,const CvExecutableIdentity *e,const CvFacts *f,const CvRigPlaybackReport *render,const CvSkinCompositeReport *composite,uint64_t deadline,uint64_t revision,uint64_t now){
 if(!g)return 0;memset(g,0,sizeof(*g));
 if(!e||!f||!e->identity.share_group||!e->identity.context_generation||!e->identity.program_generation||!e->identity.link_generation||!e->identity.program||e->identity.pending_delete||f->role!=CV_WEAPON||f->scene_framebuffer||f->current_framebuffer||f->context_generation!=e->identity.context_generation||!render||render->action<1||render->action>6||render->frame>=CV_RIG_FRAMES||render->visibility!=15||render->render.drawn_parts!=15||render->render.complete!=1||render->render.restored!=1||!composite||composite->drawn!=1||composite->restored!=1||!lease(deadline,revision,now))return 0;
 g->knife=*e;g->scene=f->scene_sequence;g->reset=f->reset_sequence;g->draw=f->draw_sequence;g->deadline=deadline;g->revision=revision;g->valid=1;g->skin=1;return 1;
}
int CvRigGroupSameCohort(const CvRigGroup *g,const CvFacts *f,uint64_t deadline,uint64_t revision,uint64_t now){
 return g&&g->valid&&f&&lease(deadline,revision,now)&&g->deadline==deadline&&g->revision==revision&&f->context_generation==g->knife.identity.context_generation&&(g->skin||(f->scene_sequence==g->scene&&f->reset_sequence==g->reset))&&f->draw_sequence>g->draw&&f->draw_sequence-g->draw<=128&&!f->scene_framebuffer&&!f->current_framebuffer;
}
/* Shape signature of an arm mesh (UVs plus indices, positions excluded). Returns 1 and fills digest only for a structurally valid, aligned mesh. Used both to recognise reviewed arm meshes and to publish the signature of an unrecognised one for review. */
/* why: 0 valid, 1 null/args, 2 misaligned, 3 counts out of range, 4 byte count mismatch, 5 non-finite or out-of-range vertex value, 6 index out of range, 7 hash failure. */
int CvRigNativeArmSignatureWhy(const void *value,size_t bytes,uint32_t vertices,uint32_t indices,unsigned char digest[32],unsigned *why){
 unsigned code=0;if(why)*why=0;
 if(!value||!digest)code=1;else if((uintptr_t)value&3)code=2;else if(!vertices||!indices||vertices>(1u<<20)||indices>(1u<<21))code=3;else if(bytes!=(size_t)vertices*20+(size_t)indices*4)code=4;
 if(code){if(why)*why=code;return 0;}
 const unsigned char *data=value;
 size_t signature_bytes=8+(size_t)vertices*8+(size_t)indices*4;unsigned char *signature=HeapAlloc(GetProcessHeap(),0,signature_bytes);if(!signature){if(why)*why=7;return 0;}
 memcpy(signature,&vertices,4);memcpy(signature+4,&indices,4);
 for(uint32_t i=0;!code&&i<vertices;i++){
  float vertex[5];memcpy(vertex,data+(size_t)i*20,20);for(unsigned j=0;j<5;j++)if(!isfinite(vertex[j])||fabsf(vertex[j])>(j<3?1000000.0f:16.0f)){code=5;break;}
  if(!code)memcpy(signature+8+(size_t)i*8,data+(size_t)i*20+12,8);
 }
 for(uint32_t i=0;!code&&i<indices;i++){uint32_t index;memcpy(&index,data+(size_t)vertices*20+(size_t)i*4,4);if(index>=vertices)code=6;}
 if(!code)memcpy(signature+8+(size_t)vertices*8,data+(size_t)vertices*20,(size_t)indices*4);
 if(!code&&!CvObserverHash(signature,signature_bytes,digest))code=7;
 HeapFree(GetProcessHeap(),0,signature);if(why)*why=code;return code==0;
}
int CvRigNativeArmSignature(const void *value,size_t bytes,uint32_t vertices,uint32_t indices,unsigned char digest[32]){return CvRigNativeArmSignatureWhy(value,bytes,vertices,indices,digest,NULL);}
unsigned CvRigNativeArmKind(const void *value,size_t bytes,uint32_t vertices,uint32_t indices){
 const char *expected=NULL;unsigned kind=0;
 if(vertices==4572&&indices==23946){expected="6dd45442a730ef2c3d3c6a428cac275f8cfc679f83f0e210657d7ff774768f3a";kind=1;}
 /* Live T side of the same map: the arm mesh of the other team, read from a real match (4798 vertices, 25176 indices, signature hash published by the game draw itself). It fills the same first arm slot as the CT mesh. */
 else if(vertices==4798&&indices==25176){expected="c5b0502ba14b9947a8e74529fad63ce4d101eb4df192da4e8c4a8c5f76d5793a";kind=1;}
 /* Live T side, second arm mesh of the same real match (888 vertices, 4614 indices). It fills the second arm slot. */
 else if(vertices==888&&indices==4614){expected="58c158770eb4641ac75d0645ceee677283bd9a27e0e5c990a861d879fd1a21e8";kind=2;}
 else if(vertices==994&&indices==5250){expected="367e59eaeddcc5ae03153721e18573919d3c59b824c35b731ea9ad4e45983c1b";kind=2;}else return 0;
 unsigned char digest[32];return CvRigNativeArmSignature(value,bytes,vertices,indices,digest)&&hex(digest,expected)?kind:0;
}
int CvRigGroupAcceptArm(CvRigGroup *g,const CvExecutableIdentity *e,const CvFacts *f,const void *data,size_t bytes,uint32_t vertices,uint32_t indices,uint64_t deadline,uint64_t revision,uint64_t now){
 if(!g)return 0;unsigned kind=0;
 if(CvRigGroupSameCohort(g,f,deadline,revision,now)&&CvKnifeRigArmSource(e)&&facts(e,f,CV_ARMS)&&e->identity.share_group==g->knife.identity.share_group)kind=CvRigNativeArmKind(data,bytes,vertices,indices);
 if(!kind||(g->seen&(1u<<(kind-1)))){g->valid=0;return 0;}
 g->seen|=1u<<(kind-1);return 1;
}

int CvRigHeldConfirm(CvRigHeld *h,const CvRigGroup *g,const CvExecutableIdentity *e,const CvFacts *f,uint64_t now){
 if(!h||!g||!g->valid||g->continuation||g->seen!=3||!e||!f||!CvKnifeRigKnifeSource(&g->knife)||!CvKnifeRigArmSource(e)||!facts(e,f,CV_ARMS)||e->identity.share_group!=g->knife.identity.share_group||!CvRigGroupSameCohort(g,f,g->deadline,g->revision,now))return 0;
 h->original=*g;h->verified=now;memcpy(h->viewport,f->current_viewport,sizeof(h->viewport));return 1;
}
/* Diagnostic: the first held-resume condition that fails, numbered in order (0 = resume allowed). */
unsigned CvRigHeldResumeWhy(const CvRigHeld *h,const CvExecutableIdentity *e,const CvFacts *f,uint64_t deadline,uint64_t revision,uint64_t now){
 if(!h)return 1u;
 if(!h->original.valid)return 2u;
 if(h->original.continuation)return 3u;
 if(h->original.seen!=3)return 4u;
 if(h->original.knife.identity.pending_delete)return 5u;
 if(!h->original.knife.identity.program)return 6u;
 if(!h->original.knife.identity.program_generation)return 7u;
 if(!h->original.knife.identity.link_generation)return 8u;
 if(now<h->verified)return 9u;
 if(now-h->verified>750)return 10u;
 if(!lease(deadline,revision,now))return 11u;
 if(deadline!=h->original.deadline)return 12u;
 if(revision!=h->original.revision)return 13u;
 if(!CvKnifeRigKnifeSource(&h->original.knife))return 14u;
 if(!CvKnifeRigArmSource(e))return 15u;
 if(!facts(e,f,CV_ARMS))return 16u;
 if(e->identity.share_group!=h->original.knife.identity.share_group)return 17u;
 if(e->identity.context_generation!=h->original.knife.identity.context_generation)return 18u;
 if(memcmp(h->viewport,f->current_viewport,sizeof(h->viewport)))return 19u;
 if(f->scene_sequence<=h->original.scene)return 20u;
 if(f->reset_sequence<=h->original.reset)return 21u;
 if(f->draw_sequence<=h->original.draw)return 22u;
 if((f->verified_flags&(CV_COLOR_ONLY_PASS|CV_LESS_DEPTH_TEST|CV_DEPTH_ONLY_PASS)))return 23u;
 return 0;
}
int CvRigHeldCanResume(const CvRigHeld *h,const CvExecutableIdentity *e,const CvFacts *f,uint64_t deadline,uint64_t revision,uint64_t now){return CvRigHeldResumeWhy(h,e,f,deadline,revision,now)==0;}
int CvRigHeldResume(CvRigGroup *g,const CvRigHeld *h,const CvExecutableIdentity *e,const CvFacts *f,unsigned kind,const CvRigPlaybackReport *r,const CvSkinCompositeReport *c,uint64_t deadline,uint64_t revision,uint64_t now){
 if(!g||(h&&g==&h->original))return 0;memset(g,0,sizeof(*g));
 if(!CvRigHeldCanResume(h,e,f,deadline,revision,now)||kind<1||kind>2||!r||r->action<1||r->action>6||r->frame>=CV_RIG_FRAMES||r->visibility!=15||r->render.drawn_parts!=15||r->render.complete!=1||r->render.restored!=1||!c||c->drawn!=1||c->restored!=1)return 0;
 *g=h->original;g->scene=f->scene_sequence;g->reset=f->reset_sequence;g->draw=f->draw_sequence;g->seen=1u<<(kind-1);g->continuation=1;return 1;
}
