#include "knife_rig_relation.h"
#include "knife_identities.h"
#include <string.h>
static int hash(const unsigned char *v,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[2*i]!=digits[v[i]>>4]||hex[2*i+1]!=digits[v[i]&15])return 0;return 1;}
/* Reviewed identities come from profiles/viewmodel/knife-identity.json via the
   generated table, so adding a weaponskin never touches this file again. */
int CvKnifeRigKnifePayload(const unsigned char digest[32]){
 if(!digest)return 0;
 for(unsigned i=0;i<CRIES_KNIFE_IDENTITY_COUNT;i++)if(hash(digest,cries_knife_identities[i].payload))return 1;
 return 0;
}
int CvKnifeRigKnifeCounts(const unsigned char digest[32],unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes){
 if(!digest||!vertex_count||!index_count||!vertex_bytes||!index_bytes)return 0;
 for(unsigned i=0;i<CRIES_KNIFE_IDENTITY_COUNT;i++){const CriesKnifeIdentity *r=cries_knife_identities+i;
  if(hash(digest,r->payload)&&vertex_count==r->vertex_count&&index_count==r->index_count&&vertex_bytes==r->vertex_bytes&&index_bytes==r->index_bytes)return 1;}
 return 0;
}
static int executable(const CvExecutableIdentity *e){return e&&e->identity.context_generation&&e->identity.share_group&&e->identity.program_generation&&e->identity.link_generation&&e->identity.program&&!e->identity.pending_delete;}
int CvKnifeRigKnifeSource(const CvExecutableIdentity *e){
 if(!executable(e))return 0;
 for(unsigned i=0;i<CRIES_KNIFE_IDENTITY_COUNT;i++){const CriesKnifeIdentity *r=cries_knife_identities+i;
  if(hash(e->vertex,r->vertex)&&hash(e->fragment,r->fragment))return 1;}
 return 0;
}
/* Diagnostic: which reviewed shader halves an unidentified draw shares (bit0 knife vertex, bit1 knife fragment, bit2 arm vertex, bit3 arm fragment). */
unsigned CvKnifeRigShaderMatch(const CvExecutableIdentity *e){
 unsigned m=0;if(!e)return 0;
 for(unsigned i=0;i<CRIES_KNIFE_IDENTITY_COUNT;i++){const CriesKnifeIdentity *r=cries_knife_identities+i;
  if(hash(e->vertex,r->vertex))m|=1u;if(hash(e->fragment,r->fragment))m|=2u;if(hash(e->vertex,r->arm_vertex))m|=4u;if(hash(e->fragment,r->arm_fragment))m|=8u;}
 return m;
}
int CvKnifeRigArmSource(const CvExecutableIdentity *e){
 if(!executable(e))return 0;
 for(unsigned i=0;i<CRIES_KNIFE_IDENTITY_COUNT;i++){const CriesKnifeIdentity *r=cries_knife_identities+i;
  if(hash(e->vertex,r->arm_vertex)&&hash(e->fragment,r->arm_fragment))return 1;}
 return 0;
}
static int facts(const CvExecutableIdentity *e,const CvFacts *f,unsigned role){return executable(e)&&f&&f->role==role&&f->context_generation==e->identity.context_generation&&f->program_generation==e->identity.program_generation&&f->link_generation==e->identity.link_generation&&f->scene_sequence&&f->reset_sequence>f->scene_sequence&&f->draw_sequence>f->reset_sequence&&!f->scene_framebuffer&&!f->current_framebuffer&&(f->verified_flags&(CV_FULL_DEPTH_RESET|CV_CONTEXT))==(CV_FULL_DEPTH_RESET|CV_CONTEXT);}
static int lease(uint64_t request,uint64_t deadline,uint64_t now){return request&&deadline&&now<deadline&&deadline-now<=15000;}
int CvKnifeRigCaptureObserve(CvKnifeRigCapture *s,const CvExecutableIdentity *e,const CvFacts *f,uint64_t request,uint64_t deadline,uint64_t now){
 if(!s)return 0;s->valid=0;if(!CvKnifeRigKnifeSource(e)||!facts(e,f,CV_WEAPON)||!lease(request,deadline,now))return 0;
 s->knife=*e;s->scene=f->scene_sequence;s->reset=f->reset_sequence;s->draw=f->draw_sequence;s->request=request;s->deadline=deadline;s->valid=1;return 1;
}
int CvKnifeRigCaptureMatches(const CvKnifeRigCapture *s,const CvExecutableIdentity *e,const CvFacts *f,uint64_t request,uint64_t deadline,uint64_t now){
 return s&&s->valid&&CvKnifeRigArmSource(e)&&facts(e,f,CV_ARMS)&&lease(request,deadline,now)&&request==s->request&&deadline==s->deadline&&e->identity.context_generation==s->knife.identity.context_generation&&e->identity.share_group==s->knife.identity.share_group&&f->scene_sequence==s->scene&&f->reset_sequence==s->reset&&f->draw_sequence>s->draw&&f->draw_sequence-s->draw<=128;
}
