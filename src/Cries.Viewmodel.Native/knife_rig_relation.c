#include "knife_rig_relation.h"
#include <string.h>
static int hash(const unsigned char *v,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[2*i]!=digits[v[i]>>4]||hex[2*i+1]!=digits[v[i]&15])return 0;return 1;}
int CvKnifeRigKnifePayload(const unsigned char digest[32]){return digest&&hash(digest,"a94b50025f43c680c9fab5d899c8d4b412f35027958030a441144f4ef8dc77fa");}
static int executable(const CvExecutableIdentity *e){return e&&e->identity.context_generation&&e->identity.share_group&&e->identity.program_generation&&e->identity.link_generation&&e->identity.program&&!e->identity.pending_delete;}
int CvKnifeRigKnifeSource(const CvExecutableIdentity *e){return executable(e)&&hash(e->vertex,"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf")&&hash(e->fragment,"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5");}
int CvKnifeRigArmSource(const CvExecutableIdentity *e){return executable(e)&&hash(e->vertex,"cf5d0ef13298b75573fac7c28ffe6631a2f98c6230de5978d4239ae6d6ac54a1")&&hash(e->fragment,"494ee46daee15de17844db1aee425bb371bd6e6e438005477b47b19014097596");}
static int facts(const CvExecutableIdentity *e,const CvFacts *f,unsigned role){return executable(e)&&f&&f->role==role&&f->context_generation==e->identity.context_generation&&f->program_generation==e->identity.program_generation&&f->link_generation==e->identity.link_generation&&f->scene_sequence&&f->reset_sequence>f->scene_sequence&&f->draw_sequence>f->reset_sequence&&!f->scene_framebuffer&&!f->current_framebuffer&&(f->verified_flags&(CV_FULL_DEPTH_RESET|CV_CONTEXT))==(CV_FULL_DEPTH_RESET|CV_CONTEXT);}
static int lease(uint64_t request,uint64_t deadline,uint64_t now){return request&&deadline&&now<deadline&&deadline-now<=15000;}
int CvKnifeRigCaptureObserve(CvKnifeRigCapture *s,const CvExecutableIdentity *e,const CvFacts *f,uint64_t request,uint64_t deadline,uint64_t now){
 if(!s)return 0;s->valid=0;if(!CvKnifeRigKnifeSource(e)||!facts(e,f,CV_WEAPON)||!lease(request,deadline,now))return 0;
 s->knife=*e;s->scene=f->scene_sequence;s->reset=f->reset_sequence;s->draw=f->draw_sequence;s->request=request;s->deadline=deadline;s->valid=1;return 1;
}
int CvKnifeRigCaptureMatches(const CvKnifeRigCapture *s,const CvExecutableIdentity *e,const CvFacts *f,uint64_t request,uint64_t deadline,uint64_t now){
 return s&&s->valid&&CvKnifeRigArmSource(e)&&facts(e,f,CV_ARMS)&&lease(request,deadline,now)&&request==s->request&&deadline==s->deadline&&e->identity.context_generation==s->knife.identity.context_generation&&e->identity.share_group==s->knife.identity.share_group&&f->scene_sequence==s->scene&&f->reset_sequence==s->reset&&f->draw_sequence>s->draw&&f->draw_sequence-s->draw<=128;
}
