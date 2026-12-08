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
typedef HGLRC (WINAPI *Fn0)(HDC dc);
static PVOID volatile original0;
typedef HGLRC (WINAPI *Fn1)(HDC dc,HGLRC share,const int *attributes);
static PVOID volatile original1;
typedef BOOL (WINAPI *Fn2)(HDC dc,HGLRC context);
static PVOID volatile original2;
typedef BOOL (WINAPI *Fn3)(HDC dc,HDC read,HGLRC context);
static PVOID volatile original3;
typedef BOOL (WINAPI *Fn4)(HGLRC context);
static PVOID volatile original4;
typedef BOOL (WINAPI *Fn5)(HGLRC first,HGLRC second);
static PVOID volatile original5;
typedef GLuint (APIENTRY *Fn6)(GLenum type);
static PVOID volatile original6;
typedef void (APIENTRY *Fn7)(GLuint shader,GLsizei count,const char *const *strings,const GLint *lengths);
static PVOID volatile original7;
typedef void (APIENTRY *Fn8)(GLuint shader);
static PVOID volatile original8;
typedef void (APIENTRY *Fn9)(GLuint shader,GLenum pname,GLint *params);
static PVOID volatile original9;
typedef void (APIENTRY *Fn10)(GLuint shader);
static PVOID volatile original10;
typedef GLuint (APIENTRY *Fn11)(void);
static PVOID volatile original11;
typedef void (APIENTRY *Fn12)(GLuint program,GLuint shader);
static PVOID volatile original12;
typedef void (APIENTRY *Fn13)(GLuint program,GLuint shader);
static PVOID volatile original13;
typedef void (APIENTRY *Fn14)(GLuint program);
static PVOID volatile original14;
typedef void (APIENTRY *Fn15)(GLuint program,GLenum pname,GLint *params);
static PVOID volatile original15;
typedef void (APIENTRY *Fn16)(GLuint program);
static PVOID volatile original16;
typedef void (APIENTRY *Fn17)(GLuint program);
static PVOID volatile original17;
typedef void (APIENTRY *Fn18)(GLuint program,GLuint index,GLsizei size,GLsizei *length,GLint *count,GLenum *type,char *name);
static PVOID volatile original18;
typedef GLint (APIENTRY *Fn19)(GLuint program,const char *name);
static PVOID volatile original19;
typedef void (APIENTRY *Fn20)(GLint location,GLsizei count,const GLfloat *values);
static PVOID volatile original20;
typedef void (APIENTRY *Fn21)(GLint location,GLfloat x,GLfloat y,GLfloat z,GLfloat w);
static PVOID volatile original21;
typedef void (APIENTRY *Fn22)(GLint location,GLsizei count,GLboolean transpose,const GLfloat *values);
static PVOID volatile original22;
typedef void (APIENTRY *Fn23)(GLuint program,GLint location,GLsizei count,const GLfloat *values);
static PVOID volatile original23;
typedef void (APIENTRY *Fn24)(GLuint program,GLenum format,const void *binary,GLsizei length);
static PVOID volatile original24;
typedef void (APIENTRY *Fn25)(GLenum target,GLuint framebuffer);
static PVOID volatile original25;
typedef void (APIENTRY *Fn26)(GLenum target,GLuint framebuffer);
static PVOID volatile original26;
typedef void (APIENTRY *Fn27)(GLint x,GLint y,GLsizei width,GLsizei height);
static PVOID volatile original27;
typedef void (APIENTRY *Fn28)(GLenum cap);
static PVOID volatile original28;
typedef void (APIENTRY *Fn29)(GLenum cap);
static PVOID volatile original29;
typedef void (APIENTRY *Fn30)(GLenum function);
static PVOID volatile original30;
typedef void (APIENTRY *Fn31)(GLboolean flag);
static PVOID volatile original31;
typedef void (APIENTRY *Fn32)(GLboolean r,GLboolean g,GLboolean b,GLboolean a);
static PVOID volatile original32;
typedef void (APIENTRY *Fn33)(GLdouble value);
static PVOID volatile original33;
typedef void (APIENTRY *Fn34)(GLbitfield mask);
static PVOID volatile original34;
typedef void (APIENTRY *Fn35)(GLenum mode,GLint first,GLsizei count);
static PVOID volatile original35;
typedef void (APIENTRY *Fn36)(GLenum mode,GLsizei count,GLenum type,const void *indices);
static PVOID volatile original36;
typedef void (APIENTRY *Fn37)(GLenum mode);
static PVOID volatile original37;
typedef void (APIENTRY *Fn38)(void);
static PVOID volatile original38;
typedef BOOL (WINAPI *Fn39)(HDC dc);
static PVOID volatile original39;
typedef BOOL (WINAPI *Fn40)(HDC dc,UINT planes);
static PVOID volatile original40;
typedef void (APIENTRY *Fn41)(GLint x,GLint y,GLsizei width,GLsizei height);
static PVOID volatile original41;
typedef BOOL (WINAPI *Fn42)(HDC dc);
static PVOID volatile original42;
typedef HGLRC (WINAPI *Fn43)(HDC dc,int plane);
static PVOID volatile original43;
typedef HPBUFFERARB (WINAPI *Fn44)(HDC dc,int pixel,int width,int height,const int *attributes);
static PVOID volatile original44;
typedef HDC (WINAPI *Fn45)(HPBUFFERARB pbuffer);
static PVOID volatile original45;
typedef int (WINAPI *Fn46)(HPBUFFERARB pbuffer,HDC dc);
static PVOID volatile original46;
typedef BOOL (WINAPI *Fn47)(HPBUFFERARB pbuffer);
static PVOID volatile original47;
#ifdef CV_HOST_RESET_DIAGNOSTIC
#include "producer-reset.c.inc"
#endif
#ifdef CV_HOST_VIEWMODEL_APPLICATION
#include "producer-application.c.inc"
#endif

#ifdef CV_HOST_VIEWMODEL_APPLICATION
typedef struct {GLenum mode;GLint first;GLsizei count;} DrawArgs35;
static void dispatch35(void *argument){DrawArgs35 *a=argument;((Fn35)InterlockedCompareExchangePointer(&original35,NULL,NULL))(a->mode,a->first,a->count);}
#endif


#ifdef CV_HOST_VIEWMODEL_APPLICATION
typedef struct {GLenum mode;GLsizei count;GLenum type;const void *indices;} DrawArgs36;
static void dispatch36(void *argument){DrawArgs36 *a=argument;((Fn36)InterlockedCompareExchangePointer(&original36,NULL,NULL))(a->mode,a->count,a->type,a->indices);}
#endif
static HGLRC WINAPI forward0(HDC dc){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglCreateContext",0);uint64_t factory_token=factory_begin(dc);SetLastError(entry_error);HGLRC result=((Fn0)InterlockedCompareExchangePointer(&original0,NULL,NULL))(dc);DWORD original_error=GetLastError();factory_finish(factory_token,result);
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,0);CvContextLegacyCreation(observer,(uint64_t)(uintptr_t)result);report.created_contexts++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static HGLRC WINAPI forward1(HDC dc,HGLRC share,const int *attributes){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglCreateContextAttribsARB",1);uint64_t factory_token=factory_begin(dc);SetLastError(entry_error);HGLRC result=((Fn1)InterlockedCompareExchangePointer(&original1,NULL,NULL))(dc,share,attributes);DWORD original_error=GetLastError();factory_finish(factory_token,result);
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,(uint64_t)(uintptr_t)share);report.created_contexts++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward2(HDC dc,HGLRC context){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglMakeCurrent",2);SetLastError(entry_error);BOOL result=((Fn2)InterlockedCompareExchangePointer(&original2,NULL,NULL))(dc,context);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvMakeCurrent(observer,thread_id(),(uint64_t)(uintptr_t)context,result!=0);binding_update();sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward3(HDC dc,HDC read,HGLRC context){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglMakeContextCurrentARB",3);SetLastError(entry_error);BOOL result=((Fn3)InterlockedCompareExchangePointer(&original3,NULL,NULL))(dc,read,context);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvMakeCurrent(observer,thread_id(),(uint64_t)(uintptr_t)context,result!=0);binding_update();sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward4(HGLRC context){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglDeleteContext",4);SetLastError(entry_error);BOOL result=((Fn4)InterlockedCompareExchangePointer(&original4,NULL,NULL))(context);DWORD original_error=GetLastError();
#ifdef CV_HOST_RESET_DIAGNOSTIC
 if(result)reset_retire_context((uint64_t)(uintptr_t)context);
#endif

 AcquireSRWLockExclusive(&gate);if(observer){CvContextDelete(observer,(uint64_t)(uintptr_t)context,result!=0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward5(HGLRC first,HGLRC second){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglShareLists",5);SetLastError(entry_error);BOOL result=((Fn5)InterlockedCompareExchangePointer(&original5,NULL,NULL))(first,second);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvContextShare(observer,(uint64_t)(uintptr_t)first,(uint64_t)(uintptr_t)second,result!=0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static GLuint APIENTRY forward6(GLenum type){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glCreateShader",6);SetLastError(entry_error);GLuint result=((Fn6)InterlockedCompareExchangePointer(&original6,NULL,NULL))(type);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvShaderCreate(observer,thread_id(),result,type);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static void APIENTRY forward7(GLuint shader,GLsizei count,const char *const *strings,const GLint *lengths){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glShaderSource",7);SetLastError(entry_error);((Fn7)InterlockedCompareExchangePointer(&original7,NULL,NULL))(shader,count,strings,lengths);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){source_event(shader,count,strings,lengths);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward8(GLuint shader){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glCompileShader",8);SetLastError(entry_error);((Fn8)InterlockedCompareExchangePointer(&original8,NULL,NULL))(shader);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvShaderCompile(observer,thread_id(),shader);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward9(GLuint shader,GLenum pname,GLint *params){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glGetShaderiv",9);SetLastError(entry_error);((Fn9)InterlockedCompareExchangePointer(&original9,NULL,NULL))(shader,pname,params);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(pname==0x8b81&&params)CvShaderCompileResult(observer,thread_id(),shader,*params!=0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward10(GLuint shader){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDeleteShader",10);SetLastError(entry_error);((Fn10)InterlockedCompareExchangePointer(&original10,NULL,NULL))(shader);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvShaderDelete(observer,thread_id(),shader);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static GLuint APIENTRY forward11(void){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glCreateProgram",11);SetLastError(entry_error);GLuint result=((Fn11)InterlockedCompareExchangePointer(&original11,NULL,NULL))();DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramCreate(observer,thread_id(),result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static void APIENTRY forward12(GLuint program,GLuint shader){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glAttachShader",12);SetLastError(entry_error);((Fn12)InterlockedCompareExchangePointer(&original12,NULL,NULL))(program,shader);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramAttach(observer,thread_id(),program,shader,1);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward13(GLuint program,GLuint shader){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDetachShader",13);SetLastError(entry_error);((Fn13)InterlockedCompareExchangePointer(&original13,NULL,NULL))(program,shader);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramAttach(observer,thread_id(),program,shader,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward14(GLuint program){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glLinkProgram",14);SetLastError(entry_error);((Fn14)InterlockedCompareExchangePointer(&original14,NULL,NULL))(program);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramLink(observer,thread_id(),program);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward15(GLuint program,GLenum pname,GLint *params){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glGetProgramiv",15);SetLastError(entry_error);((Fn15)InterlockedCompareExchangePointer(&original15,NULL,NULL))(program,pname,params);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(pname==0x8b82&&params){CvProgramLinkResult(observer,thread_id(),program,*params!=0);
#ifdef CV_RELEASE_VIEWMODEL
 CvExecutableIdentity identity;int known=CvObserverExecutableIdentity(observer,thread_id(),program,&identity,sizeof(identity));CvProgramAuditLink(program,known?&identity:NULL,*params!=0);
#endif
 }sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward16(GLuint program){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glUseProgram",16);SetLastError(entry_error);((Fn16)InterlockedCompareExchangePointer(&original16,NULL,NULL))(program);DWORD original_error=GetLastError();GLint observed_program=program_after_use();
 AcquireSRWLockExclusive(&gate);if(observer){if(observed_program>=0)CvProgramUse(observer,thread_id(),(GLuint)observed_program);else lose_history();sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward17(GLuint program){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDeleteProgram",17);SetLastError(entry_error);((Fn17)InterlockedCompareExchangePointer(&original17,NULL,NULL))(program);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramDelete(observer,thread_id(),program);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward18(GLuint program,GLuint index,GLsizei size,GLsizei *length,GLint *count,GLenum *type,char *name){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glGetActiveUniform",18);SetLastError(entry_error);((Fn18)InterlockedCompareExchangePointer(&original18,NULL,NULL))(program,index,size,length,count,type,name);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(size>0&&name&&count&&type&&memchr(name,0,(size_t)size))CvMatrixInterface(observer,thread_id(),program,name,*type,*count);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static GLint APIENTRY forward19(GLuint program,const char *name){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glGetUniformLocation",19);SetLastError(entry_error);GLint result=((Fn19)InterlockedCompareExchangePointer(&original19,NULL,NULL))(program,name);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(name)CvUniformLocation(observer,thread_id(),program,name,result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static void APIENTRY forward20(GLint location,GLsizei count,const GLfloat *values){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glUniform4fv",20);SetLastError(entry_error);((Fn20)InterlockedCompareExchangePointer(&original20,NULL,NULL))(location,count,values);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvUniform4(observer,thread_id(),location,count,values);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward21(GLint location,GLfloat x,GLfloat y,GLfloat z,GLfloat w){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glUniform4f",21);SetLastError(entry_error);((Fn21)InterlockedCompareExchangePointer(&original21,NULL,NULL))(location,x,y,z,w);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){float values[4]={x,y,z,w};CvUniform4(observer,thread_id(),location,1,values);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward22(GLint location,GLsizei count,GLboolean transpose,const GLfloat *values){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glUniformMatrix4fv",22);SetLastError(entry_error);((Fn22)InterlockedCompareExchangePointer(&original22,NULL,NULL))(location,count,transpose,values);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvUniform4(observer,thread_id(),location,0,NULL);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward23(GLuint program,GLint location,GLsizei count,const GLfloat *values){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glProgramUniform4fv",23);SetLastError(entry_error);((Fn23)InterlockedCompareExchangePointer(&original23,NULL,NULL))(program,location,count,values);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramInvalidate(observer,thread_id(),program);report.coverage_incomplete=1;sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward24(GLuint program,GLenum format,const void *binary,GLsizei length){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glProgramBinary",24);SetLastError(entry_error);((Fn24)InterlockedCompareExchangePointer(&original24,NULL,NULL))(program,format,binary,length);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvProgramInvalidate(observer,thread_id(),program);
#ifdef CV_RELEASE_VIEWMODEL
 CvProgramAuditBinary(program);
#endif
 sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward25(GLenum target,GLuint framebuffer){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glBindFramebuffer",25);SetLastError(entry_error);((Fn25)InterlockedCompareExchangePointer(&original25,NULL,NULL))(target,framebuffer);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(target==0x8d40||target==0x8ca9)CvObserveState(observer,thread_id(),CV_STATE_FRAMEBUFFER,(int)framebuffer,0,0,0,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward26(GLenum target,GLuint framebuffer){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glBindFramebufferEXT",26);SetLastError(entry_error);((Fn26)InterlockedCompareExchangePointer(&original26,NULL,NULL))(target,framebuffer);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(target==0x8d40||target==0x8ca9)CvObserveState(observer,thread_id(),CV_STATE_FRAMEBUFFER,(int)framebuffer,0,0,0,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward27(GLint x,GLint y,GLsizei width,GLsizei height){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glViewport",27);SetLastError(entry_error);((Fn27)InterlockedCompareExchangePointer(&original27,NULL,NULL))(x,y,width,height);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_VIEWPORT,x,y,width,height,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward28(GLenum cap){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glEnable",28);SetLastError(entry_error);((Fn28)InterlockedCompareExchangePointer(&original28,NULL,NULL))(cap);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){cap_event(cap,1);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward29(GLenum cap){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDisable",29);SetLastError(entry_error);((Fn29)InterlockedCompareExchangePointer(&original29,NULL,NULL))(cap);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){cap_event(cap,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward30(GLenum function){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDepthFunc",30);SetLastError(entry_error);((Fn30)InterlockedCompareExchangePointer(&original30,NULL,NULL))(function);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_DEPTH_FUNCTION,(int)function,0,0,0,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward31(GLboolean flag){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDepthMask",31);SetLastError(entry_error);((Fn31)InterlockedCompareExchangePointer(&original31,NULL,NULL))(flag);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_DEPTH_WRITE,flag!=0,0,0,0,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward32(GLboolean r,GLboolean g,GLboolean b,GLboolean a){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glColorMask",32);SetLastError(entry_error);((Fn32)InterlockedCompareExchangePointer(&original32,NULL,NULL))(r,g,b,a);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_COLOR_WRITE,r!=0,g!=0,b!=0,a!=0,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward33(GLdouble value){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glClearDepth",33);SetLastError(entry_error);((Fn33)InterlockedCompareExchangePointer(&original33,NULL,NULL))(value);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_CLEAR_DEPTH,0,0,0,0,value);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward34(GLbitfield mask){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glClear",34);SetLastError(entry_error);((Fn34)InterlockedCompareExchangePointer(&original34,NULL,NULL))(mask);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvClear(observer,thread_id(),mask);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward35(GLenum mode,GLint first,GLsizei count){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDrawArrays",35);
#ifdef CV_HOST_RESET_DIAGNOSTIC
 ResetDraw reset_draw;reset_draw_before(&reset_draw,mode,count,0,NULL);
#endif
SetLastError(entry_error);
#ifdef CV_HOST_VIEWMODEL_APPLICATION
#ifdef CV_WEAPON_MESH_CAPTURE
 weapon_mesh_inspect(&reset_draw,mode,count,0,NULL,first);
#endif
#ifdef CV_FOREGROUND_POSE_SAMPLES
 foreground_pose_inspect(&reset_draw,mode,count,0,NULL,first);
#endif
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
 knife_preview_prepare(&reset_draw,mode,count,0,NULL,first);
#endif
 DrawArgs35 arguments={mode,first,count};application_dispatch(&reset_draw,dispatch35,&arguments,&arguments.count);
#else
 ((Fn35)InterlockedCompareExchangePointer(&original35,NULL,NULL))(mode,first,count);
#endif
DWORD original_error=GetLastError();
 
#ifdef CV_HOST_RESET_DIAGNOSTIC
 reset_draw_after(&reset_draw);
#ifdef CV_TRAINING_PREVIEW
 training_status(&reset_draw);
#endif
#else
 AcquireSRWLockExclusive(&gate);if(observer){draw_event();sync_health();}ReleaseSRWLockExclusive(&gate);
#endif

#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 AcquireSRWLockExclusive(&gate);submitted_record_draw(mode,count,0);ReleaseSRWLockExclusive(&gate);
#endif
call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward36(GLenum mode,GLsizei count,GLenum type,const void *indices){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glDrawElements",36);
#ifdef CV_HOST_RESET_DIAGNOSTIC
 ResetDraw reset_draw;reset_draw_before(&reset_draw,mode,count,type,indices);
#endif
SetLastError(entry_error);
#ifdef CV_HOST_VIEWMODEL_APPLICATION
#ifdef CV_WEAPON_MESH_CAPTURE
 weapon_mesh_inspect(&reset_draw,mode,count,type,indices,0);
#endif
#ifdef CV_FOREGROUND_POSE_SAMPLES
 foreground_pose_inspect(&reset_draw,mode,count,type,indices,0);
#endif
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
 knife_preview_prepare(&reset_draw,mode,count,type,indices,0);
#endif
 DrawArgs36 arguments={mode,count,type,indices};application_dispatch(&reset_draw,dispatch36,&arguments,&arguments.count);
#else
 ((Fn36)InterlockedCompareExchangePointer(&original36,NULL,NULL))(mode,count,type,indices);
#endif
DWORD original_error=GetLastError();
 
#ifdef CV_HOST_RESET_DIAGNOSTIC
 reset_draw_after(&reset_draw);
#ifdef CV_TRAINING_PREVIEW
 training_status(&reset_draw);
#endif
#else
 AcquireSRWLockExclusive(&gate);if(observer){draw_event();sync_health();}ReleaseSRWLockExclusive(&gate);
#endif

#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 AcquireSRWLockExclusive(&gate);submitted_record_draw(mode,count,1);ReleaseSRWLockExclusive(&gate);
#endif
call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward37(GLenum mode){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glBegin",37);SetLastError(entry_error);((Fn37)InterlockedCompareExchangePointer(&original37,NULL,NULL))(mode);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){draw_event();sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static void APIENTRY forward38(void){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glEnd",38);SetLastError(entry_error);((Fn38)InterlockedCompareExchangePointer(&original38,NULL,NULL))();DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static BOOL WINAPI forward39(HDC dc){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"SwapBuffers",39);SetLastError(entry_error);BOOL result=((Fn39)InterlockedCompareExchangePointer(&original39,NULL,NULL))(dc);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward40(HDC dc,UINT planes){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"wglSwapLayerBuffers",40);SetLastError(entry_error);BOOL result=((Fn40)InterlockedCompareExchangePointer(&original40,NULL,NULL))(dc,planes);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static void APIENTRY forward41(GLint x,GLint y,GLsizei width,GLsizei height){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"glScissor",41);SetLastError(entry_error);((Fn41)InterlockedCompareExchangePointer(&original41,NULL,NULL))(x,y,width,height);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){CvObserveState(observer,thread_id(),CV_STATE_SCISSOR_BOX,x,y,width,height,0);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);
}
static BOOL WINAPI forward42(HDC dc){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(1,"wglSwapBuffers",42);SetLastError(entry_error);BOOL result=((Fn42)InterlockedCompareExchangePointer(&original42,NULL,NULL))(dc);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static HGLRC WINAPI forward43(HDC dc,int plane){
 DWORD entry_error=GetLastError();uint64_t alias_token=factory_alias_begin(dc,plane);if(alias_token){SetLastError(entry_error);HGLRC result=((Fn43)InterlockedCompareExchangePointer(&original43,NULL,NULL))(dc,plane);DWORD original_error=GetLastError();factory_alias_finish(alias_token,result,43);SetLastError(original_error);return result;}unsigned lease=call_begin(0,"wglCreateLayerContext",43);SetLastError(entry_error);HGLRC result=((Fn43)InterlockedCompareExchangePointer(&original43,NULL,NULL))(dc,plane);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,0);if(plane==0)CvContextLegacyCreation(observer,(uint64_t)(uintptr_t)result);report.created_contexts++;}sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static HPBUFFERARB WINAPI forward44(HDC dc,int pixel,int width,int height,const int *attributes){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglCreatePbufferARB",44);SetLastError(entry_error);HPBUFFERARB result=((Fn44)InterlockedCompareExchangePointer(&original44,NULL,NULL))(dc,pixel,width,height,attributes);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){pbuffer_create(result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static HDC WINAPI forward45(HPBUFFERARB pbuffer){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglGetPbufferDCARB",45);SetLastError(entry_error);HDC result=((Fn45)InterlockedCompareExchangePointer(&original45,NULL,NULL))(pbuffer);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){pbuffer_dc(pbuffer,result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static int WINAPI forward46(HPBUFFERARB pbuffer,HDC dc){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglReleasePbufferDCARB",46);SetLastError(entry_error);int result=((Fn46)InterlockedCompareExchangePointer(&original46,NULL,NULL))(pbuffer,dc);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){pbuffer_release(pbuffer,dc,result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}
static BOOL WINAPI forward47(HPBUFFERARB pbuffer){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglDestroyPbufferARB",47);SetLastError(entry_error);BOOL result=((Fn47)InterlockedCompareExchangePointer(&original47,NULL,NULL))(pbuffer);DWORD original_error=GetLastError();
 AcquireSRWLockExclusive(&gate);if(observer){pbuffer_destroy(pbuffer,result);sync_health();}ReleaseSRWLockExclusive(&gate);call_end(lease);SetLastError(original_error);return result;
}typedef PROC(WINAPI *GetProcFn)(LPCSTR);
static PVOID volatile original_get_proc;
static PROC WINAPI forward_get_proc(LPCSTR name){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglGetProcAddress",48);SetLastError(entry_error);PROC result=((GetProcFn)InterlockedCompareExchangePointer(&original_get_proc,NULL,NULL))(name);DWORD original_error=GetLastError();call_end(lease);
 PROC forwarded=(PROC)CvProducerResolve(name,(FARPROC)result);SetLastError(original_error);return forwarded;
}
/* Windows x64 resolver addresses are type-erased ONLY for storage/return.
   Every invocation above uses its exact declared APIENTRY/WINAPI prototype. */
typedef struct {const char *name;PVOID volatile *original;PVOID wrapper;} Slot;
static Slot slots[]={
 {"wglCreateContext",&original0,(void*)forward0},
 {"wglCreateContextAttribsARB",&original1,(void*)forward1},
 {"wglMakeCurrent",&original2,(void*)forward2},
 {"wglMakeContextCurrentARB",&original3,(void*)forward3},
 {"wglDeleteContext",&original4,(void*)forward4},
 {"wglShareLists",&original5,(void*)forward5},
 {"glCreateShader",&original6,(void*)forward6},
 {"glShaderSource",&original7,(void*)forward7},
 {"glCompileShader",&original8,(void*)forward8},
 {"glGetShaderiv",&original9,(void*)forward9},
 {"glDeleteShader",&original10,(void*)forward10},
 {"glCreateProgram",&original11,(void*)forward11},
 {"glAttachShader",&original12,(void*)forward12},
 {"glDetachShader",&original13,(void*)forward13},
 {"glLinkProgram",&original14,(void*)forward14},
 {"glGetProgramiv",&original15,(void*)forward15},
 {"glUseProgram",&original16,(void*)forward16},
 {"glDeleteProgram",&original17,(void*)forward17},
 {"glGetActiveUniform",&original18,(void*)forward18},
 {"glGetUniformLocation",&original19,(void*)forward19},
 {"glUniform4fv",&original20,(void*)forward20},
 {"glUniform4f",&original21,(void*)forward21},
 {"glUniformMatrix4fv",&original22,(void*)forward22},
 {"glProgramUniform4fv",&original23,(void*)forward23},
 {"glProgramBinary",&original24,(void*)forward24},
 {"glBindFramebuffer",&original25,(void*)forward25},
 {"glBindFramebufferEXT",&original26,(void*)forward26},
 {"glViewport",&original27,(void*)forward27},
 {"glEnable",&original28,(void*)forward28},
 {"glDisable",&original29,(void*)forward29},
 {"glDepthFunc",&original30,(void*)forward30},
 {"glDepthMask",&original31,(void*)forward31},
 {"glColorMask",&original32,(void*)forward32},
 {"glClearDepth",&original33,(void*)forward33},
 {"glClear",&original34,(void*)forward34},
 {"glDrawArrays",&original35,(void*)forward35},
 {"glDrawElements",&original36,(void*)forward36},
 {"glBegin",&original37,(void*)forward37},
 {"glEnd",&original38,(void*)forward38},
 {"SwapBuffers",&original39,(void*)forward39},
 {"wglSwapLayerBuffers",&original40,(void*)forward40},
 {"glScissor",&original41,(void*)forward41},
 {"wglSwapBuffers",&original42,(void*)forward42},
 {"wglCreateLayerContext",&original43,(void*)forward43},
 {"wglCreatePbufferARB",&original44,(void*)forward44},
 {"wglGetPbufferDCARB",&original45,(void*)forward45},
 {"wglReleasePbufferDCARB",&original46,(void*)forward46},
 {"wglDestroyPbufferARB",&original47,(void*)forward47},
 {"wglGetProcAddress",&original_get_proc,(void*)forward_get_proc}

};
static int valid_proc(FARPROC p){return p&&p!=(FARPROC)1&&p!=(FARPROC)2&&p!=(FARPROC)3&&p!=(FARPROC)-1;}
static int read_or_irrelevant(const char *name){
 const char *safe[]={"glClearColor","glReadPixels","glReadBuffer","glPixelStorei","glPixelTransferf","glVertex3fv","glVertex3f","glEnableClientState","glDisableClientState","glVertexPointer","glFinish","glFlush","glIsEnabled","wglGetCurrentContext","wglGetCurrentDC",NULL};
 if(!strncmp(name,"glGet",5)||!strncmp(name,"glIs",4))return 1;
 for(unsigned i=0;safe[i];i++)if(!strcmp(name,safe[i]))return 1;
 return 0;
}

static CvResolvedSymbol symbols[512];static unsigned symbol_count,symbol_overflow;
static uint64_t symbol_calls[512];
static unsigned symbol_seen(const char *name,unsigned kind){
 size_t size=strnlen(name,96);if(!size||size>=96){symbol_overflow++;return 512;}
 for(unsigned i=0;i<symbol_count;i++)if(!strcmp(symbols[i].name,name)){symbols[i].requests++;return i;}
 if(symbol_count==512){symbol_overflow++;return 512;}
 unsigned index=symbol_count++;CvResolvedSymbol *entry=&symbols[index];memset(entry,0,sizeof(*entry));entry->kind=kind;entry->requests=1;memcpy(entry->name,name,size);return index;
}
static void call_seen(unsigned tag){if(tag<512){unsigned index=symbol_for_tag[tag];if(index<symbol_count)symbol_calls[index]++;}}
uint64_t CvProducerSymbolCalls(unsigned index){AcquireSRWLockShared(&gate);uint64_t value=index<symbol_count?symbol_calls[index]:0;ReleaseSRWLockShared(&gate);return value;}
int CvProducerOverlapGet(CvProducerOverlap *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=first_overlap;ReleaseSRWLockShared(&gate);return 1;}
int CvProducerConcurrencyGet(CvProducerConcurrency *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=concurrency;ReleaseSRWLockShared(&gate);return 1;}
int CvProducerConflictGet(CvProducerOverlap *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=first_conflict;ReleaseSRWLockShared(&gate);return 1;}
#ifdef CV_TYPED_EXTRA_CALLS
extern FARPROC CvExtraResolve(const char *name,FARPROC original,int *tag);
unsigned CvProducerExtraEnter(const char *name,unsigned tag){
 if(pixel_dispatch_alias(name)){AcquireSRWLockExclusive(&gate);report.calls++;call_seen(tag);ReleaseSRWLockExclusive(&gate);return UINT32_MAX;}
 unsigned lease=call_begin(1,name,tag);if(!read_or_irrelevant(name)){AcquireSRWLockExclusive(&gate);report.coverage_incomplete=1;ReleaseSRWLockExclusive(&gate);}return lease;
}
void CvProducerExtraLeave(unsigned lease){if(lease!=UINT32_MAX)call_end(lease);}
unsigned CvProducerExtraTargetEnter(const char *name,unsigned tag,unsigned target){
 unsigned lease=call_begin_target(1,name,tag,target);
 AcquireSRWLockExclusive(&gate);report.coverage_incomplete=1;ReleaseSRWLockExclusive(&gate);return lease;
}
#endif
unsigned CvProducerSymbolCount(void){AcquireSRWLockShared(&gate);unsigned n=symbol_count;ReleaseSRWLockShared(&gate);return n;}
unsigned CvProducerSymbolOverflow(void){AcquireSRWLockShared(&gate);unsigned n=symbol_overflow;ReleaseSRWLockShared(&gate);return n;}
int CvProducerSymbolGet(unsigned index,CvResolvedSymbol *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);int okay=index<symbol_count;if(okay)*out=symbols[index];ReleaseSRWLockShared(&gate);return okay;}

static FARPROC producer_resolve(const char *name,FARPROC original){
 if(!name||!valid_proc(original))return original;
 AcquireSRWLockExclusive(&gate);
 for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);i++)if(!strcmp(name,slots[i].name)){
#ifdef CV_RENDER_TRIM_PREVIEW
  trim_operation_for_tag[i]=CvTrimClassify(name);
#endif
  symbol_for_tag[i]=symbol_seen(name,1);
  domain_for_tag[i]=CvOverlapDomain(name);
  if((PVOID)original==slots[i].wrapper){ReleaseSRWLockExclusive(&gate);return original;}
  PVOID before=InterlockedCompareExchangePointer(slots[i].original,(PVOID)original,NULL);
  if(!before||before==(PVOID)original){ReleaseSRWLockExclusive(&gate);return (FARPROC)slots[i].wrapper;}
  report.pointer_conflicts++;report.coverage_incomplete=1;lose_history();ReleaseSRWLockExclusive(&gate);return original;
 }
#ifdef CV_TYPED_EXTRA_CALLS
 int extra_tag=0;FARPROC forwarded=CvExtraResolve(name,original,&extra_tag);
 if(extra_tag>=64&&extra_tag<512){symbol_for_tag[extra_tag]=symbol_seen(name,read_or_irrelevant(name)?2:3);domain_for_tag[extra_tag]=CV_OVERLAP_UNKNOWN;
#ifdef CV_RENDER_TRIM_PREVIEW
 trim_operation_for_tag[extra_tag]=CvTrimClassify(name);
#endif
 ReleaseSRWLockExclusive(&gate);return forwarded;}
 if(extra_tag==-1){report.pointer_conflicts++;report.coverage_incomplete=1;lose_history();ReleaseSRWLockExclusive(&gate);return original;}
#endif
 symbol_seen(name,read_or_irrelevant(name)?2:3);report.unwrapped_symbols++;if(!read_or_irrelevant(name))report.coverage_incomplete=1;
#ifdef CV_TRAINING_PREVIEW
 CvTrainingNote(name);
#endif
#ifdef CV_SERIAL_HOST_PREVIEW
 /* A raw callable cannot participate in submission coordination, even when its
    name looks read-only. Resolving it poisons history before returning it. */
 report.coverage_incomplete=1;lose_history();
#endif
 ReleaseSRWLockExclusive(&gate);return original;
}
FARPROC CvProducerResolve(const char *name,FARPROC original){
 DWORD saved=GetLastError();int independent=pixel_dispatch_alias(name)||(name&&!strcmp(name,"wglCreateLayerContext"));if(!independent)submission_enter();FARPROC result=producer_resolve(name,original);if(!independent)submission_leave();SetLastError(saved);return result;
}
static int producer_start(const CvObservedCatalog *catalog,size_t count){
 if(count>16||(!catalog&&count))return 0;
 AcquireSRWLockExclusive(&gate);if(observer||InterlockedCompareExchange(&active_calls,0,0)){ReleaseSRWLockExclusive(&gate);return 0;}
 if(!system_gl){wchar_t path[MAX_PATH];UINT size=GetSystemDirectoryW(path,MAX_PATH);if(!size||size+14>=MAX_PATH){ReleaseSRWLockExclusive(&gate);return 0;}wcscat(path,L"\\opengl32.dll");system_gl=LoadLibraryW(path);}
 if(!system_gl){ReleaseSRWLockExclusive(&gate);return 0;}
 actual_current=(CurrentFn)(void*)GetProcAddress(system_gl,"wglGetCurrentContext");if(!actual_current){ReleaseSRWLockExclusive(&gate);return 0;}
 actual_integer=(IntegerFn)(void*)GetProcAddress(system_gl,"glGetIntegerv");if(!actual_integer){ReleaseSRWLockExclusive(&gate);return 0;}
 CvObservedCatalog diagnostic[16];for(size_t i=0;i<count;i++){diagnostic[i]=catalog[i];diagnostic[i].transform_accepted=0;}
#ifdef CV_OWNED_APPLICATION_FIXTURE
 extern int CvOwnedFixtureCatalogAccepted(const CvObservedCatalog*,size_t);
 if(CvOwnedFixtureCatalogAccepted(catalog,count))for(size_t i=0;i<count;i++)diagnostic[i].transform_accepted=catalog[i].transform_accepted;
#endif
 observer=CvObserverCreate(diagnostic,count);if(!observer){ReleaseSRWLockExclusive(&gate);return 0;}
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 memset(&submitted_recorder,0,sizeof(submitted_recorder));submitted_draw_sequence=0;
#endif
 memset(active_records,0,sizeof(active_records));memset(&first_overlap,0,sizeof(first_overlap));memset(symbol_for_tag,0xff,sizeof(symbol_for_tag));memset(symbol_calls,0,sizeof(symbol_calls));memset(symbols,0,sizeof(symbols));symbol_count=symbol_overflow=0;memset(&report,0,sizeof(report));memset(bindings,0,sizeof(bindings));report.abi=1;report.read_only=1;report.recording=1;
 memset(domain_for_tag,0,sizeof(domain_for_tag));memset(&concurrency,0,sizeof(concurrency));memset(&first_conflict,0,sizeof(first_conflict));memset(pbuffers,0,sizeof(pbuffers));concurrency.abi=1;
#ifdef CV_CONTEXT_LOCAL_OVERLAP
 concurrency.policy_enabled=1;
#endif
#ifdef CV_SERIAL_HOST_PREVIEW
 concurrency.policy_enabled=2;
#endif
 /* Attaching after an existing context is already current is incomplete. */
 if(actual_current()){report.context_mismatches++;lose_history();report.coverage_incomplete=1;}
 InterlockedExchange(&recording_flag,1);
#ifdef CV_HOST_VIEWMODEL_APPLICATION
 application_start();
#endif
#ifdef CV_HOST_RESET_DIAGNOSTIC
 reset_start();
#endif
 ReleaseSRWLockExclusive(&gate);return 1;
}
int CvProducerStart(const CvObservedCatalog *catalog,size_t count){
 DWORD saved=GetLastError();submission_enter();int result=producer_start(catalog,count);submission_leave();SetLastError(saved);return result;
}
void CvProducerStop(void){submission_enter();AcquireSRWLockExclusive(&gate);
#ifdef CV_HOST_RESET_DIAGNOSTIC
 /* Native reentry must not free scopes held by its outer draw. The ordinary
    outside-driver stop waits for submission quiescence and can finish later. */
 if(submission_depth>1){lose_history();ReleaseSRWLockExclusive(&gate);submission_leave();return;}
 reset_stop();
#endif
 InterlockedExchange(&recording_flag,0);sync_health();
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 submitted_record_poll();CvSubmittedRecordStop(&submitted_recorder);CvObserverSubmittedEnd(observer);
#endif
 if(observer){CvObserverDestroy(observer);observer=NULL;}report.recording=0;ReleaseSRWLockExclusive(&gate);submission_leave();}
int CvProducerReportGet(CvProducerReport *output,size_t bytes){if(!output||bytes!=sizeof(*output))return 0;AcquireSRWLockExclusive(&gate);sync_health();*output=report;ReleaseSRWLockExclusive(&gate);return 1;}
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
int CvProducerSubmittedBegin(uint64_t duration){
 DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);sync_health();uint64_t now=GetTickCount64();
 if(submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE&&observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete&&duration&&duration<=12500&&now<=UINT64_MAX-duration)okay=CvObserverSubmittedBegin(observer,now,now+duration);
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
void CvProducerSubmittedEnd(void){DWORD saved=GetLastError();submission_enter();AcquireSRWLockExclusive(&gate);if(submitted_recorder.report.status==CV_SUBMITTED_ACTIVE)CvSubmittedRecordCancel(&submitted_recorder);CvObserverSubmittedEnd(observer);ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);}
int CvProducerSubmittedRead(CvSubmittedSnapshot *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);
 if(observer&&actual_current)verify_current(actual_current());sync_health();
 if(observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete)okay=CvObserverSubmittedRead(observer,thread_id(),GetTickCount64(),out);
 else CvObserverSubmittedEnd(observer);
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
int CvProducerSubmittedRecordBegin(uint64_t request,uint64_t duration){
 DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();uint64_t now=GetTickCount64();
 if(observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete&&request>submitted_recorder.last_request&&duration&&duration<=12500&&now<=UINT64_MAX-duration&&submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE&&CvObserverSubmittedBegin(observer,now,now+duration)){
  okay=CvSubmittedRecordArm(&submitted_recorder,GetCurrentProcessId(),request,now,now+duration);if(!okay)CvObserverSubmittedEnd(observer);
 }
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
int CvProducerSubmittedRecordReport(uint64_t request,CvSubmittedRecordReport *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));DWORD saved=GetLastError();int okay=0;AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();
 if(request&&request==submitted_recorder.report.request){*out=submitted_recorder.report;okay=1;}
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);return okay;
}
unsigned CvProducerSubmittedRecordDrain(uint64_t request,CvSubmittedRecord *out,size_t bytes){
 if(!out||!bytes||bytes%sizeof(*out)||bytes/sizeof(*out)>CV_SUBMITTED_DRAIN)return 0;
 DWORD saved=GetLastError();unsigned n;AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();
 n=CvSubmittedRecordDrain(&submitted_recorder,GetCurrentProcessId(),request,out,(unsigned)(bytes/sizeof(*out)));
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);return n;
}
void CvProducerSubmittedRecordCancel(uint64_t request){
 DWORD saved=GetLastError();AcquireSRWLockExclusive(&gate);
 if(request&&request==submitted_recorder.report.request){CvSubmittedRecordCancel(&submitted_recorder);CvObserverSubmittedEnd(observer);}
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);
}
#endif
/* Private seam used by the owned import-binder mechanism test. */
int CvProducerAcceptModule(HMODULE module){return module&&module==system_gl;}
