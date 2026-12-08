#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/wglext.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#include "overlap_policy.h"
#ifdef CV_RELEASE_VIEWMODEL
#include "program_audit.h"
#ifdef CV_RENDER_TRIM_PREVIEW
#include "render_trim.h"
static CvRenderTrim render_trim;
static CvTrimWriteCache trim_write_cache;
static unsigned trim_operation_for_tag[512];
static int trim_target_binding(unsigned target,int copy,uint64_t *group,uint32_t *binding);
static void trim_write_proof(CvTrimFramebufferProof *proof);
#ifdef CV_LOCAL_MATERIAL_PREVIEW
#include "local_material.h"
#include "local_material_policy.h"
static void local_material_learn(const CvExecutableIdentity *identity,const CvTexturePreview *texture,int location);
#endif
#endif
#endif
#ifdef CV_TRAINING_PREVIEW
extern void CvTrainingNote(const char *name);
static _Thread_local const char *training_current_api;
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
#if defined(CV_KNIFE_MODEL_PREVIEW) && defined(CV_CS_KNIFE_RIG_PREVIEW)
#error Rigid knife and CS rig diagnostic renderers are mutually exclusive
#endif
static volatile LONG knife_async_unsafe;
#endif
#endif

/* Default read-only resolver forwarders. No game input, error consumption,
   capture or per-call file I/O. The explicit application build below adds only
   gated per-draw VP snapshot/upload/original-dispatch/restore. One actual
   GL_CURRENT_PROGRAM getter follows glUseProgram while recording, so failed
   binds cannot falsely release a still-bound pending-delete executable.
   This is a producer seam used by an owned caller, not an installed host hook. */
static SRWLOCK gate=SRWLOCK_INIT;
#if defined(CV_SERIAL_HOST_PREVIEW) && defined(CV_CONTEXT_LOCAL_OVERLAP)
#error Serial preview and independent-overlap observation are separate policies
#endif
/* Experimental submission coordination, NOT draw admission. This lock remains
   alive while cached forwarders exist, including after recording stops. TLS
   recursion lets native callbacks return normally; nested calls still taint
   the observer below. A future writing adapter must reject synchronous native
   callbacks before upload. Never hold the metadata lock during driver calls.
   No allocation, initialization in DllMain, priority or affinity change. */
#ifdef CV_SERIAL_HOST_PREVIEW
static SRWLOCK submission_gate=SRWLOCK_INIT;
static _Thread_local unsigned submission_depth;
static volatile LONG submission_waiters;
static volatile LONG64 submission_contended,submission_recursive;
static void submission_enter(void){
 if(submission_depth++){InterlockedIncrement64(&submission_recursive);return;}
 if(!TryAcquireSRWLockExclusive(&submission_gate)){
  InterlockedIncrement(&submission_waiters);InterlockedIncrement64(&submission_contended);
  AcquireSRWLockExclusive(&submission_gate);InterlockedDecrement(&submission_waiters);
 }
}
static void submission_leave(void){if(--submission_depth==0)ReleaseSRWLockExclusive(&submission_gate);}
#else
static void submission_enter(void){}
static void submission_leave(void){}
#endif
/* GDI can synchronously call these pixel-format aliases from another thread
   while creating a drawable/context. They neither read nor write program
   uniforms or buffer geometry. Coordinate their bookkeeping, not their native
   dispatch: including them in submission ordering can deadlock Windows' own
   pixel-format callbacks. This is an exact list, not a glGet* exemption. */
static int pixel_dispatch_alias(const char *name){return name&&(!strcmp(name,"wglChoosePixelFormat")||!strcmp(name,"wglDescribePixelFormat")||!strcmp(name,"wglGetPixelFormat")||!strcmp(name,"wglSetPixelFormat"));}
int CvProducerSubmissionGet(CvProducerSubmission *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;
 memset(out,0,sizeof(*out));out->abi=1;
#ifdef CV_SERIAL_HOST_PREVIEW
 out->enabled=1;out->waiters=(uint32_t)InterlockedCompareExchange(&submission_waiters,0,0);
 out->contended=(uint64_t)InterlockedCompareExchange64(&submission_contended,0,0);
 out->recursive=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
#endif
 return 1;
}
static CvObserver *observer;
static CvProducerReport report;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
static CvSubmittedRecorder submitted_recorder;
static uint64_t submitted_draw_sequence;
/* Called under gate; no GL getter and no disk/IPC operation. */
static void submitted_record_poll(void){
 if(submitted_recorder.report.status==CV_SUBMITTED_OFF)return;
 unsigned before=submitted_recorder.report.status;
 CvSubmittedRecordPoll(&submitted_recorder,GetTickCount64(),!report.history_lost&&!report.coverage_incomplete);
 if(before==CV_SUBMITTED_ACTIVE&&submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE)CvObserverSubmittedEnd(observer);
}
static void submitted_record_draw(unsigned mode,int count,int indexed){
 if(submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE)return;
 submitted_record_poll();if(submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE)return;
 uint64_t now=GetTickCount64();CvSubmittedSnapshot snapshot;CvExecutableIdentity executable;
 unsigned role=CvObserverCurrentRole(observer,GetCurrentThreadId());
 int good=CvObserverSubmittedRead(observer,GetCurrentThreadId(),now,&snapshot)&&CvObserverExecutableIdentity(observer,GetCurrentThreadId(),0,&executable,sizeof(executable));
 if(good&&(snapshot.key.context_generation!=executable.identity.context_generation||snapshot.key.share_group!=executable.identity.share_group||snapshot.key.program_generation!=executable.identity.program_generation||snapshot.key.link_generation!=executable.identity.link_generation||snapshot.key.program!=executable.identity.program))good=0;
 if(submitted_draw_sequence==UINT64_MAX){CvSubmittedRecordPoll(&submitted_recorder,now,0);CvObserverSubmittedEnd(observer);return;}
 CvSubmittedRecordObserve(&submitted_recorder,now,++submitted_draw_sequence,GetCurrentThreadId(),role,mode,count,indexed,good?executable.vertex:NULL,good?executable.fragment:NULL,good?&snapshot:NULL);
 if(submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE)CvObserverSubmittedEnd(observer);
}
#endif
static volatile LONG active_calls;
typedef HGLRC(WINAPI *CurrentFn)(void);
static CurrentFn actual_current;
typedef void(APIENTRY *IntegerFn)(GLenum,GLint*);
static IntegerFn actual_integer;
static volatile LONG recording_flag;
static HMODULE system_gl;
static GLint program_after_use(void){
 GLint active=-1;if(InterlockedCompareExchange(&recording_flag,0,0)&&actual_integer&&actual_current&&actual_current())actual_integer(0x8b8d,&active);
 return active;
}
typedef struct {DWORD thread;HGLRC context;} Binding;
static Binding bindings[32];
static uint64_t thread_id(void){return GetCurrentThreadId();}
static void lose_history(void){
#ifdef CV_TRAINING_PREVIEW
 CvTrainingNote(training_current_api?training_current_api:"host-history");
#endif
 report.history_lost=1;if(observer)CvObserverLoss(observer);
}
static void sync_health(void){if(observer&&!CvObserverHealthy(observer)){
#ifdef CV_TRAINING_PREVIEW
 CvTrainingNote(CvObserverLossName(observer));
#endif
 report.history_lost=1;
}}
typedef struct {HPBUFFERARB handle;HDC dc;unsigned references;} ObservedPbuffer;
static ObservedPbuffer pbuffers[32];
/* These successful WGL lifecycle observations identify a drawable, not a game
   role. Raw WGL queries must still prove its actual size and non-lost state. */
static void pbuffer_create(HPBUFFERARB p){
 if(!p)return;ObservedPbuffer *empty=NULL;for(unsigned i=0;i<32;i++){if(pbuffers[i].handle==p){lose_history();return;}if(!pbuffers[i].handle&&!empty)empty=&pbuffers[i];}
 if(!empty){lose_history();return;}*empty=(ObservedPbuffer){p,NULL,0};
}
static void pbuffer_dc(HPBUFFERARB p,HDC dc){
 if(!dc)return;for(unsigned i=0;i<32;i++)if(pbuffers[i].handle==p){ObservedPbuffer *b=&pbuffers[i];if((b->references&&b->dc!=dc)||b->references==UINT32_MAX){lose_history();return;}b->dc=dc;b->references++;return;}lose_history();
}
static void pbuffer_release(HPBUFFERARB p,HDC dc,int result){
 if(result!=1)return;for(unsigned i=0;i<32;i++)if(pbuffers[i].handle==p){ObservedPbuffer *b=&pbuffers[i];if(!b->references||b->dc!=dc){lose_history();return;}if(!--b->references)b->dc=NULL;return;}lose_history();
}
static void pbuffer_destroy(HPBUFFERARB p,BOOL success){if(!success)return;for(unsigned i=0;i<32;i++)if(pbuffers[i].handle==p){memset(&pbuffers[i],0,sizeof(pbuffers[i]));return;}lose_history();}
static void call_seen(unsigned tag);
/* NVIDIA's context-attrib factory can call the application-local OpenGL
   wglCreateLayerContext export internally. That is not a second independent
   context creation when the outer call returns the exact same handle. Track
   a bounded alias transaction; other/multiple/failed results lose history.
   The alias never runs under a draw/uniform transaction: an actual context
   factory must be active, with the same HDC. Direct layer creation is ordinary
   fully observed creation and submission-coordinated like any other factory. */
static struct {uint64_t serial,active;HDC dc;HGLRC alias;unsigned count;} context_factory;
static uint64_t factory_begin(HDC dc){
 AcquireSRWLockExclusive(&gate);uint64_t token=0;
 if(context_factory.active||context_factory.serial==UINT64_MAX)lose_history();
 else{token=++context_factory.serial;context_factory.active=token;context_factory.dc=dc;context_factory.alias=NULL;context_factory.count=0;}
 ReleaseSRWLockExclusive(&gate);return token;
}
static void factory_finish(uint64_t token,HGLRC result){
 AcquireSRWLockExclusive(&gate);
 if(token&&context_factory.active==token){if(context_factory.count&&(context_factory.count!=1||!result||context_factory.alias!=result))lose_history();context_factory.active=0;context_factory.dc=NULL;context_factory.alias=NULL;context_factory.count=0;}
 else lose_history();
 ReleaseSRWLockExclusive(&gate);
}
static uint64_t factory_alias_begin(HDC dc,int plane){
 AcquireSRWLockExclusive(&gate);uint64_t token=context_factory.active;
 if(token&&(context_factory.dc!=dc||plane!=0))lose_history();
 ReleaseSRWLockExclusive(&gate);return token;
}
static void factory_alias_finish(uint64_t token,HGLRC result,unsigned tag){
 AcquireSRWLockExclusive(&gate);report.calls++;call_seen(tag);
 if(!token||context_factory.active!=token||context_factory.count||!result)lose_history();
 else{context_factory.alias=result;context_factory.count++;}
 ReleaseSRWLockExclusive(&gate);
}
/* All following helpers except call_begin/call_end run under gate. The driver
   runs OUTSIDE gate. Default builds taint all overlaps; the explicit read-only
   context-local policy only admits modeled, distinct-context local events.
   Neither default/local policy serializes the driver. The separate experimental
   serial build does; none of these policies authorizes matrix application. */
static void binding_update(void){DWORD thread=GetCurrentThreadId();Binding *empty=NULL;
 HGLRC current=actual_current();
 for(unsigned i=0;i<32;i++){if(bindings[i].thread==thread){bindings[i].context=current;if(!current)bindings[i].thread=0;return;}if(!bindings[i].thread&&!empty)empty=&bindings[i];}
 if(!current)return;
 if(!empty){lose_history();return;}empty->thread=thread;empty->context=actual_current();
}
static void verify_current(HGLRC current){DWORD thread=GetCurrentThreadId();
 for(unsigned i=0;i<32;i++)if(bindings[i].thread==thread){if(bindings[i].context!=current){report.context_mismatches++;lose_history();}return;}
 if(current){report.context_mismatches++;lose_history();}
}
typedef struct {DWORD thread;HGLRC context;uint64_t group;const char *name;unsigned domain;int active;} ActiveCall;
static ActiveCall active_records[64];
static CvProducerOverlap first_overlap;
static CvProducerOverlap first_conflict;
static unsigned symbol_for_tag[512];
static unsigned domain_for_tag[512];
static CvProducerConcurrency concurrency;
static void capture_pair(CvProducerOverlap *out,const ActiveCall *other,HGLRC context,uint64_t group,const char *name){
 if(out->captured)return;
 out->captured=1;out->history_lost_before=report.history_lost;
 out->first_thread=other->thread;out->second_thread=GetCurrentThreadId();
 out->first_context=(uint64_t)(uintptr_t)other->context;out->second_context=(uint64_t)(uintptr_t)context;
 out->first_group=other->group;out->second_group=group;
 size_t a=strnlen(other->name,47),b=strnlen(name,47);memcpy(out->first_function,other->name,a);memcpy(out->second_function,name,b);
}
static void call_seen(unsigned tag);
static unsigned call_begin_target(int check_context,const char *name,unsigned tag,unsigned target){
#ifdef CV_TRAINING_PREVIEW
 training_current_api=name;
#endif
 submission_enter();
 AcquireSRWLockExclusive(&gate);LONG simultaneous=InterlockedIncrement(&active_calls);
 report.calls++;call_seen(tag);
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
 if((!strncmp(name,"glBegin",7)&&(strstr(name,"Query")||strstr(name,"TransformFeedback")||strstr(name,"Perf")))||strstr(name,"ConditionalRender")||!strcmp(name,"glNewList")||!strncmp(name,"glCallList",10))InterlockedExchange(&knife_async_unsafe,1);
#ifdef CV_CS_KNIFE_RIG_PREVIEW
 /* The private render target must not acquire untracked image/view/bindless
    aliases. Conservative history refusal, including before resource creation. */
 if(!strcmp(name,"glTextureView")||strstr(name,"BindImageTexture")||strstr(name,"TextureHandle")||strstr(name,"ImageHandle")||strstr(name,"EGLImageTarget")||strstr(name,"BindTexImage"))InterlockedExchange(&knife_async_unsafe,1);
#endif
#endif
 HGLRC context=observer&&actual_current?actual_current():NULL;
#ifdef CV_RENDER_TRIM_PREVIEW
 unsigned trim_op=tag<512?trim_operation_for_tag[tag]:CV_TRIM_UNSAFE;
 int trim_was_valid=render_trim.valid;
 /* A typed core/EXT bind changes routing, not sampled storage. Clear all
    attachment proofs BEFORE dispatch, including READ/invalid/redundant binds.
    The next write must compare a fresh actual DRAW binding/attachments with
    observed state; failed binds therefore cannot reuse or invent a proof. */
 if(trim_was_valid&&trim_op==CV_TRIM_FRAMEBUFFER_BIND)CvTrimWriteCacheReset(&trim_write_cache);
 if(trim_op&CV_TRIM_UNSAFE)CvTrimOperation(&render_trim,trim_op,0,0);
 else if(render_trim.valid&&trim_op&&!(trim_op&(CV_TRIM_FRAMEBUFFER_INVALIDATE|CV_TRIM_COPY_2D|CV_TRIM_PARAMETER_2D|CV_TRIM_UPLOAD_2D|CV_TRIM_FRAMEBUFFER_WRITE)))CvTrimOperation(&render_trim,trim_op,0,0);
 if(trim_was_valid&&!render_trim.valid)CvProgramAuditTrimInvalidated(name);
#endif
#ifdef CV_HOST_RESET_DIAGNOSTIC
 /* Future typed additions cannot silently make conditional/indirect draw
    histories complete. No wildcard query is treated as program-independent. */
 if(!strncmp(name,"glBeginConditionalRender",24))lose_history();
#endif
 uint64_t group=CvObserverContextGroup(observer,(uint64_t)(uintptr_t)context);
 unsigned domain=tag<512?domain_for_tag[tag]:CV_OVERLAP_UNKNOWN;
 unsigned index=64;
 for(unsigned i=0;i<64;i++){
  if(index==64&&!active_records[i].active)index=i;
  if(observer&&active_records[i].active&&!first_overlap.captured){
   capture_pair(&first_overlap,&active_records[i],context,group,name);
  }
  if(observer&&active_records[i].active){
   ActiveCall *other=&active_records[i];int independent=0;
#ifdef CV_CONTEXT_LOCAL_OVERLAP
   independent=CvObserverHealthy(observer)&&CvOverlapIndependent(other->thread,(uint64_t)(uintptr_t)other->context,other->group,other->domain,
     GetCurrentThreadId(),(uint64_t)(uintptr_t)context,group,domain);
#endif
   if(!domain||!other->domain)concurrency.unknown_pairs++;
   if(independent)concurrency.independent_pairs++;
   else{concurrency.conflicting_pairs++;capture_pair(&first_conflict,other,context,group,name);lose_history();}
  }
 }
 if(index<64)active_records[index]=(ActiveCall){GetCurrentThreadId(),context,group,name,domain,1};else{concurrency.capacity_failures++;lose_history();}
 if(observer){if(simultaneous>1)report.overlapping_calls++;if(check_context)verify_current(context);}
 ReleaseSRWLockExclusive(&gate);
#ifdef CV_RENDER_TRIM_PREVIEW
 if(trim_was_valid&&trim_op==CV_TRIM_FRAMEBUFFER_WRITE){
  CvTrimFramebufferProof proof;trim_write_proof(&proof);AcquireSRWLockExclusive(&gate);int valid=render_trim.valid;CvTrimFramebufferQualified(&render_trim,&proof);if(valid&&!render_trim.valid)CvProgramAuditTrimInvalidated(name);ReleaseSRWLockExclusive(&gate);
 }
 if(trim_was_valid&&(trim_op&(CV_TRIM_FRAMEBUFFER_INVALIDATE|CV_TRIM_COPY_2D|CV_TRIM_PARAMETER_2D|CV_TRIM_UPLOAD_2D))){
  /* Raw getter OUTSIDE metadata lock, inside this call's serial submission.
     No typed target (including future wrappers) means conservative revocation. */
  uint32_t binding=0;uint64_t resource_group=0;int copy=(trim_op&CV_TRIM_COPY_2D)!=0,parameter=(trim_op&CV_TRIM_PARAMETER_2D)!=0,upload=(trim_op&CV_TRIM_UPLOAD_2D)!=0;
  int known=target&&trim_target_binding(target,copy||parameter||upload,&resource_group,&binding);
  AcquireSRWLockExclusive(&gate);int valid=render_trim.valid;
  if(upload)CvTrimUpload2D(&render_trim,known,resource_group,binding);else if(parameter)CvTrimParameter2D(&render_trim,known,resource_group,binding);else if(copy)CvTrimCopy2D(&render_trim,known,resource_group,binding);else CvTrimOperation(&render_trim,trim_op,known,binding);
  if(valid&&!render_trim.valid)CvProgramAuditTrimInvalidated(name);
  ReleaseSRWLockExclusive(&gate);
 }
#else
 (void)target;
#endif
 return index;
}
static unsigned call_begin(int check_context,const char *name,unsigned tag){return call_begin_target(check_context,name,tag,0);}
static void call_end(unsigned index){AcquireSRWLockExclusive(&gate);
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 if(submitted_recorder.report.status==CV_SUBMITTED_ACTIVE)submitted_record_poll();
#endif
 if(index<64)memset(&active_records[index],0,sizeof(active_records[index]));InterlockedDecrement(&active_calls);ReleaseSRWLockExclusive(&gate);submission_leave();}
static void cap_event(GLenum cap,int on){
 if(cap==GL_DEPTH_TEST)CvObserveState(observer,thread_id(),CV_STATE_DEPTH_TEST,on,0,0,0,0);
 else if(cap==GL_SCISSOR_TEST)CvObserveState(observer,thread_id(),CV_STATE_SCISSOR_TEST,on,0,0,0,0);
 else if(cap!=GL_BLEND&&cap!=GL_DITHER&&cap!=0x8db9)report.coverage_incomplete=1;
}
static void source_event(GLuint shader,GLsizei count,const char *const *strings,const GLint *lengths){
 if(count<0||count>256||(!strings&&count)){lose_history();return;}
 size_t total=0,sizes[256];
 for(int i=0;i<count;i++){if(!strings[i]){lose_history();return;}size_t n=lengths&&lengths[i]>=0?(size_t)lengths[i]:strnlen(strings[i],1024u*1024u+1);if(n>1024u*1024u-total){lose_history();return;}sizes[i]=n;total+=n;}
 char *text=malloc(total?total:1);if(!text){lose_history();return;}size_t offset=0;
 for(int i=0;i<count;i++){memcpy(text+offset,strings[i],sizes[i]);offset+=sizes[i];}
 CvShaderSource(observer,thread_id(),shader,text,total);
#ifdef CV_RELEASE_VIEWMODEL
 CvProgramAuditSource(shader,(uint64_t)(uintptr_t)actual_current(),text,total);
#endif
 free(text);
}
static void draw_event(void){CvSettings disabled={0,0,0,0,0};CvFacts facts;CvResult decision;float unused[16];
 report.draw_calls++;CvObserveDraw(observer,thread_id(),&disabled,unused,&decision,&facts);
 if(facts.program_generation&&facts.role)report.recognized_matrix_draws++;
 /* Hardwired read-only: never consume a returned matrix or dispatch a write. */
}
