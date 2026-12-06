#include "training_policy.h"
#include <math.h>
#include <string.h>
static const unsigned char weapon_v[32]={0xe2,0xc5,0x63,0x99,0xfd,0x01,0xc3,0x36,0xf5,0x47,0x97,0xe4,0x52,0xff,0xd2,0x7e,0x72,0x37,0x4b,0x65,0xb8,0xdb,0xd3,0xb2,0xfc,0x42,0xd2,0x98,0x27,0x13,0xff,0xcf};
static const unsigned char weapon_f[32]={0x0c,0x71,0x50,0xb9,0x6b,0x6b,0xa5,0x71,0x93,0x5c,0x2c,0x5f,0xca,0x10,0x1c,0xcf,0xc7,0x8a,0xa1,0xab,0x7d,0x69,0xd6,0xe4,0x08,0x1f,0x5a,0x3a,0x82,0xe1,0x08,0xb5};
static const unsigned char arms_v[32]={0xcf,0x5d,0x0e,0xf1,0x32,0x98,0xb7,0x55,0x73,0xfa,0xc7,0xc2,0x8f,0xfe,0x66,0x31,0xa2,0xf9,0x8c,0x62,0x30,0xde,0x59,0x78,0xd4,0x23,0x9a,0xe6,0xd6,0xac,0x54,0xa1};
static const unsigned char arms_f[32]={0x49,0x4e,0xe4,0x6d,0xae,0xe1,0x5d,0xe1,0x78,0x44,0xdb,0x1a,0xee,0x42,0x5b,0xb3,0x71,0xbd,0x6e,0x6e,0x43,0x80,0x05,0x47,0x7b,0x47,0xb1,0x90,0x14,0x09,0x75,0x96};
static CvObservedCatalog variants[62];static size_t variant_count;
unsigned CvTrainingCatalog(CvObservedCatalog *out,size_t capacity){
 if(!out||capacity<2+variant_count)return 0;memset(out,0,(2+variant_count)*sizeof(*out));
 memcpy(out[0].vertex,weapon_v,32);memcpy(out[0].fragment,weapon_f,32);out[0].role=CV_WEAPON;
 memcpy(out[1].vertex,arms_v,32);memcpy(out[1].fragment,arms_f,32);out[1].role=CV_ARMS;
#ifdef CV_RELEASE_VIEWMODEL
 out[0].role|=(CV_ROLE_ALLOW_DEPTH_MASKED|CV_ROLE_ALLOW_DEPTH_LESS);out[1].role|=(CV_ROLE_ALLOW_DEPTH_MASKED|CV_ROLE_ALLOW_DEPTH_LESS);
#endif
 out[0].matrix_name=out[1].matrix_name="hlslcc_mtx4x4unity_MatrixVP";for(size_t i=0;i<variant_count;i++)out[2+i]=variants[i];return (unsigned)(2+variant_count); /* accepted stays zero */
}
int CvTrainingReplaceVariants(CvObserver *observer,const CvObservedCatalog *entries,size_t count){
 if(count>62||(!entries&&count))return 0;CvObservedCatalog all[64];size_t old_count=variant_count;variant_count=0;unsigned base=CvTrainingCatalog(all,64);variant_count=old_count;if(base!=2)return 0;
 for(size_t i=0;i<count;i++){all[2+i]=entries[i];all[2+i].matrix_name="hlslcc_mtx4x4unity_MatrixVP";if(all[2+i].transform_accepted)return 0;}
 if(!CvObserverReplaceCatalog(observer,all,count+2))return 0;
 for(size_t i=0;i<count;i++)variants[i]=all[2+i];variant_count=count;return 1;
}
int CvTrainingCameraCandidate(const CvFacts *f,const CvExecutableIdentity *e){return CvTrainingCameraReason(f,e,NULL)==0;}
unsigned CvTrainingCameraReason(const CvFacts *f,const CvExecutableIdentity *e,CvTrainingCameraMetrics *metrics){
 CvTrainingCameraMetrics m={NAN,NAN,NAN,NAN};if(metrics)*metrics=m;
 if(!f||!e||!f->context_generation||f->context_generation!=e->identity.context_generation||f->program_generation!=e->identity.program_generation||f->link_generation!=e->identity.link_generation)return 1;
 const unsigned required=CV_CONTEXT|CV_FULL_DEPTH_RESET|CV_DRAW_STATE|CV_VEC4_ARRAY;
 if((f->verified_flags&required)!=required||(f->role!=CV_WEAPON&&f->role!=CV_ARMS)||f->scene_framebuffer||f->current_framebuffer||memcmp(f->scene_viewport,f->current_viewport,sizeof(f->scene_viewport))||f->current_viewport[2]<1||f->current_viewport[3]<1||!f->scene_sequence||!(f->scene_sequence<f->reset_sequence&&f->reset_sequence<f->draw_sequence))return 2;
 const unsigned char *v=f->role==CV_WEAPON?weapon_v:arms_v,*p=f->role==CV_WEAPON?weapon_f:arms_f;int color=(f->verified_flags&CV_COLOR_ONLY_PASS)!=0,less=(f->verified_flags&CV_LESS_DEPTH_TEST)!=0,depth_only=(f->verified_flags&CV_DEPTH_ONLY_PASS)!=0;if(color&&depth_only)return 3;unsigned caps=0;
#ifdef CV_RELEASE_VIEWMODEL
 caps=(CV_ROLE_ALLOW_DEPTH_MASKED|CV_ROLE_ALLOW_DEPTH_LESS);
#endif
 int matched=(!depth_only||(caps&CV_ROLE_ALLOW_DEPTH_ONLY))&&(!color||(caps&CV_ROLE_ALLOW_DEPTH_MASKED))&&(!less||(caps&(color?CV_ROLE_ALLOW_DEPTH_MASKED:CV_ROLE_ALLOW_DEPTH_LESS)))&&!memcmp(e->vertex,v,32)&&!memcmp(e->fragment,p,32);
 for(size_t i=0;!matched&&i<variant_count;i++)if((variants[i].role&CV_ROLE_BASE_MASK)==f->role&&(!depth_only||(variants[i].role&CV_ROLE_ALLOW_DEPTH_ONLY))&&(!color||(variants[i].role&CV_ROLE_ALLOW_DEPTH_MASKED))&&(!less||(variants[i].role&(color?CV_ROLE_ALLOW_DEPTH_MASKED:CV_ROLE_ALLOW_DEPTH_LESS)))&&!memcmp(e->vertex,variants[i].vertex,32)&&!memcmp(e->fragment,variants[i].fragment,32))matched=1;if(!matched)return 3;
 return CriesViewmodelForegroundRelation(f->scene_vp,f->candidate_vp,metrics);
}
