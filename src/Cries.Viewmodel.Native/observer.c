#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "observer.h"
#if defined(CV_CS_KNIFE_RIG_PREVIEW)
#include "knife_signature.h"
#endif
#include "reset_reader.h"
#if defined(CV_OWNED_CAMERA_CACHE) && !defined(CV_RELEASE_VIEWMODEL)
/* Never-deploy GPU fixture exercises the same observer cache without enabling
   a production controller, catalog publisher or host identity route. */
#define CV_RELEASE_VIEWMODEL
#endif

#ifdef CV_TRAINING_PREVIEW
/* Existing host09 boot exceeds the owned-fixture 64 live shader limit. These
   bounded metadata tables hold identity only, never transform admission. */
#define SHADERS 1024
#define PROGRAMS 512
#define CONTEXTS 16
#define THREADS 32
#else
#define SHADERS 64
#define PROGRAMS 64
#define CONTEXTS 8
#define THREADS 16
#endif
#define CATALOG 64
#define NAME 96
typedef struct {
 uint64_t handle,generation,group,owner;
 unsigned mode,known,legacy_creation,last_scene_refusal;
 int framebuffer,viewport[4],depth_test,depth_function,depth_write,color[4],scissor,scissor_box[4];
 double clear_depth;
 uint64_t scene_sequence,reset_sequence,pending_clear;
 float scene[16];int active;
#ifdef CV_RELEASE_VIEWMODEL
 uint64_t opaque_sequence,opaque_tick;float opaque_camera[16];int opaque_viewport[4],opaque_valid;
#endif
} Context;
typedef struct {uint64_t id;int context;} Thread;
typedef struct {
 uint32_t handle,kind;uint64_t group,generation;
 unsigned char source[32],compiled[32];
 int source_known,compile_known,compile_pending,pending_delete,attachments;
} Shader;
typedef struct {
 uint32_t handle;uint64_t group,generation,link;
 int attached[8],attached_count,pending_match,match,confirmed,link_status,pending_delete;
 int interface_known,interface_bad,locations[4],location_mask,matrix_mask;
 int other_locations[32],other_count;
 float matrix[16];
 unsigned char linked_vertex[32],linked_fragment[32];int linked_sources;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedTransform submitted;uint64_t submitted_epoch;
#endif
} Program;
typedef struct {unsigned char vertex[32],fragment[32];char matrix_name[NAME];unsigned role,accepted;} Catalog;
struct CvObserver {
 uint64_t serial,sequence;
 int lost;unsigned loss_reason,reset_failure;size_t count;Catalog catalog[CATALOG];
 uint64_t camera_recoveries;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 uint64_t submitted_epoch,submitted_deadline,submitted_clock;
#endif
 Context contexts[CONTEXTS];Thread threads[THREADS];Shader shaders[SHADERS];Program programs[PROGRAMS];
};
static void loss(CvObserver *o,unsigned reason){if(o){if(!o->lost)o->loss_reason=reason;o->lost=1;}}
unsigned CvObserverLossReason(const CvObserver *o){return o?o->loss_reason:0;}
unsigned CvObserverResetFailure(const CvObserver *o){return o?o->reset_failure:0;}
uint64_t CvObserverCameraRecoveries(const CvObserver *o){return o?o->camera_recoveries:0;}
const char *CvObserverLossName(const CvObserver *o){
 static const char *names[]={"none","external-history","sequence-overflow","duplicate-context","unknown-share-parent","context-capacity","unknown-share-endpoint","populated-share-merge","thread-capacity","unknown-current-context","context-owner-conflict","duplicate-shader","shader-capacity","duplicate-program","program-capacity","unknown-attached-shader","attachment-capacity","unknown-current-program","unknown-state-event"};
 unsigned reason=CvObserverLossReason(o);return reason<sizeof(names)/sizeof(*names)?names[reason]:"unknown-observer-loss";
}
static uint64_t tick(CvObserver *o){if(!o||o->lost)return 0;if(++o->sequence==0)loss(o,2);return o->sequence;}
static void phase(Context *c){if(c){c->scene_sequence=c->reset_sequence=c->pending_clear=0;c->last_scene_refusal=0;}}
static int full_scissor(Context *c){
 if(!c)return 0;if(!c->scissor)return 1;
 unsigned needed=(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_SCISSOR_BOX);
 return (c->known&needed)==needed&&c->viewport[2]>0&&c->viewport[3]>0&&c->scissor_box[2]>=0&&c->scissor_box[3]>=0&&
  c->scissor_box[0]<=c->viewport[0]&&c->scissor_box[1]<=c->viewport[1]&&
  (int64_t)c->scissor_box[0]+c->scissor_box[2]>=(int64_t)c->viewport[0]+c->viewport[2]&&
  (int64_t)c->scissor_box[1]+c->scissor_box[3]>=(int64_t)c->viewport[1]+c->viewport[3];
}
static Context *context_handle(CvObserver *o,uint64_t handle){if(o&&!o->lost)for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle==handle&&handle)return &o->contexts[i];return NULL;}
static Context *current(CvObserver *o,uint64_t thread){if(o&&!o->lost)for(unsigned i=0;i<THREADS;i++)if(o->threads[i].id==thread&&thread&&o->threads[i].context>=0){Context *c=&o->contexts[o->threads[i].context];if(c->handle&&c->owner==thread)return c;}return NULL;}
static Program *program(CvObserver *o,Context *c,uint32_t handle){if(c&&handle)for(unsigned i=0;i<PROGRAMS;i++)if(o->programs[i].handle==handle&&o->programs[i].group==c->group)return &o->programs[i];return NULL;}
static Program *active(CvObserver *o,Context *c){if(!c||c->active<0)return NULL;Program *p=&o->programs[c->active];return p->handle&&p->group==c->group?p:NULL;}
static Shader *shader(CvObserver *o,Context *c,uint32_t handle){if(c&&handle)for(unsigned i=0;i<SHADERS;i++)if(o->shaders[i].handle==handle&&o->shaders[i].group==c->group)return &o->shaders[i];return NULL;}
static void invalidate_program(Program *p){if(p){
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedInvalidate(&p->submitted);
#endif
 p->confirmed=0;p->match=p->pending_match=-1;p->link_status=-1;p->interface_known=0;p->interface_bad=0;p->location_mask=p->matrix_mask=0;p->other_count=0;p->linked_sources=0;}}
static void shader_release(Shader *s){if(s&&s->pending_delete&&!s->attachments)memset(s,0,sizeof(*s));}
static void group_phase(CvObserver *o,uint64_t group){for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle&&o->contexts[i].group==group)phase(&o->contexts[i]);}
static void program_release(CvObserver *o,Program *p){
 if(!p||!p->pending_delete)return;int index=(int)(p-o->programs);
 for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle&&o->contexts[i].group==p->group&&o->contexts[i].active==index)return;
 for(int i=0;i<p->attached_count;i++){Shader *s=&o->shaders[p->attached[i]];s->attachments--;shader_release(s);}
 group_phase(o,p->group);memset(p,0,sizeof(*p));
}
static int matrix_recordable(Program *p){return p&&p->link_status==1&&p->linked_sources;}
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
static int submitted_reviewed(CvObserver *o,Program *p){if(!matrix_recordable(p)||p->pending_delete||!p->confirmed||p->match<0)return 0;unsigned role=o->catalog[p->match].role&CV_ROLE_BASE_MASK;return role==CV_WEAPON||role==CV_ARMS;}
static CvSubmittedKey submitted_key(Context *c,Program *p){return (CvSubmittedKey){c->generation,c->group,p->generation,p->link,p->handle};}
static CvSubmittedTransform *submitted_prepare(CvObserver *o,Context *c,Program *p){
 if(!c||!submitted_reviewed(o,p)||o->sequence<=1)return NULL;
 CvSubmittedKey key=submitted_key(c,p);CvSubmittedTransform *s=&p->submitted;uint64_t now=GetTickCount64();
 if(!s->bound||s->key.share_group!=key.share_group||s->key.program_generation!=key.program_generation||s->key.link_generation!=key.link_generation||s->key.program!=key.program){
  if(!CvSubmittedBind(s,&key,o->sequence-1,now))return NULL;p->submitted_epoch=0;
 }else if(s->key.context_generation!=key.context_generation&&!CvSubmittedRecontext(s,&key,now))return NULL;
 if(p->submitted_epoch!=o->submitted_epoch){CvSubmittedEnd(s);p->submitted_epoch=o->submitted_epoch;if(o->submitted_deadline>now&&!CvSubmittedBegin(s,&key,now,o->submitted_deadline))return NULL;}
 return s;
}
int CvObserverSubmittedBegin(CvObserver *o,uint64_t now,uint64_t deadline){
 if(!CvObserverHealthy(o)||now<o->submitted_clock||deadline<=now||deadline-now>12500||o->submitted_deadline>now||o->submitted_epoch==UINT64_MAX)return 0;
 o->submitted_clock=now;o->submitted_deadline=deadline;o->submitted_epoch++;return 1;
}
void CvObserverSubmittedEnd(CvObserver *o){if(o){o->submitted_deadline=0;for(unsigned i=0;i<PROGRAMS;i++)CvSubmittedEnd(&o->programs[i].submitted);}}
int CvObserverSubmittedRead(CvObserver *o,uint64_t thread,uint64_t now,CvSubmittedSnapshot *out){
 if(!out)return 0;memset(out,0,sizeof(*out));if(!CvObserverHealthy(o)||now<o->submitted_clock)return 0;
 o->submitted_clock=now;if(!o->submitted_deadline||now>=o->submitted_deadline){CvObserverSubmittedEnd(o);return 0;}
 Context *c=current(o,thread);Program *p=active(o,c);
 if(!c||!submitted_reviewed(o,p)||p->submitted_epoch!=o->submitted_epoch||p->submitted.key.context_generation!=c->generation)return 0;
 CvSubmittedKey key=submitted_key(c,p);return CvSubmittedRead(&p->submitted,&key,now,out);
}
#endif
/* Camera identity depends on clip X/Y/W, not near/far encoding in clip Z.
   Equality remains exact; this grants no depth/reset or draw permission. */
static int camera_rows_equal(const float a[16],const float b[16]){
#ifdef CV_RELEASE_VIEWMODEL
 for(unsigned i=0;i<16;i++)if(!isfinite(a[i])||!isfinite(b[i])||(i%4!=2&&a[i]!=b[i]))return 0;return 1;
#else
 return !memcmp(a,b,16*sizeof(float));
#endif
}
static int scene_color_complete(const Context *c){
#ifdef CV_RELEASE_VIEWMODEL
 return c->color[0]==1&&c->color[1]==1&&c->color[2]==1&&(c->color[3]==0||c->color[3]==1);
#else
 return c->color[0]==1&&c->color[1]==1&&c->color[2]==1&&c->color[3]==1;
#endif
}
static int catalog_role_valid(unsigned role){unsigned base=role&CV_ROLE_BASE_MASK;return !(role&~(CV_ROLE_BASE_MASK|CV_ROLE_PASS_CAPS))&&base>=CV_WEAPON&&base<=CV_HUD&&(!(role&CV_ROLE_PASS_CAPS)||(base==CV_WEAPON||base==CV_ARMS));}
#ifdef CV_RELEASE_VIEWMODEL
/* A world-camera observation is metadata, not depth ownership. Some maps draw
   color-only UI/particles between opaque world geometry and the full depth
   reset; an unsupported intermediate program must not manufacture a camera or
   erase an already observed opaque one. Retain one fresh same-target/viewport
   opaque reference, independent of resolution-dependent vertical lens, then
   still require the full actual reset and normal foreground camera relation.
   No offscreen camera transfer, viewport scaling or prior-frame permission. */
static void opaque_camera_record(Context *c,Program *p,uint64_t sequence){
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 if(!c||c->reset_sequence||!matrix_recordable(p)||!p->interface_known||p->interface_bad||p->location_mask!=15||p->matrix_mask!=15||(c->known&needed)!=needed||c->framebuffer||c->depth_test!=1||c->depth_write!=1||(c->depth_function!=0x201&&c->depth_function!=CV_GL_LEQUAL)||!full_scissor(c)||c->viewport[2]<1||c->viewport[3]<1||!scene_color_complete(c))return;
 double focal[2],center[3];if(!CriesViewmodelInspectCamera(p->matrix,focal,center))return;
 if(c->opaque_sequence&&!CriesViewmodelForegroundRelation(c->opaque_camera,p->matrix,NULL))return;
 memcpy(c->opaque_camera,p->matrix,sizeof(c->opaque_camera));memcpy(c->opaque_viewport,c->viewport,sizeof(c->opaque_viewport));c->opaque_sequence=sequence;c->opaque_tick=GetTickCount64();c->opaque_valid=1;
}
static void opaque_camera_recover(CvObserver *o,Context *c){
 if(!c||!c->opaque_valid||c->framebuffer||memcmp(c->viewport,c->opaque_viewport,sizeof(c->viewport)))return;uint64_t now=GetTickCount64();if(now<c->opaque_tick||now-c->opaque_tick>100){c->opaque_valid=0;return;}
 if(c->scene_sequence!=c->opaque_sequence)o->camera_recoveries++;memcpy(c->scene,c->opaque_camera,sizeof(c->scene));c->scene_sequence=c->opaque_sequence;
}
static void opaque_camera_contradiction(Context *c,Program *p){
 if(!c||!c->opaque_valid)return;
 if(!matrix_recordable(p)||!p->interface_known||p->interface_bad||p->location_mask!=15||p->matrix_mask!=15){if(!(c->known&(1u<<CV_STATE_DEPTH_WRITE))||c->depth_write!=0)c->opaque_valid=0;return;}
 double focal[2],center[3];
 /* Preserve an absent/affine UI matrix, never a contradictory observed
    perspective camera. An opaque new world draw can independently recapture
    its own current camera afterward; a depth-masked draw cannot. */
 if(CriesViewmodelInspectCamera(p->matrix,focal,center)){if(!camera_rows_equal(p->matrix,c->opaque_camera))c->opaque_valid=0;return;}
 const float *m=p->matrix;int finite=1;for(unsigned i=0;i<16;i++)if(!isfinite(m[i]))finite=0;
 double determinant=(double)m[0]*(m[5]*(double)m[10]-m[9]*(double)m[6])-(double)m[4]*(m[1]*(double)m[10]-m[9]*(double)m[2])+(double)m[8]*(m[1]*(double)m[6]-m[5]*(double)m[2]);
 if(!finite||m[3]!=0||m[7]!=0||m[11]!=0||m[15]!=1||!isfinite(determinant)||fabs(determinant)<=1e-12)c->opaque_valid=0;
}
#else
#define opaque_camera_record(c,p,sequence) ((void)0)
#define opaque_camera_recover(o,c) ((void)0)
#define opaque_camera_contradiction(c,p) ((void)0)
#endif
static const char *matrix_name(CvObserver *o,Program *p){return p->match>=0?o->catalog[p->match].matrix_name:"hlslcc_mtx4x4unity_MatrixVP";}
int CvObserverHash(const void *bytes,size_t length,unsigned char digest[32]){
 if((!bytes&&length)||!digest||length>1024*1024)return 0;
 BCRYPT_ALG_HANDLE algorithm=NULL;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return 0;
 NTSTATUS status=BCryptHash(algorithm,NULL,0,(PUCHAR)bytes,(ULONG)length,digest,32);
 BCryptCloseAlgorithmProvider(algorithm,0);return status>=0;
}
CvObserver *CvObserverCreate(const CvObservedCatalog *entries,size_t count){
 if(count>CATALOG||(!entries&&count))return NULL;
 CvObserver *o=calloc(1,sizeof(*o));if(!o)return NULL;o->count=count;
 for(size_t i=0;i<count;i++){
  if(!entries[i].matrix_name||strlen(entries[i].matrix_name)>=NAME-4||
     !catalog_role_valid(entries[i].role)||entries[i].transform_accepted>1){free(o);return NULL;}
  for(size_t j=0;j<i;j++)if(!memcmp(entries[i].vertex,entries[j].vertex,32)&&!memcmp(entries[i].fragment,entries[j].fragment,32)){free(o);return NULL;}
  memcpy(o->catalog[i].vertex,entries[i].vertex,32);memcpy(o->catalog[i].fragment,entries[i].fragment,32);
  strcpy(o->catalog[i].matrix_name,entries[i].matrix_name);o->catalog[i].role=entries[i].role;o->catalog[i].accepted=entries[i].transform_accepted;
 }return o;
}
void CvObserverDestroy(CvObserver *o){free(o);}
void CvObserverLoss(CvObserver *o){loss(o,1);}
int CvObserverHealthy(const CvObserver *o){return o&&!o->lost;}
unsigned CvObserverCurrentRole(CvObserver *o,uint64_t thread){Context *c=current(o,thread);Program *p=active(o,c);return p&&p->confirmed&&p->match>=0?(o->catalog[p->match].role&CV_ROLE_BASE_MASK):0;}
int CvObserverReplaceCatalog(CvObserver *o,const CvObservedCatalog *entries,size_t count){
 if(!CvObserverHealthy(o)||!entries||count<2||count>CATALOG)return 0;
 for(size_t i=0;i<count;i++){unsigned role=entries[i].role&CV_ROLE_BASE_MASK;if(entries[i].transform_accepted||!catalog_role_valid(entries[i].role)||(role!=CV_WEAPON&&role!=CV_ARMS)||!entries[i].matrix_name||strcmp(entries[i].matrix_name,"hlslcc_mtx4x4unity_MatrixVP"))return 0;for(size_t j=0;j<i;j++)if(!memcmp(entries[i].vertex,entries[j].vertex,32)&&!memcmp(entries[i].fragment,entries[j].fragment,32))return 0;}
 for(size_t i=0;i<count;i++){memcpy(o->catalog[i].vertex,entries[i].vertex,32);memcpy(o->catalog[i].fragment,entries[i].fragment,32);strcpy(o->catalog[i].matrix_name,entries[i].matrix_name);o->catalog[i].role=entries[i].role;o->catalog[i].accepted=0;}o->count=count;
 for(unsigned i=0;i<PROGRAMS;i++){Program *p=&o->programs[i];if(!p->handle)continue;p->pending_match=p->match=-1;p->confirmed=0;if(p->linked_sources)for(size_t j=0;j<count;j++)if(!memcmp(p->linked_vertex,o->catalog[j].vertex,32)&&!memcmp(p->linked_fragment,o->catalog[j].fragment,32)){p->pending_match=(int)j;if(p->link_status==1){p->match=(int)j;p->confirmed=1;}break;}}
 for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle)phase(&o->contexts[i]);return 1;
}
int CvObserverMatrixState(CvObserver *o,uint64_t thread){Program *p=active(o,current(o,thread));if(!matrix_recordable(p)||p->interface_bad)return -1;return p->interface_known&&p->location_mask==15&&p->matrix_mask==15?1:0;}
int CvObserveMatrixReadback(CvObserver *o,uint64_t thread,const CvExecutableIdentity *expected,const int locations[4],const float matrix[16]){
 if(!expected||!locations||!matrix)return 0;CvExecutableIdentity actual;if(!CvObserverExecutableIdentity(o,thread,0,&actual,sizeof(actual))||memcmp(&actual,expected,sizeof(actual)))return 0;
 for(unsigned i=0;i<16;i++)if(!isfinite(matrix[i]))return 0;for(unsigned i=0;i<4;i++){if(locations[i]<0)return 0;for(unsigned j=0;j<i;j++)if(locations[j]==locations[i])return 0;}
 Program *p=active(o,current(o,thread));if(!p||p->interface_bad)return 0;const char *base=matrix_name(o,p);CvMatrixInterface(o,thread,p->handle,base,CV_GL_FLOAT_VEC4,4);
 for(unsigned i=0;i<4;i++){char name[NAME];snprintf(name,sizeof(name),"%s[%u]",base,i);CvUniformLocation(o,thread,p->handle,name,locations[i]);}
 if(p->interface_bad||p->location_mask!=15)return 0;memcpy(p->matrix,matrix,sizeof(p->matrix));p->matrix_mask=15;tick(o);return 1;
}
uint64_t CvObserverContextGroup(const CvObserver *o,uint64_t handle){if(o&&handle)for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle==handle)return o->contexts[i].group;return 0;}
int CvObserverProgramIdentity(CvObserver *o,uint64_t thread,uint32_t handle,CvProgramIdentity *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));
 Context *c=current(o,thread);Program *p=handle?program(o,c,handle):active(o,c);if(!c||!p)return 0;
 *out=(CvProgramIdentity){c->group,c->generation,p->generation,p->link,p->handle,(uint32_t)p->pending_delete};return 1;
}
int CvObserverExecutableIdentity(CvObserver *o,uint64_t thread,uint32_t handle,CvExecutableIdentity *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));
 Context *c=current(o,thread);Program *p=handle?program(o,c,handle):active(o,c);
 if(!p||p->link_status!=1||!p->link||!p->linked_sources||!CvObserverProgramIdentity(o,thread,p->handle,&out->identity,sizeof(out->identity)))return 0;
 memcpy(out->vertex,p->linked_vertex,32);memcpy(out->fragment,p->linked_fragment,32);return 1;
}
int CvObserverFramebuffer(CvObserver *o,uint64_t thread,uint32_t *framebuffer){Context *c=current(o,thread);if(!framebuffer||!c||!CvObserverHealthy(o))return 0;
 /* An observed fresh context starts with DRAW_FRAMEBUFFER_BINDING=0. Creation
    initializes this field; requiring a redundant BindFramebuffer(0) falsely
    treats its default-target draws as unknown writes. Do NOT set the general
    known-state bit here: FOV/reset admission remains independently strict. */
 *framebuffer=c->framebuffer;return 1;}
int CvObserverCurrentContext(CvObserver *o,uint64_t thread,CvContextIdentity *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));Context *c=current(o,thread);if(!c||!CvObserverHealthy(o))return 0;
 *out=(CvContextIdentity){c->handle,c->generation,c->group};return 1;
}
int CvObserverDiagnosticProgram(CvObserver *o,uint64_t thread,CvProgramDiagnostic *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));Context *c=current(o,thread);Program *p=active(o,c);if(!c||!p||!CvObserverHealthy(o))return 0;
 if(!CvObserverProgramIdentity(o,thread,0,&out->executable.identity,sizeof(out->executable.identity)))return 0;
 if(p->link_status==1)out->flags|=1;if(p->linked_sources){out->flags|=2;memcpy(out->executable.vertex,p->linked_vertex,32);memcpy(out->executable.fragment,p->linked_fragment,32);}
 CvFacts *f=&out->facts;f->context_generation=c->generation;f->program_generation=p->generation;f->link_generation=p->link;f->scene_sequence=c->scene_sequence;f->reset_sequence=c->reset_sequence;f->draw_sequence=o->sequence;
 out->raw_known=c->known;out->depth_test=c->depth_test;out->depth_function=c->depth_function;out->depth_write=c->depth_write;memcpy(out->color,c->color,sizeof(out->color));out->scissor=c->scissor;
 f->scene_framebuffer=f->current_framebuffer=c->framebuffer;memcpy(f->current_viewport,c->viewport,sizeof(c->viewport));memcpy(f->scene_viewport,c->viewport,sizeof(c->viewport));
 if(p->matrix_mask==15&&!p->interface_bad){out->flags|=4;memcpy(f->candidate_vp,p->matrix,sizeof(f->candidate_vp));}if(c->reset_sequence)out->flags|=8;
 if(p->interface_known&&p->location_mask==15&&!p->interface_bad)out->flags|=32;if(c->scene_sequence){out->flags|=64;memcpy(f->scene_vp,c->scene,sizeof(f->scene_vp));}
 const unsigned required=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 if((c->known&required)==required&&!c->framebuffer&&c->depth_test==1&&c->depth_function==CV_GL_LEQUAL&&c->depth_write==1&&full_scissor(c)&&c->color[0]==1&&c->color[1]==1&&c->color[2]==1&&c->color[3]==1)out->flags|=16;
 /* facts.role and verified_flags intentionally remain ZERO, even if all raw
    observations happen to look like a first-person camera. */
 return 1;
}
void CvContextCreate(CvObserver *o,uint64_t handle,uint64_t share){
 if(!tick(o)||!handle)return;
 if(context_handle(o,handle)){loss(o,3);return;}
 Context *parent=share?context_handle(o,share):NULL;if(share&&!parent){loss(o,4);return;}
 for(unsigned i=0;i<CONTEXTS;i++)if(!o->contexts[i].handle){Context *c=&o->contexts[i];memset(c,0,sizeof(*c));c->handle=handle;c->generation=++o->serial;c->group=parent?parent->group:++o->serial;c->active=-1;if(parent)group_phase(o,c->group);return;}
 loss(o,5);
}
void CvContextShare(CvObserver *o,uint64_t first,uint64_t second,int success){
 if(!tick(o)||!success)return;
 Context *a=context_handle(o,first),*b=context_handle(o,second);
 if(!a||!b){loss(o,6);return;}
 if(a->group==b->group)return;
 uint64_t ga=a->group,gb=b->group;int populated_a=0,populated_b=0;
 for(unsigned i=0;i<SHADERS;i++){Shader *s=&o->shaders[i];if(s->handle){if(s->group==ga)populated_a=1;if(s->group==gb)populated_b=1;}}
 for(unsigned i=0;i<PROGRAMS;i++){Program *p=&o->programs[i];if(p->handle){if(p->group==ga)populated_a=1;if(p->group==gb)populated_b=1;}}
 /* Ambiguous populated/populated merges never invent object equivalence. */
 if(populated_a&&populated_b){loss(o,7);return;}
 group_phase(o,ga);group_phase(o,gb);
 uint64_t keep=populated_b?gb:ga,old=populated_b?ga:gb;
 for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle&&o->contexts[i].group==old)o->contexts[i].group=keep;
}
void CvContextLegacyCreation(CvObserver *o,uint64_t handle){Context *c=context_handle(o,handle);if(tick(o)&&c)c->legacy_creation=1;}
int CvObserverLegacyContext(CvObserver *o,uint64_t thread,uint64_t generation){Context *c=current(o,thread);return c&&c->generation==generation&&c->legacy_creation==1;}
void CvContextDelete(CvObserver *o,uint64_t handle,int success){
 if(!tick(o)||!success)return;Context *c=context_handle(o,handle);if(!c)return;
 uint64_t group=c->group;Program *previous=active(o,c);group_phase(o,group);
 for(unsigned i=0;i<THREADS;i++)if(o->threads[i].context==(int)(c-o->contexts)){o->threads[i].id=0;o->threads[i].context=-1;}
 memset(c,0,sizeof(*c));
 program_release(o,previous);
 for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle&&o->contexts[i].group==group)return;
 /* Successful deletion of the last context retires the entire share group.
    Do not retain dead object slots until unrelated future groups overflow. */
 for(unsigned i=0;i<PROGRAMS;i++)if(o->programs[i].handle&&o->programs[i].group==group)memset(&o->programs[i],0,sizeof(o->programs[i]));
 for(unsigned i=0;i<SHADERS;i++)if(o->shaders[i].handle&&o->shaders[i].group==group)memset(&o->shaders[i],0,sizeof(o->shaders[i]));
}
void CvMakeCurrent(CvObserver *o,uint64_t thread,uint64_t handle,int success){
 if(!tick(o)||!thread)return;Thread *t=NULL;
 for(unsigned i=0;i<THREADS;i++)if(o->threads[i].id==thread){t=&o->threads[i];break;}
 if(!t)for(unsigned i=0;i<THREADS;i++)if(!o->threads[i].id){t=&o->threads[i];t->id=thread;t->context=-1;break;}
 if(!t){loss(o,8);return;}
 if(t->context>=0){Context *old=&o->contexts[t->context];if(old->owner==thread)old->owner=0;phase(old);}t->context=-1;
 if(!success||!handle){if(success&&!handle)t->id=0;return;}
 Context *c=context_handle(o,handle);if(!c){loss(o,9);return;}
 if(c->owner&&c->owner!=thread){loss(o,10);return;}c->owner=thread;t->context=(int)(c-o->contexts);phase(c);
}
void CvFrameBoundary(CvObserver *o,uint64_t thread){if(tick(o)){Context *c=current(o,thread);phase(c);
#ifdef CV_RELEASE_VIEWMODEL
 if(c)c->opaque_valid=0;
#endif
}}
void CvPresentation(CvObserver *o,uint64_t thread,unsigned mode){if(!tick(o))return;Context *c=current(o,thread);if(c){if(c->mode!=mode)phase(c);c->mode=mode;}}
void CvShaderCreate(CvObserver *o,uint64_t thread,uint32_t handle,unsigned kind){
 if(!tick(o))return;Context *c=current(o,thread);if(!c||!handle)return;if(shader(o,c,handle)){loss(o,11);return;}
 for(unsigned i=0;i<SHADERS;i++)if(!o->shaders[i].handle){Shader *s=&o->shaders[i];memset(s,0,sizeof(*s));s->handle=handle;s->kind=kind;s->generation=++o->serial;s->group=c->group;return;}loss(o,12);
}
void CvShaderSource(CvObserver *o,uint64_t thread,uint32_t handle,const void *bytes,size_t length){if(!tick(o))return;Shader *s=shader(o,current(o,thread),handle);if(s)s->source_known=CvObserverHash(bytes,length,s->source);}
void CvShaderCompile(CvObserver *o,uint64_t thread,uint32_t handle){if(!tick(o))return;Shader *s=shader(o,current(o,thread),handle);if(s){s->compile_known=0;s->compile_pending=s->source_known?1:-1;if(s->source_known)memcpy(s->compiled,s->source,32);}}
void CvShaderCompileResult(CvObserver *o,uint64_t thread,uint32_t handle,int success){if(!tick(o))return;Shader *s=shader(o,current(o,thread),handle);if(s){if(s->compile_pending){s->compile_known=success&&s->compile_pending==1;s->compile_pending=0;}else if(!success)s->compile_known=0;}}
void CvShaderDelete(CvObserver *o,uint64_t thread,uint32_t handle){if(!tick(o))return;Shader *s=shader(o,current(o,thread),handle);if(s){s->pending_delete=1;shader_release(s);}}
void CvProgramCreate(CvObserver *o,uint64_t thread,uint32_t handle){
 if(!tick(o))return;Context *c=current(o,thread);if(!c||!handle)return;if(program(o,c,handle)){loss(o,13);return;}
 for(unsigned i=0;i<PROGRAMS;i++)if(!o->programs[i].handle){Program *p=&o->programs[i];memset(p,0,sizeof(*p));p->handle=handle;p->generation=++o->serial;p->group=c->group;p->match=p->pending_match=-1;return;}loss(o,14);
}
void CvProgramAttach(CvObserver *o,uint64_t thread,uint32_t handle,uint32_t shader_handle,int attach){
 if(!tick(o))return;Context *c=current(o,thread);Program *p=program(o,c,handle);Shader *s=shader(o,c,shader_handle);if(!p)return;
 if(!s){invalidate_program(p);loss(o,15);return;}int index=(int)(s-o->shaders);
 for(int i=0;i<p->attached_count;i++)if(p->attached[i]==index){if(!attach){for(int j=i+1;j<p->attached_count;j++)p->attached[j-1]=p->attached[j];p->attached_count--;s->attachments--;shader_release(s);}return;}
 if(!attach)return;if(p->attached_count==8){invalidate_program(p);loss(o,16);return;}p->attached[p->attached_count++]=index;s->attachments++;
}
void CvProgramLink(CvObserver *o,uint64_t thread,uint32_t handle){
 if(!tick(o))return;Context *c=current(o,thread);Program *p=program(o,c,handle);if(!p)return;invalidate_program(p);p->link=++o->serial;p->pending_match=-1;p->link_status=0;group_phase(o,c->group);
 Shader *vs=NULL,*fs=NULL;if(p->attached_count!=2)return;
 for(int i=0;i<2;i++){Shader *s=&o->shaders[p->attached[i]];if(!s->compile_known)return;if(s->kind==CV_GL_VERTEX&&!vs)vs=s;else if(s->kind==CV_GL_FRAGMENT&&!fs)fs=s;else return;}
 if(vs&&fs){memcpy(p->linked_vertex,vs->compiled,32);memcpy(p->linked_fragment,fs->compiled,32);p->linked_sources=1;for(size_t i=0;i<o->count;i++)if(!memcmp(o->catalog[i].vertex,vs->compiled,32)&&!memcmp(o->catalog[i].fragment,fs->compiled,32)){p->pending_match=(int)i;return;}}
}
void CvProgramLinkResult(CvObserver *o,uint64_t thread,uint32_t handle,int success){if(!tick(o))return;Program *p=program(o,current(o,thread),handle);if(p){if(!success)p->link_status=-1;else if(p->link_status==0)p->link_status=1;p->confirmed=p->link_status==1&&p->link&&p->pending_match>=0;p->match=p->confirmed?p->pending_match:-1;}}
void CvProgramInvalidate(CvObserver *o,uint64_t thread,uint32_t handle){if(!tick(o))return;Context *c=current(o,thread);invalidate_program(program(o,c,handle));if(c)group_phase(o,c->group);}
void CvProgramDelete(CvObserver *o,uint64_t thread,uint32_t handle){
 if(!tick(o))return;Context *c=current(o,thread);Program *p=program(o,c,handle);if(!p)return;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedInvalidate(&p->submitted);
#endif
 p->pending_delete=1;program_release(o,p);
}
void CvProgramUse(CvObserver *o,uint64_t thread,uint32_t handle){if(!tick(o))return;Context *c=current(o,thread);if(c){Program *previous=active(o,c),*p=program(o,c,handle);if(handle&&!p){loss(o,17);return;}c->active=p?(int)(p-o->programs):-1;program_release(o,previous);}}
void CvMatrixInterface(CvObserver *o,uint64_t thread,uint32_t handle,const char *name,unsigned type,int size){
 if(!tick(o))return;Program *p=program(o,current(o,thread),handle);if(!matrix_recordable(p)||!name)return;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedTransform *submitted=submitted_prepare(o,current(o,thread),p);if(submitted){CvSubmittedKey key=submitted_key(current(o,thread),p);CvSubmittedInterface(submitted,&key,o->sequence,GetTickCount64(),name,type,size);}
#endif
 const char *base=matrix_name(o,p);char element[NAME];snprintf(element,sizeof(element),"%s[0]",base);
 if(strcmp(name,base)&&strcmp(name,element))return;
 if(type!=CV_GL_FLOAT_VEC4||size!=4){p->interface_bad=1;p->matrix_mask=0;return;}p->interface_known=1;
}
void CvUniformLocation(CvObserver *o,uint64_t thread,uint32_t handle,const char *name,int location){
 if(!tick(o))return;Program *p=program(o,current(o,thread),handle);if(!matrix_recordable(p)||!name||location<0)return;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedTransform *submitted=submitted_prepare(o,current(o,thread),p);if(submitted){CvSubmittedKey key=submitted_key(current(o,thread),p);CvSubmittedLocation(submitted,&key,o->sequence,GetTickCount64(),name,location);}
#endif
 const char *base=matrix_name(o,p);int column=-1;if(!strcmp(name,base))column=0;
 for(unsigned i=0;i<4;i++){char element[NAME];snprintf(element,sizeof(element),"%s[%u]",base,i);if(!strcmp(name,element))column=(int)i;}
 if(column<0){for(unsigned i=0;i<4;i++)if((p->location_mask&(1<<i))&&p->locations[i]==location)p->interface_bad=1;
  for(int i=0;i<p->other_count;i++)if(p->other_locations[i]==location)return;
  if(p->other_count==32){p->interface_bad=1;return;}p->other_locations[p->other_count++]=location;return;
 }
 for(int i=0;i<p->other_count;i++)if(p->other_locations[i]==location)p->interface_bad=1;
 if((p->location_mask&(1<<column))&&p->locations[column]!=location)p->interface_bad=1;
 for(unsigned i=0;i<4;i++)if((int)i!=column&&(p->location_mask&(1<<i))&&p->locations[i]==location)p->interface_bad=1;
 p->locations[column]=location;p->location_mask|=1<<column;
}
void CvUniform4(CvObserver *o,uint64_t thread,int location,int count,const float *values){
 if(!tick(o)||location<0)return;Program *p=active(o,current(o,thread));if(!matrix_recordable(p))return;int column=-1;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 CvSubmittedTransform *submitted=submitted_prepare(o,current(o,thread),p);if(submitted){CvSubmittedKey key=submitted_key(current(o,thread),p);CvSubmittedUniform4(submitted,&key,o->sequence,GetTickCount64(),location,count,values);}
#endif
 for(unsigned i=0;i<4;i++)if((p->location_mask&(1<<i))&&p->locations[i]==location)column=(int)i;
 /* A setter of a DIFFERENT uniform cannot legally run into another uniform's
    array. Once all four VP locations are known, unrelated uniforms don't erase
    valid VP history. Unknown/partial VP locations still fail closed. */
 if(column<0&&p->location_mask==15)return;
 if(column<0||count<1||count>4||column+count>4||!values||p->interface_bad){p->matrix_mask=0;return;}
 for(int i=0;i<count*4;i++)if(!isfinite(values[i])){
  p->matrix_mask=0;
#ifdef CV_RELEASE_VIEWMODEL
  /* Explicit nonfinite VP input contradicts a camera; unlike an absent
     interface on a color-only draw, it must not retain a previous reference. */
  Context *c=current(o,thread);if(c){c->opaque_valid=0;phase(c);}
#endif
  return;
 }
 for(int i=0;i<count;i++){memcpy(p->matrix+(column+i)*4,values+i*4,4*sizeof(float));p->matrix_mask|=1<<(column+i);}
}
void CvObserveState(CvObserver *o,uint64_t thread,unsigned property,int a,int b,int cvalue,int d,double scalar){
 if(!tick(o))return;Context *c=current(o,thread);if(!c)return;
 switch(property){
 case CV_STATE_FRAMEBUFFER:if((c->known&(1u<<property))&&c->framebuffer!=a)phase(c);c->framebuffer=a;break;
 case CV_STATE_VIEWPORT:if((c->known&(1u<<property))&&(c->viewport[0]!=a||c->viewport[1]!=b||c->viewport[2]!=cvalue||c->viewport[3]!=d))phase(c);c->viewport[0]=a;c->viewport[1]=b;c->viewport[2]=cvalue;c->viewport[3]=d;break;
 case CV_STATE_DEPTH_TEST:c->depth_test=a;break;
 case CV_STATE_DEPTH_FUNCTION:c->depth_function=a;break;
 case CV_STATE_DEPTH_WRITE:c->depth_write=a;break;
 case CV_STATE_COLOR_WRITE:c->color[0]=a;c->color[1]=b;c->color[2]=cvalue;c->color[3]=d;break;
 case CV_STATE_SCISSOR_TEST:c->scissor=a;if(a!=0&&!full_scissor(c))c->reset_sequence=c->pending_clear=0;break;
 case CV_STATE_SCISSOR_BOX:c->scissor_box[0]=a;c->scissor_box[1]=b;c->scissor_box[2]=cvalue;c->scissor_box[3]=d;c->known|=1u<<property;if(c->scissor&&!full_scissor(c))c->reset_sequence=c->pending_clear=0;break;
 case CV_STATE_CLEAR_DEPTH:c->clear_depth=scalar;break;
 default:loss(o,18);return;
 }c->known|=1u<<property;
}
void CvClear(CvObserver *o,uint64_t thread,unsigned mask){
 if(!tick(o))return;Context *c=current(o,thread);if(!c)return;
#ifdef CV_RELEASE_VIEWMODEL
 if(mask&0x4000u)c->opaque_valid=0;
#endif
 opaque_camera_recover(o,c);
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_SCISSOR_TEST)|(1u<<CV_STATE_CLEAR_DEPTH);
 c->reset_sequence=c->pending_clear=0;
 if((mask&CV_GL_DEPTH_BUFFER_BIT)&&c->scene_sequence&&(c->known&needed)==needed&&c->framebuffer==0&&c->viewport[2]>0&&c->viewport[3]>0&&c->depth_write==1&&full_scissor(c)&&c->clear_depth==1){c->pending_clear=o->sequence;return;}
 phase(c);
}
void CvDepthReadback(CvObserver *o,uint64_t thread,int x,int y,int width,int height,const float *depth,size_t count){
 if(!tick(o))return;Context *c=current(o,thread);if(!c)return;
 if(!c->pending_clear||!depth||width<1||height<1||x!=c->viewport[0]||y!=c->viewport[1]||width!=c->viewport[2]||height!=c->viewport[3]||(uint64_t)width*(uint64_t)height!=count||count>16u*1024u*1024u){phase(c);return;}
 for(size_t i=0;i<count;i++)if(depth[i]!=1.f){phase(c);return;}
 c->reset_sequence=c->pending_clear;c->pending_clear=0;
#ifdef CV_RELEASE_VIEWMODEL
 c->opaque_valid=0;
#endif
}
void CvDepthResetDrawReadback(CvObserver *o,uint64_t thread,int x,int y,int width,int height,const float *depth,size_t count){
 if(!tick(o))return;Context *c=current(o,thread);if(!c)return;
 opaque_camera_recover(o,c);
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 c->reset_sequence=c->pending_clear=0;
 if(!c->scene_sequence||(c->known&needed)!=needed||c->framebuffer!=0||c->depth_test!=1||c->depth_function!=0x207||c->depth_write!=1||
    c->color[0]!=0||c->color[1]!=0||c->color[2]!=0||c->color[3]!=0||!full_scissor(c)||!depth||width<1||height<1||
    x!=c->viewport[0]||y!=c->viewport[1]||width!=c->viewport[2]||height!=c->viewport[3]||(uint64_t)width*(uint64_t)height!=count||count>16u*1024u*1024u){phase(c);return;}
 for(size_t i=0;i<count;i++)if(depth[i]!=1.f){phase(c);return;}
 c->reset_sequence=o->sequence;
#ifdef CV_RELEASE_VIEWMODEL
 c->opaque_valid=0;
#endif
}
int CvDepthResetCachedDraw(CvObserver *o,uint64_t thread,CvResetCache *cache,const CvResetPacket *packet,const CvResetScope *scope){
 if(!tick(o))return 0;Context *c=current(o,thread);if(!c)return 0;CvExecutableIdentity actual;
 opaque_camera_recover(o,c);
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 c->reset_sequence=c->pending_clear=0;
 o->reset_failure=1;
 if(!packet||!scope||!scope->executable||!c->scene_sequence||(c->known&needed)!=needed){
  o->reset_failure=1u|(!c->scene_sequence?0x10u:0)|((needed&~c->known)<<5)|(c->last_scene_refusal<<16);phase(c);return 0;
 }
 o->reset_failure=2;
 if(
    scope->context!=c->handle||scope->conditional_inactive!=1||scope->binding_generation!=packet->id[CR_BINDING_GENERATION]||
    !CvObserverExecutableIdentity(o,thread,0,&actual,sizeof(actual))||
    actual.identity.context_generation!=packet->id[CR_CONTEXT_GENERATION]||actual.identity.share_group!=packet->id[CR_GROUP]||
    actual.identity.program_generation!=packet->id[CR_PROGRAM_GENERATION]||actual.identity.link_generation!=packet->id[CR_LINK_GENERATION]||
    actual.identity.program!=(uint32_t)packet->state[CR_PROGRAM]||c->handle!=packet->id[CR_CONTEXT]||
    memcmp(actual.vertex,packet->vertex,32)||memcmp(actual.fragment,packet->fragment,32)||
    memcmp(&actual,scope->executable,sizeof(actual))||!scope->program_read||scope->program_read->mode!=CV_GATE_READ||
    !scope->geometry_read||scope->geometry_read->mode!=CV_GATE_READ||scope->geometry_read->gate==scope->program_read->gate||
    !CvProgramGateMatches(scope->program_read,actual.identity.share_group,actual.identity.program_generation,actual.identity.link_generation)||
    !CvProgramGateMatches(scope->geometry_read,actual.identity.share_group,scope->geometry_generation,scope->geometry_epoch)){phase(c);return 0;}
 o->reset_failure=3;
 if(c->framebuffer!=packet->state[CR_DRAW_FBO]||memcmp(c->viewport,&packet->state[CR_VX],sizeof(c->viewport))||
    c->depth_test!=packet->state[CR_DEPTH_TEST]||c->depth_function!=packet->state[CR_DEPTH_FUNC]||c->depth_write!=packet->state[CR_DEPTH_WRITE]||
    memcmp(c->color,&packet->state[CR_COLOR_R],sizeof(c->color))||c->scissor!=packet->state[CR_SCISSOR]||
    (c->scissor&&(c->known&(1u<<CV_STATE_SCISSOR_BOX))&&memcmp(c->scissor_box,&packet->state[CR_SX],sizeof(c->scissor_box)))){phase(c);return 0;}
 o->reset_failure=4;if(!CvResetCacheHit(cache,packet)){phase(c);return 0;}
 /* A context may use its driver-default scissor box without any setter.
    The fresh calibrated packet is bound to this exact executable/context,
    read scopes and ordered original draw. Supplement ONLY an unknown box;
    observed contradictions above still refuse, and cache hits prove coverage. */
 if(c->scissor&&!(c->known&(1u<<CV_STATE_SCISSOR_BOX))){memcpy(c->scissor_box,&packet->state[CR_SX],sizeof(c->scissor_box));c->known|=1u<<CV_STATE_SCISSOR_BOX;}
 o->reset_failure=0;
#ifdef CV_RELEASE_VIEWMODEL
 c->opaque_valid=0;
#endif
 c->reset_sequence=o->sequence;return 1;
}
static unsigned effect_reasons(Context *c,Program *p,double metrics[4]){
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 for(unsigned i=0;i<4;i++)metrics[i]=NAN;unsigned bad=0;
 if(!matrix_recordable(p))bad|=1;
 if(!p||!p->interface_known||p->interface_bad)bad|=2;
 if(!p||p->location_mask!=15||p->matrix_mask!=15)bad|=4;
 if((c->known&needed)!=needed)bad|=8;if(c->framebuffer)bad|=16;
 if(c->depth_test!=1)bad|=32;if(c->depth_write!=0)bad|=64;
 if(c->depth_function!=0x201&&c->depth_function!=CV_GL_LEQUAL)bad|=128;
 if(!full_scissor(c))bad|=256;if(c->viewport[2]<1||c->viewport[3]<1)bad|=512;
 if(c->color[0]!=1||c->color[1]!=1||c->color[2]!=1||c->color[3]!=1)bad|=1024;
 double af[2],ac[3],bf[2],bc[3];int a=CriesViewmodelInspectCamera(c->scene,af,ac),b=p&&p->matrix_mask==15&&CriesViewmodelInspectCamera(p->matrix,bf,bc);
 if(!a)bad|=2048;if(!b)bad|=4096;
 if(a&&b){metrics[0]=bf[0]/af[0];metrics[1]=bf[1]/af[1];metrics[2]=0;for(unsigned i=0;i<3;i++){double delta=ac[i]-bc[i];metrics[2]+=delta*delta;}if(metrics[2]>1e-6)bad|=8192;}
 /* V14 actual action: a depth-writing foreground material appears before the
    catalog gun/hands. Like their own depth writes, it does not erase the prior
    reset event. Retain ONLY the normal foreground lens+center+rotation with ALL
    other observed state guards satisfied. This program is still NOT modified,
    classified or admitted. World lens, HUD and unrelated cameras still end it. */
 if(bad==64&&c->depth_write==1&&!CriesViewmodelForegroundRelation(c->scene,p->matrix,NULL))bad=0;
 return bad;
}
int CvObserverEffectDiagnostic(CvObserver *o,uint64_t thread,CvFacts *facts,double metrics[4]){
 if(!facts||!metrics)return 0;memset(facts,0,sizeof(*facts));for(unsigned i=0;i<4;i++)metrics[i]=NAN;
 Context *c=current(o,thread);Program *p=active(o,c);if(!c||!c->scene_sequence||!c->reset_sequence)return 0;
 facts->context_generation=c->generation;facts->scene_sequence=c->scene_sequence;facts->reset_sequence=c->reset_sequence;facts->draw_sequence=o->sequence;
 facts->verified_flags=effect_reasons(c,p,metrics);return 1;
}
int CvObserveSceneReference(CvObserver *o,uint64_t thread){
 uint64_t sequence=tick(o);Context *c=current(o,thread);Program *p=active(o,c);if(!sequence||!c)return 0;
 opaque_camera_contradiction(c,p);
 c->last_scene_refusal=0;
 const unsigned needed=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 /* Depth-masked transparent/UI batches can use the EXACT preceding world VP.
    Retain that proven camera before reset; raster state still needs fresh full
    reset proof and eligible weapon state later. An affine UI batch can also
    retain, never supply, a camera. */
 /* Perspective effects can occur AFTER a real reset but BEFORE gun/hands.
    A same-center effect with depth writes OFF cannot undo depth coverage.
    A depth-writing normal foreground material also retains the prior event,
    but requires the stricter normal foreground projection+rotation relation.
    Keep only the existing prefix; do not transform or admit this program.
    Orthographic HUD, depth-writing/unknown state and camera jumps still end it. */
 if(c->scene_sequence&&c->reset_sequence){double metrics[4];if(!effect_reasons(c,p,metrics))return 0;}
 if(c->scene_sequence&&!c->reset_sequence&&!c->pending_clear&&matrix_recordable(p)&&p->interface_known&&!p->interface_bad&&p->location_mask==15&&p->matrix_mask==15&&
    (c->known&((1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)))==((1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT))&&!c->framebuffer&&c->viewport[2]>0&&c->viewport[3]>0){
  if(camera_rows_equal(c->scene,p->matrix))return 0;
  if(p->matrix[3]==0&&p->matrix[7]==0&&p->matrix[11]==0&&p->matrix[15]==1){
  int finite=1;for(unsigned i=0;i<16;i++)if(!isfinite(p->matrix[i]))finite=0;
  const float *m=p->matrix;double determinant=(double)m[0]*(m[5]*(double)m[10]-m[9]*(double)m[6])-(double)m[4]*(m[1]*(double)m[10]-m[9]*(double)m[2])+(double)m[8]*(m[1]*(double)m[6]-m[5]*(double)m[2]);
  if(finite&&isfinite(determinant)&&fabs(determinant)>1e-12)return 0;
  }
 }
 double focal[2],center[3];unsigned why=0;
 if(c->reset_sequence)why=1;else if(!matrix_recordable(p))why=2;
 else if(!p->interface_known)why=3;else if(p->interface_bad)why=4;else if(p->location_mask!=15)why=5;else if(p->matrix_mask!=15)why=6;
 else if((c->known&needed)!=needed)why=7;else if(c->framebuffer)why=8;else if(c->depth_test!=1)why=9;else if(c->depth_write!=1)why=10;
 else if(c->depth_function!=0x201&&c->depth_function!=CV_GL_LEQUAL)why=11;else if(!full_scissor(c))why=12;else if(c->viewport[2]<1||c->viewport[3]<1)why=13;
 else if(!scene_color_complete(c))why=14;else if(!CriesViewmodelInspectCamera(p->matrix,focal,center))why=15;
 if(why){phase(c);c->last_scene_refusal=why|((p?p->handle:0)&0xfffu)<<4;return 0;}
 opaque_camera_record(c,p,sequence);memcpy(c->scene,p->matrix,sizeof(c->scene));c->scene_sequence=sequence;c->pending_clear=0;return 1;
}
unsigned CvObserverSceneRefusal(CvObserver *o,uint64_t thread){Context *c=current(o,thread);return c?c->last_scene_refusal:0;}
static unsigned candidate_failure(int sequence_ok,const Context *c,const Program *p){
 return !sequence_ok?1u:!c?2u:!p?3u:!p->confirmed?4u:p->interface_bad?5u:p->matrix_mask!=15?6u:0u;
}
int CvObserverCandidateDiagnostic(CvObserver *o,uint64_t thread,CvCandidateDiagnostic *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));
 Context *c=current(o,thread);Program *p=active(o,c);
 out->code=candidate_failure(o&&!o->lost&&o->sequence!=UINT64_MAX,c,p);
 if(p){
  out->matrix_mask=(uint32_t)p->matrix_mask;out->location_mask=(uint32_t)p->location_mask;
  out->interface_known=(uint32_t)p->interface_known;out->confirmed=(uint32_t)p->confirmed;
  out->link_status=p->link_status;out->linked_sources=(uint32_t)p->linked_sources;out->interface_bad=(uint32_t)p->interface_bad;
  CvProgramDiagnostic diagnostic;if(CvObserverDiagnosticProgram(o,thread,&diagnostic,sizeof(diagnostic)))out->executable=diagnostic.executable;
 }
 return 1;
}
static int observe_draw(CvObserver *o,uint64_t thread,const CvSettings *settings,float output[16],CvResult *result,CvFacts *facts,int diagnostic_only){
 uint64_t sequence=tick(o);if(!facts||!result||!output||!settings)return 0;
 memset(facts,0,sizeof(*facts));memset(output,0,16*sizeof(float));Context *c=current(o,thread);Program *p=active(o,c);
 if(c)c->pending_clear=0;
 unsigned failure=candidate_failure(sequence!=0,c,p);
 if(failure){
  memset(result,0,sizeof(*result));
  result->reason=failure<=4?CV_BAD_IDENTITY:failure==5?CV_BAD_INTERFACE:CV_BAD_CAMERA;
  phase(c);return 0;
 }
 facts->context_generation=c->generation;facts->program_generation=p->generation;facts->link_generation=p->link;
 facts->draw_sequence=sequence;facts->scene_sequence=c->scene_sequence;facts->reset_sequence=c->reset_sequence;
 facts->role=o->catalog[p->match].role&CV_ROLE_BASE_MASK;memcpy(facts->candidate_vp,p->matrix,sizeof(p->matrix));memcpy(facts->scene_vp,c->scene,sizeof(c->scene));
 facts->current_framebuffer=facts->scene_framebuffer=c->framebuffer;memcpy(facts->current_viewport,c->viewport,sizeof(c->viewport));memcpy(facts->scene_viewport,c->viewport,sizeof(c->viewport));
 if(o->catalog[p->match].accepted)facts->verified_flags|=CV_IDENTITY;
 facts->verified_flags|=CV_CONTEXT;
 if(p->interface_known&&!p->interface_bad&&p->location_mask==15)facts->verified_flags|=CV_VEC4_ARRAY;
 unsigned members=0;for(unsigned i=0;i<CONTEXTS;i++)if(o->contexts[i].handle&&o->contexts[i].group==c->group)members++;
 if(members==1&&c->owner==thread)facts->verified_flags|=CV_EXCLUSIVE_UNIFORM;
 if(c->mode==CV_MODE_GAMEPLAY)facts->verified_flags|=CV_GAMEPLAY;
 if(c->reset_sequence)facts->verified_flags|=CV_FULL_DEPTH_RESET;
 const unsigned draw_known=(1u<<CV_STATE_FRAMEBUFFER)|(1u<<CV_STATE_VIEWPORT)|(1u<<CV_STATE_DEPTH_TEST)|(1u<<CV_STATE_DEPTH_FUNCTION)|(1u<<CV_STATE_DEPTH_WRITE)|(1u<<CV_STATE_COLOR_WRITE)|(1u<<CV_STATE_SCISSOR_TEST);
 int opaque=c->depth_write==1&&(c->depth_function==CV_GL_LEQUAL||((o->catalog[p->match].role&CV_ROLE_ALLOW_DEPTH_LESS)&&c->depth_function==0x201));
 int color=(o->catalog[p->match].role&CV_ROLE_ALLOW_DEPTH_MASKED)&&c->depth_write==0&&(c->depth_function==0x201||c->depth_function==CV_GL_LEQUAL);
 int depth_only=(o->catalog[p->match].role&CV_ROLE_ALLOW_DEPTH_ONLY)&&opaque&&c->color[0]==0&&c->color[1]==0&&c->color[2]==0&&c->color[3]==0;
 int rgba=c->color[0]==1&&c->color[1]==1&&c->color[2]==1&&c->color[3]==1;
 if((c->known&draw_known)==draw_known&&c->depth_test==1&&((rgba&&(opaque||color))||depth_only)&&full_scissor(c)){facts->verified_flags|=CV_DRAW_STATE;if(color&&rgba)facts->verified_flags|=CV_COLOR_ONLY_PASS;if(depth_only)facts->verified_flags|=CV_DEPTH_ONLY_PASS;if(c->depth_function==0x201)facts->verified_flags|=CV_LESS_DEPTH_TEST;}
 int changed=CriesViewmodelPlan(facts,settings,output,result);
 CvSettings neutral={1,0,0,0,0};CvResult diagnostic;float ignored[16];CriesViewmodelPlan(facts,&neutral,ignored,&diagnostic);
 if(!c->reset_sequence){
  /* A camera reference requires the shared native perspective inspection.
     No fabricated verification flags and no future HUD evidence. */
  opaque_camera_contradiction(c,p);double focal[2],center[3];
  if(p->interface_known&&!p->interface_bad&&p->location_mask==15&&CriesViewmodelInspectCamera(p->matrix,focal,center)){opaque_camera_record(c,p,sequence);memcpy(c->scene,p->matrix,sizeof(c->scene));c->scene_sequence=sequence;}
 }else if((diagnostic.reason&(CV_BAD_CAMERA|CV_BAD_INTERFACE|CV_BAD_ROLE|CV_BAD_STATE|(diagnostic_only?0:CV_BAD_IDENTITY)))!=0){phase(c);}
 return changed;
}
int CvObserveDraw(CvObserver *o,uint64_t thread,const CvSettings *settings,float output[16],CvResult *result,CvFacts *facts){return observe_draw(o,thread,settings,output,result,facts,0);}
int CvObserveCandidateFacts(CvObserver *o,uint64_t thread,CvFacts *facts,CvResult *diagnostic){
 if(!facts||!diagnostic)return 0;CvSettings disabled={0};float untouched[16];observe_draw(o,thread,&disabled,untouched,diagnostic,facts,1);
 if(!facts->program_generation)return 0;CvSettings neutral={1,0,0,0,0};CriesViewmodelPlan(facts,&neutral,untouched,diagnostic);return 1;
}
