/* Included only by explicit serial reset-diagnostic builds, after producer
   declarations. Read-only: no uniform upload, binding change or game admission.
   GL getters/ReadPixels execute outside metadata gate. The outer submission
   scope protects relevant shared accesses; pixel-format aliases cannot inspect
   program uniforms/geometry. Internal read permits alone are not that proof. */
#if !defined(CV_SERIAL_HOST_PREVIEW)
#error Reset diagnostic requires serialized relevant submission
#endif
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include "reset_reader.h"
#ifdef CV_CS_KNIFE_RIG_PREVIEW
#include "knife_signature.h"
#endif
#ifdef CV_HOST_VIEWMODEL_APPLICATION
#include "runtime_profile.h"
#endif
#ifdef CV_TRAINING_PREVIEW
#include "training_policy.h"
#include "training_session.h"
#ifdef CV_FOREGROUND_POSE_SAMPLES
#include "pose_sample.h"
#endif
#define RESET_CONTEXTS 16
#else
#define RESET_CONTEXTS 8
#endif
typedef struct {uint32_t abi,enabled,read_only,blocked;uint64_t source_draws,packet_reads,rejected,calibrations,cache_hits,coverage_events,refused_contexts;} ResetReport;
typedef struct {
 uint64_t handle,generation,group,binding;HDC dc,read_dc;int tried,ready;
 CvResetGl gl;CvResetCaps caps;CvResetInterface interface;CvProgramGate *geometry;
} ResetContext;
typedef struct {uint64_t group,generation,link;CvProgramGate *gate;
#ifdef CV_HOST_VIEWMODEL_APPLICATION
 int application_prepared,locations[4];
#endif
} ResetProgram;
typedef struct {
 int source,active;ResetContext *context;CvExecutableIdentity executable;
#ifdef CV_FOREGROUND_BATCH_TRACE
 unsigned diagnostic_mode;int diagnostic_count,diagnostic_indexed;
#ifdef CV_FOREGROUND_POSE_SAMPLES
 CvPoseSample pose_sample;
#endif
#endif
 CvResetInterface interface;CvResetPacket packet;CvResetScope scope;
 CvProgramPermit program,geometry;uint64_t recursive;
#ifdef CV_HOST_VIEWMODEL_APPLICATION
 int application_candidate,application_ready;CvDrawRequest request;CvDrawGl draw_gl;
#ifdef CV_TRAINING_PREVIEW
 int training_qualified,training_applied;uint64_t training_revision;unsigned camera_reason,generic_refusal,apply_reason,draw_restored;CvTrainingCameraMetrics camera_metrics;
#endif
#endif
} ResetDraw;
#ifdef CV_HOST_VIEWMODEL_APPLICATION
static int application_observe(ResetDraw *d);
static void application_prepare(ResetDraw *d);
#ifdef CV_CS_KNIFE_RIG_PREVIEW
static void cs_rig_locations(ResetDraw *d);
#endif
#endif
static ResetContext reset_contexts[RESET_CONTEXTS];static ResetProgram reset_programs[64];
static CvResetCache *reset_cache;static uint64_t reset_binding_serial;
static volatile LONG reset_enabled,reset_blocked;
static volatile LONG64 reset_source_draws,reset_packet_reads,reset_rejected,reset_calibrations,reset_cache_hits,reset_coverage_events,reset_refused_contexts;
static volatile LONG64 reset_scene_references;static volatile LONG reset_reject_stage;
int CvProducerResetReportGet(void *output,size_t bytes){
 ResetReport *out=output;
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));out->abi=1;out->read_only=1;
 out->enabled=(uint32_t)InterlockedCompareExchange(&reset_enabled,0,0);out->blocked=(uint32_t)InterlockedCompareExchange(&reset_blocked,0,0);
#define RESET_COUNT(field) out->field=(uint64_t)InterlockedCompareExchange64(&reset_##field,0,0)
 RESET_COUNT(source_draws);RESET_COUNT(packet_reads);RESET_COUNT(rejected);RESET_COUNT(calibrations);RESET_COUNT(cache_hits);RESET_COUNT(coverage_events);RESET_COUNT(refused_contexts);
#undef RESET_COUNT
 return 1;
}
static void reset_start(void){
 reset_cache=CvResetCacheCreate();reset_binding_serial=0;memset(reset_contexts,0,sizeof(reset_contexts));memset(reset_programs,0,sizeof(reset_programs));
 InterlockedExchange(&reset_blocked,0);InterlockedExchange(&reset_enabled,reset_cache!=NULL);
 InterlockedExchange64(&reset_source_draws,0);InterlockedExchange64(&reset_packet_reads,0);InterlockedExchange64(&reset_rejected,0);InterlockedExchange64(&reset_calibrations,0);InterlockedExchange64(&reset_cache_hits,0);InterlockedExchange64(&reset_coverage_events,0);InterlockedExchange64(&reset_refused_contexts,0);
 InterlockedExchange64(&reset_scene_references,0);InterlockedExchange(&reset_reject_stage,0);
}
static void reset_stop(void){
 InterlockedExchange(&reset_enabled,0);
 for(unsigned i=0;i<RESET_CONTEXTS;i++)if(reset_contexts[i].geometry){if(!CvProgramGateDestroy(reset_contexts[i].geometry)){InterlockedExchange(&reset_blocked,1);return;}reset_contexts[i].geometry=NULL;}
 for(unsigned i=0;i<64;i++)if(reset_programs[i].gate){if(!CvProgramGateDestroy(reset_programs[i].gate)){InterlockedExchange(&reset_blocked,1);return;}reset_programs[i].gate=NULL;}
 CvResetCacheDestroy(reset_cache);reset_cache=NULL;memset(reset_contexts,0,sizeof(reset_contexts));memset(reset_programs,0,sizeof(reset_programs));
}
static void reset_retire_context(uint64_t handle){
 for(unsigned i=0;i<RESET_CONTEXTS;i++){
  ResetContext *c=&reset_contexts[i];if(c->handle!=handle)continue;
  if(c->geometry&&!CvProgramGateDestroy(c->geometry)){InterlockedExchange(&reset_blocked,1);return;}
  CvResetCacheRetireContext(reset_cache,c->handle,c->generation);memset(c,0,sizeof(*c));
 }
}
static void *reset_proc(const char *name){
 FARPROC p=GetProcAddress(system_gl,name);if(!p){typedef PROC(WINAPI *Resolver)(LPCSTR);Resolver get=(Resolver)(void*)GetProcAddress(system_gl,"wglGetProcAddress");if(get)p=(FARPROC)get(name);}
 return !p||p==(FARPROC)1||p==(FARPROC)2||p==(FARPROC)3||p==(FARPROC)-1?NULL:(void*)p;
}
static int drawable_contains(HDC dc,const int32_t viewport[4]){
 if(!dc||viewport[0]<0||viewport[1]<0||viewport[2]<1||viewport[3]<1)return 0;
 HPBUFFERARB handle=NULL;AcquireSRWLockExclusive(&gate);
 for(unsigned i=0;i<32;i++)if(pbuffers[i].references&&pbuffers[i].dc==dc){handle=pbuffers[i].handle;break;}
 ReleaseSRWLockExclusive(&gate);
 if(handle){
  PFNWGLQUERYPBUFFERARBPROC query=(PFNWGLQUERYPBUFFERARBPROC)reset_proc("wglQueryPbufferARB");int lost=-1,width=-1,height=-1;
  if(!query||!query(handle,WGL_PBUFFER_LOST_ARB,&lost)||lost||!query(handle,WGL_PBUFFER_WIDTH_ARB,&width)||!query(handle,WGL_PBUFFER_HEIGHT_ARB,&height)||width<1||height<1)return 0;
  return (int64_t)viewport[0]+viewport[2]<=width&&(int64_t)viewport[1]+viewport[3]<=height;
 }
 HWND window=WindowFromDC(dc);RECT client;return window&&GetClientRect(window,&client)&&client.left==0&&client.top==0&&(int64_t)viewport[0]+viewport[2]<=client.right&&(int64_t)viewport[1]+viewport[3]<=client.bottom;
}
static ResetContext *reset_context(const CvExecutableIdentity *e){
 uint64_t handle=(uint64_t)(uintptr_t)actual_current();ResetContext *empty=NULL,*c=NULL;
 for(unsigned i=0;i<RESET_CONTEXTS;i++){
  ResetContext *candidate=&reset_contexts[i];if(candidate->handle==handle&&candidate->generation==e->identity.context_generation){c=candidate;break;}
  if(!candidate->handle&&!empty)empty=candidate;
 }
 if(!c){if(!empty||!handle){InterlockedIncrement64(&reset_refused_contexts);return NULL;}c=empty;c->handle=handle;c->generation=e->identity.context_generation;c->group=e->identity.share_group;}
 if(c->tried)return c->ready?c:NULL;c->tried=1;
 CvResetGl *g=&c->gl;g->current=actual_current;
#define RESET_LOAD(field,type,name) g->field=(type)reset_proc(name)
 RESET_LOAD(draw_dc,HDC(WINAPI*)(void),"wglGetCurrentDC");RESET_LOAD(read_dc,HDC(WINAPI*)(void),"wglGetCurrentReadDCARB");
 RESET_LOAD(integer,void(APIENTRY*)(GLenum,GLint*),"glGetIntegerv");RESET_LOAD(doubles,void(APIENTRY*)(GLenum,GLdouble*),"glGetDoublev");RESET_LOAD(enabled,GLboolean(APIENTRY*)(GLenum),"glIsEnabled");RESET_LOAD(string,const GLubyte*(APIENTRY*)(GLenum),"glGetString");
 RESET_LOAD(string_i,PFNGLGETSTRINGIPROC,"glGetStringi");RESET_LOAD(program_i,PFNGLGETPROGRAMIVPROC,"glGetProgramiv");RESET_LOAD(active_uniform,PFNGLGETACTIVEUNIFORMPROC,"glGetActiveUniform");RESET_LOAD(uniform_location,PFNGLGETUNIFORMLOCATIONPROC,"glGetUniformLocation");RESET_LOAD(uniform_f,PFNGLGETUNIFORMFVPROC,"glGetUniformfv");RESET_LOAD(attrib_location,PFNGLGETATTRIBLOCATIONPROC,"glGetAttribLocation");RESET_LOAD(attrib_i,PFNGLGETVERTEXATTRIBIVPROC,"glGetVertexAttribiv");RESET_LOAD(attrib_pointer,PFNGLGETVERTEXATTRIBPOINTERVPROC,"glGetVertexAttribPointerv");RESET_LOAD(integer_i,PFNGLGETINTEGERI_VPROC,"glGetIntegeri_v");RESET_LOAD(integer64_i,PFNGLGETINTEGER64I_VPROC,"glGetInteger64i_v");RESET_LOAD(buffer_i64,PFNGLGETBUFFERPARAMETERI64VPROC,"glGetBufferParameteri64v");RESET_LOAD(buffer_i,PFNGLGETBUFFERPARAMETERIVPROC,"glGetBufferParameteriv");RESET_LOAD(buffer_bytes,PFNGLGETBUFFERSUBDATAPROC,"glGetBufferSubData");
 RESET_LOAD(framebuffer_attachment,PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC,"glGetFramebufferAttachmentParameteriv");
#undef RESET_LOAD
 AcquireSRWLockExclusive(&gate);int legacy=observer&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 if(!CvResetReadCapsObserved(g,c->generation,(unsigned)legacy,&c->caps)){InterlockedIncrement64(&reset_refused_contexts);return NULL;}
 /* Coarse geometry namespace protected by outer actual submission scope. */
 c->geometry=CvProgramGateCreate(c->group,c->generation,1);c->ready=c->geometry!=NULL;return c->ready?c:NULL;
}
static CvProgramGate *reset_program(const CvExecutableIdentity *e){
 ResetProgram *empty=NULL;
 for(unsigned i=0;i<64;i++){
  ResetProgram *p=&reset_programs[i];if(!p->gate){if(!empty)empty=p;continue;}
  if(p->group!=e->identity.share_group||p->generation!=e->identity.program_generation)continue;
  if(p->link!=e->identity.link_generation){CvProgramPermit write={0};if(e->identity.link_generation<=p->link||!CvProgramGateEnter(p->gate,CV_GATE_WRITE,1,&write))return NULL;
   int okay=CvProgramGateSetLink(&write,e->identity.link_generation);if(okay){p->link=e->identity.link_generation;
#ifdef CV_HOST_VIEWMODEL_APPLICATION
    p->application_prepared=0;
#endif
   }CvProgramGateLeave(&write);if(!okay)return NULL;
  }return p->gate;
 }
 if(!empty)return NULL;CvProgramGate *gate=CvProgramGateCreate(e->identity.share_group,e->identity.program_generation,e->identity.link_generation);if(!gate)return NULL;
 memset(empty,0,sizeof(*empty));empty->group=e->identity.share_group;empty->generation=e->identity.program_generation;empty->link=e->identity.link_generation;empty->gate=gate;return gate;
}
#ifdef CV_TRAINING_PREVIEW
static void training_matrix_readback(const CvExecutableIdentity *e){
 AcquireSRWLockExclusive(&gate);int needed=observer&&CvObserverHealthy(observer)&&submission_depth==1&&CvObserverMatrixState(observer,thread_id())==0;ReleaseSRWLockExclusive(&gate);if(!needed)return;
 ResetContext *c=reset_context(e);if(!c)return;GLint count=-1,linked=0;c->gl.program_i(e->identity.program,GL_LINK_STATUS,&linked);c->gl.program_i(e->identity.program,GL_ACTIVE_UNIFORMS,&count);if(!linked||count<1||count>4096)return;
 unsigned found=0;GLenum observed_type=0;GLint observed_size=0;
 for(GLint i=0;i<count;i++){char name[128]={0};GLsizei length=-1;GLint size=0;GLenum type=0;c->gl.active_uniform(e->identity.program,i,sizeof(name),&length,&size,&type,name);if(length<1||length>=(GLsizei)sizeof(name))return;
  if(!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP")||!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP[0]")){found++;observed_type=type;observed_size=size;}
 }
 if(found!=1||observed_type!=GL_FLOAT_VEC4||observed_size!=4){AcquireSRWLockExclusive(&gate);if(observer)CvMatrixInterface(observer,thread_id(),e->identity.program,"hlslcc_mtx4x4unity_MatrixVP",found==1?observed_type:0,found==1?observed_size:0);ReleaseSRWLockExclusive(&gate);return;}
 int locations[4];float matrix[16];for(unsigned i=0;i<4;i++){
  char name[96];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);locations[i]=c->gl.uniform_location(e->identity.program,name);if(locations[i]<0)return;float value[16];for(unsigned j=0;j<16;j++)value[j]=NAN;c->gl.uniform_f(e->identity.program,locations[i],value);
  for(unsigned j=0;j<4;j++)if(!isfinite(value[j]))return;for(unsigned j=4;j<16;j++)if(!isnan(value[j]))return;memcpy(matrix+i*4,value,4*sizeof(float));
 }
 AcquireSRWLockExclusive(&gate);if(observer&&CvObserverHealthy(observer))CvObserveMatrixReadback(observer,thread_id(),e,locations,matrix);ReleaseSRWLockExclusive(&gate);
}
#endif
static void reset_release(ResetDraw *d){
 if(d->geometry.gate)CvProgramGateLeave(&d->geometry);if(d->program.gate)CvProgramGateLeave(&d->program);d->active=0;
}
static int reset_drawable_contains(const ResetDraw *d){
 return drawable_contains(d->context->gl.draw_dc(),d->packet.state+CR_VX);
}
#ifdef CV_MATERIAL_SAMPLES
#include "producer-material-samples.c.inc"
#endif
static void reset_draw_before(ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices){
 memset(d,0,sizeof(*d));
#ifdef CV_FOREGROUND_BATCH_TRACE
 d->diagnostic_mode=mode;d->diagnostic_count=count;d->diagnostic_indexed=type!=0;
#endif
 AcquireSRWLockExclusive(&gate);
 int healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&reset_enabled,0,0)&&!InterlockedCompareExchange(&reset_blocked,0,0);
 int known=healthy&&CvObserverExecutableIdentity(observer,thread_id(),0,&d->executable,sizeof(d->executable));
#if defined(CV_RELEASE_VIEWMODEL) && defined(CV_DRAW_CENSUS)
 if(CvProgramAuditCensusRequested())CvProgramAuditCensusDraw(known?&d->executable:NULL,known?CvObserverCurrentRole(observer,thread_id()):0,mode,count,type!=0);
#endif
 d->source=known&&CvResetSourceSupported(&d->executable);
#ifdef CV_TRAINING_PREVIEW
 ReleaseSRWLockExclusive(&gate);if(known&&!d->source)training_matrix_readback(&d->executable);AcquireSRWLockExclusive(&gate);healthy=healthy&&observer&&CvObserverHealthy(observer);
#endif
#ifdef CV_CS_KNIFE_RIG_PREVIEW
 /* Observe only linked, default-target indexed triangle batches. Keep the
    prerequisite snapshot ahead of application_observe's prefix mutations. */
 uint32_t signature_fbo;
 int signature_draw=healthy&&known&&mode==GL_TRIANGLES&&type&&count>=500&&
   CvKnifeSignatureRequested()&&CvObserverFramebuffer(observer,thread_id(),&signature_fbo)&&signature_fbo==0;
 if(signature_draw){
  CvCandidateDiagnostic diagnostic;
  if(CvObserverCandidateDiagnostic(observer,thread_id(),&diagnostic,sizeof(diagnostic))){
   unsigned flags=diagnostic.interface_known|(diagnostic.confirmed<<1)|
     (diagnostic.linked_sources<<2)|(diagnostic.interface_bad<<3)|((unsigned)d->source<<4);
   CvKnifeSignatureRecord(28,diagnostic.code,diagnostic.matrix_mask,diagnostic.location_mask,flags,
     NULL,d->executable.vertex,d->executable.fragment);
  }
 }
#endif
 if(healthy&&!d->source){
#ifdef CV_HOST_VIEWMODEL_APPLICATION
  if(!known||!application_observe(d)){
#ifdef CV_TRAINING_PREVIEW
   double effect_metrics[4];if(CvObserverEffectDiagnostic(observer,thread_id(),&d->request.facts,effect_metrics))memcpy(&d->camera_metrics,effect_metrics,sizeof(effect_metrics));
#endif
   if(CvObserveSceneReference(observer,thread_id()))InterlockedIncrement64(&reset_scene_references);
#ifdef CV_TRAINING_PREVIEW
   d->generic_refusal=CvObserverSceneRefusal(observer,thread_id());
#endif
  }
#else
  if(CvObserveSceneReference(observer,thread_id()))InterlockedIncrement64(&reset_scene_references);
#endif
 }
 ReleaseSRWLockExclusive(&gate);
#ifdef CV_MATERIAL_SAMPLES
 material_sample_draw(d,known,mode,count,type);
#endif
 if(!d->source){
#ifdef CV_HOST_VIEWMODEL_APPLICATION
  if(d->application_ready)application_prepare(d);
#ifdef CV_CS_KNIFE_RIG_PREVIEW
  else if(d->application_candidate)cs_rig_locations(d);
#endif
#endif
 }
#ifdef CV_CS_KNIFE_RIG_PREVIEW
 if(signature_draw){
  unsigned packed=(d->request.facts.role&255u)|((unsigned)d->application_candidate<<8)|
    ((unsigned)d->training_qualified<<9)|((unsigned)d->application_ready<<10)|
    ((unsigned)d->source<<11)|((d->camera_reason&15u)<<12);
  CvKnifeSignatureRecord(26,(unsigned)count,(unsigned)mode,(unsigned)type,packed,NULL,d->executable.vertex,d->executable.fragment);
 }
#endif
 if(!d->source)return;
 InterlockedIncrement64(&reset_source_draws);d->recursive=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 InterlockedExchange(&reset_reject_stage,1);
 ResetContext *c=reset_context(&d->executable);CvProgramGate *program=c?reset_program(&d->executable):NULL;
 if(!c||!program)goto reject;d->context=c;
 HDC dc=c->gl.draw_dc(),read=c->gl.read_dc();
 /* A stable context/draw/read association may be resumed across threads. A
    changed association gets a new serial; fresh raw state is read every draw. */
 if(!c->binding||c->dc!=dc||c->read_dc!=read){if(reset_binding_serial==UINT64_MAX)goto reject;c->binding=++reset_binding_serial;c->dc=dc;c->read_dc=read;CvResetCacheRetireBinding(reset_cache,c->handle,c->generation,c->binding);}
 InterlockedExchange(&reset_reject_stage,2);if(!CvProgramGateEnter(program,CV_GATE_READ,1,&d->program)||!CvProgramGateEnter(c->geometry,CV_GATE_READ,1,&d->geometry))goto reject;
 /* No conditional entry is admitted by this cold-start producer: unresolved
    APIs invalidate history before being returned. Both original conditional
    aliases and other unknown mutations therefore fail the healthy test. */
 d->scope=(CvResetScope){&d->executable,&d->program,&d->geometry,c->handle,c->binding,c->generation,1,1};
 if(!c->interface.abi||memcmp(&c->interface.executable,&d->executable,sizeof(d->executable))){
  InterlockedExchange(&reset_reject_stage,3);
  if(!CvResetPrepare(&c->gl,&c->caps,&d->scope,&c->interface))goto reject;
 }
 d->interface=c->interface;
 InterlockedIncrement64(&reset_packet_reads);
 InterlockedExchange(&reset_reject_stage,4);if(!CvResetReadPacket(&c->gl,&c->caps,&d->interface,&d->scope,mode,count,type,indices,&d->packet))goto reject;
 InterlockedExchange(&reset_reject_stage,5);if(!reset_drawable_contains(d))goto reject;
 InterlockedExchange(&reset_reject_stage,0);d->active=1;return;
reject:if(CvResetLastFailureLine())InterlockedExchange(&reset_reject_stage,InterlockedCompareExchange(&reset_reject_stage,0,0)*10000+(LONG)CvResetLastFailureLine());InterlockedIncrement64(&reset_rejected);reset_release(d);
}
static int reset_raw_depth(ResetDraw *d){
 CvResetGl *g=&d->context->gl;GLint value=-1;
 const GLenum zeros[]={GL_PIXEL_PACK_BUFFER_BINDING,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS,GL_PACK_SWAP_BYTES,GL_PACK_LSB_FIRST,GL_PACK_IMAGE_HEIGHT,GL_PACK_SKIP_IMAGES};
 for(unsigned i=0;i<sizeof(zeros)/sizeof(*zeros);i++){value=-1;g->integer(zeros[i],&value);if(value)return 0;}
 value=-1;g->integer(GL_PACK_ALIGNMENT,&value);if(value!=1&&value!=2&&value!=4)return 0;
 if(d->context->caps.profile==2){GLdouble scale=NAN,bias=NAN;g->doubles(GL_DEPTH_SCALE,&scale);g->doubles(GL_DEPTH_BIAS,&bias);if(scale!=1||bias!=0)return 0;}
 uint64_t count=(uint64_t)d->packet.state[CR_VW]*(uint64_t)d->packet.state[CR_VH];if(!count||count>16u*1024u*1024u)return 0;
 typedef void(APIENTRY *Read)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);Read read=(Read)reset_proc("glReadPixels");if(!read)return 0;
 float *depth=malloc((size_t)count*sizeof(*depth));if(!depth)return 0;for(size_t i=0;i<(size_t)count;i++)depth[i]=NAN;
 InterlockedIncrement64(&reset_calibrations);read(d->packet.state[CR_VX],d->packet.state[CR_VY],d->packet.state[CR_VW],d->packet.state[CR_VH],GL_DEPTH_COMPONENT,GL_FLOAT,depth);
 int okay=CvResetCacheLearn(reset_cache,&d->packet,depth,(size_t)count);
#ifdef CV_TRAINING_PREVIEW
 /* One bounded diagnostic for a rejected calibration, no render-file logging
    and no relaxation of the exact far-depth cache contract. */
 if(!okay){float low=INFINITY,high=-INFINITY;size_t invalid=0;for(size_t i=0;i<(size_t)count;i++){if(!isfinite(depth[i]))invalid++;else{if(depth[i]<low)low=depth[i];if(depth[i]>high)high=depth[i];}}char diagnostic[32];if(invalid)snprintf(diagnostic,sizeof(diagnostic),"depth-nonfinite:%llu",(unsigned long long)invalid);else snprintf(diagnostic,sizeof(diagnostic),"depth:%.7g/%.7g",low,high);CvTrainingNote(diagnostic);}
#endif
 free(depth);return okay;
}
static void reset_draw_after(ResetDraw *d){
 AcquireSRWLockExclusive(&gate);int healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1&&!InterlockedCompareExchange(&reset_blocked,0,0);ReleaseSRWLockExclusive(&gate);
 int hit=0;
 if(d->active&&healthy&&d->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&reset_drawable_contains(d)){
  int can_learn=CvResetCacheCanLearn(reset_cache,&d->packet);
#ifdef CV_RELEASE_VIEWMODEL
  CvProgramAuditResetPacket(&d->packet,CvResetCacheHit(reset_cache,&d->packet),can_learn);
#endif
  if(can_learn)reset_raw_depth(d);
  hit=CvResetCacheHit(reset_cache,&d->packet);if(hit)InterlockedIncrement64(&reset_cache_hits);
 }
#ifdef CV_RELEASE_VIEWMODEL
 CvProgramAuditCache(reset_cache);
#endif
 AcquireSRWLockExclusive(&gate);report.draw_calls++;
 if(observer){
  if(hit&&CvObserverHealthy(observer)&&CvDepthResetCachedDraw(observer,thread_id(),reset_cache,&d->packet,&d->scope))InterlockedIncrement64(&reset_coverage_events);
  else if(d->source){CvSettings disabled={0};CvFacts facts;CvResult result;float matrix[16];CvObserveDraw(observer,thread_id(),&disabled,matrix,&result,&facts);}
  sync_health();
 }
 ReleaseSRWLockExclusive(&gate);reset_release(d);
}
