/* Actual proxy draw transaction join. The ordinary catalog remains diagnostic
   and presentation unknown; settings never manufacture eligibility. The owned
   fixture build has a separate baked-image admission policy, not game policy. */
#if !defined(CV_HOST_RESET_DIAGNOSTIC) || !defined(CV_SERIAL_HOST_PREVIEW)
#error Application join requires reset evidence and relevant submission scope
#endif
#include <stdio.h>
#if defined(CV_CS_KNIFE_RIG_PREVIEW) || defined(CV_KNIFE_MODEL_PREVIEW)
#include "knife_rig_relation.h"
#endif
#ifdef CV_RELEASE_VIEWMODEL
#include "producer-render-inspect.c.inc"
#endif
typedef struct {uint32_t abi,linked,owned_admitted,faulted;uint64_t observed,planned,applied,restored,drawn,state_refused;} ApplicationReport;
static volatile LONG application_faulted;
static volatile LONG64 application_observed,application_planned,application_applied,application_restored,application_drawn,application_state_refused;
#ifdef CV_OWNED_APPLICATION_FIXTURE
extern int CvOwnedFixtureAdmitted(void);
CV_API int CvProducerOwnedPresentation(unsigned mode){
 if(mode>CV_MODE_MENU||!CvOwnedFixtureAdmitted())return 0;DWORD saved=GetLastError();submission_enter();AcquireSRWLockExclusive(&gate);
 HGLRC context=actual_current?actual_current():NULL;verify_current(context);
 int okay=observer&&CvObserverHealthy(observer)&&context&&CvObserverContextGroup(observer,(uint64_t)(uintptr_t)context);
 if(okay)CvPresentation(observer,thread_id(),mode);ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
#endif
int CvProducerApplicationReportGet(void *output,size_t bytes){
 ApplicationReport *out=output;if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));out->abi=1;out->linked=1;out->faulted=(uint32_t)InterlockedCompareExchange(&application_faulted,0,0);
#ifdef CV_OWNED_APPLICATION_FIXTURE
 out->owned_admitted=CvOwnedFixtureAdmitted();
#endif
#define APP_COUNT(field) out->field=(uint64_t)InterlockedCompareExchange64(&application_##field,0,0)
 APP_COUNT(observed);APP_COUNT(planned);APP_COUNT(applied);APP_COUNT(restored);APP_COUNT(drawn);APP_COUNT(state_refused);
#undef APP_COUNT
 return 1;
}
static void application_start(void){
#ifdef CV_RENDER_TRIM_PREVIEW
 CvTrimReset(&render_trim);
 CvTrimWriteCacheReset(&trim_write_cache);
#endif
 InterlockedExchange(&application_faulted,0);InterlockedExchange64(&application_observed,0);InterlockedExchange64(&application_planned,0);InterlockedExchange64(&application_applied,0);InterlockedExchange64(&application_restored,0);InterlockedExchange64(&application_drawn,0);InterlockedExchange64(&application_state_refused,0);
#ifdef CV_OWNED_APPLICATION_FIXTURE
 if(CvOwnedFixtureAdmitted())report.read_only=0;
#endif
}
/* Metadata only; called with producer gate held. Role is an observed source
   catalog annotation. The consumer independently derives every normal fact. */
static int application_observe(ResetDraw *d){
#ifdef CV_RELEASE_VIEWMODEL
 CvProgramCatalogRefresh(observer);
 CvProgramDiagnostic program_diagnostic;if(CvObserverDiagnosticProgram(observer,thread_id(),&program_diagnostic,sizeof(program_diagnostic)))CvProgramAuditDraw(&program_diagnostic);
#endif
#ifdef CV_TRAINING_PREVIEW
 int armed=CvTrainingRefresh();
#endif
 unsigned role=CvObserverCurrentRole(observer,thread_id());
#if defined(CV_CS_KNIFE_RIG_PREVIEW) || defined(CV_KNIFE_MODEL_PREVIEW)
 /* The CS rig carries its own reviewed identity table. A weapon skin whose
    material shader is absent from the FOV catalog is still a legitimate
    viewmodel draw for the rig, so resolve it here; otherwise the candidate and
    ready flags never become true and the whole CS path stays dormant. */
 if(role!=CV_WEAPON&&role!=CV_ARMS){
  if(CvKnifeRigKnifeSource(&d->executable))role=CV_WEAPON;
  else if(CvKnifeRigArmSource(&d->executable))role=CV_ARMS;
 }
#endif
 if(role!=CV_WEAPON&&role!=CV_ARMS)return 0;
 d->application_candidate=1;InterlockedIncrement64(&application_observed);CvProfileSnapshot profile;CvResult result;float output[16];
 if(!CvProfileRead(&profile,sizeof(profile)))return 1;d->request.settings=profile.settings;
#ifdef CV_TRAINING_PREVIEW
 (void)output;d->training_revision=CvTrainingRevision();
 d->camera_reason=CvObserveCandidateFacts(observer,thread_id(),&d->request.facts,&result)?CvTrainingCameraReason(&d->request.facts,&d->executable,&d->camera_metrics):9;
#if defined(CV_CS_KNIFE_RIG_PREVIEW) || defined(CV_KNIFE_MODEL_PREVIEW)
 /* A skin whose material shader is absent from the FOV catalog is never
    "confirmed", so CvObserveCandidateFacts zeroes every fact (viewport and
    candidate VP included) and the rig would build its player at width 0.
    Backfill ONLY the observed geometry/camera facts from the catalog-independent
    diagnostic snapshot. Role is kept from the reviewed CS table; verified flags
    stay 0 and camera_reason/training_qualified keep reporting the refusal, so
    FOV application never admits this draw. */
 if(d->camera_reason==9){
  CvProgramDiagnostic fallback;
  if(CvObserverDiagnosticProgram(observer,thread_id(),&fallback,sizeof(fallback))&&(fallback.flags&4)&&fallback.facts.current_viewport[2]>0&&fallback.facts.current_viewport[3]>0){
   unsigned keep=d->request.facts.role?d->request.facts.role:role;
   d->request.facts=fallback.facts;d->request.facts.role=keep;d->request.facts.verified_flags=0;
   d->request.settings=profile.settings;
  }
 }
#endif
 d->training_qualified=d->camera_reason==0;
 d->application_ready=armed&&profile.settings.enabled&&d->training_qualified&&!InterlockedCompareExchange(&application_faulted,0,0);
#else
 d->application_ready=CvObserveDraw(observer,thread_id(),&profile.settings,output,&result,&d->request.facts)&&!InterlockedCompareExchange(&application_faulted,0,0);
#endif
 return 1;
}
static int application_interface(ResetContext *c,ResetProgram *p,GLuint program){
 if(p->application_prepared)return 1;GLint linked=0,count=-1;c->gl.program_i(program,GL_LINK_STATUS,&linked);c->gl.program_i(program,GL_ACTIVE_UNIFORMS,&count);if(!linked||count<1||count>4096)return 0;unsigned found=0;
 for(GLint i=0;i<count;i++){
  char name[128]={0};GLsizei length=-1;GLint size=-1;GLenum type=0;c->gl.active_uniform(program,(GLuint)i,sizeof(name),&length,&size,&type,name);
  if(length<1||length>=(GLsizei)sizeof(name)||name[length])return 0;
  if(!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP")||!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP[0]")){if(found++||type!=GL_FLOAT_VEC4||size!=4)return 0;}
 }
 if(found!=1)return 0;
 for(unsigned i=0;i<4;i++){char name[96];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);p->locations[i]=c->gl.uniform_location(program,name);if(p->locations[i]<0)return 0;for(unsigned j=0;j<i;j++)if(p->locations[j]==p->locations[i])return 0;}
 p->application_prepared=1;return 1;
}
static int application_state(ResetContext *c,const CvFacts *facts){
 CvResetGl *g=&c->gl;GLint value=-1,viewport[4]={-1,-1,-1,-1},color[4]={-1,-1,-1,-1},box[4]={-1,-1,-1,-1};
 /* Even asynchronous debug output can call back on the owner thread. Refuse
    any enabled debug-output path BEFORE uploading a temporary matrix. */
 if(g->enabled(GL_DEBUG_OUTPUT)||g->enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){
#ifdef CV_TRAINING_PREVIEW
  /* A default NULL callback cannot reenter. Unknown callback setter resolution
     already revokes the cold-start history. Never disable a host callback. */
  void (APIENTRY *pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");
  void *callback=(void*)(uintptr_t)1;if(!pointer)return 0;pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)return 0;
#else
  return 0;
#endif
 }
 if(c->caps.profile==2){g->integer(GL_RENDER_MODE,&value);if(value!=GL_RENDER)return 0;}g->integer(GL_DRAW_FRAMEBUFFER_BINDING,&value);if(value)return 0;
 g->integer(GL_VIEWPORT,viewport);g->integer(GL_COLOR_WRITEMASK,color);int depth_only=(facts->verified_flags&CV_DEPTH_ONLY_PASS)!=0,expected_color=depth_only?0:1;
 if(depth_only&&(facts->verified_flags&CV_COLOR_ONLY_PASS))return 0;
 if(memcmp(viewport,facts->current_viewport,sizeof(viewport))||color[0]!=expected_color||color[1]!=expected_color||color[2]!=expected_color||color[3]!=expected_color||!g->enabled(GL_DEPTH_TEST))return 0;
 int color_pass=(facts->verified_flags&CV_COLOR_ONLY_PASS)!=0;g->integer(GL_DEPTH_FUNC,&value);if(value!=((facts->verified_flags&CV_LESS_DEPTH_TEST)?GL_LESS:GL_LEQUAL))return 0;g->integer(GL_DEPTH_WRITEMASK,&value);if(value!=(color_pass?0:1))return 0;
 if(g->enabled(GL_SCISSOR_TEST)){g->integer(GL_SCISSOR_BOX,box);if(box[0]>viewport[0]||box[1]>viewport[1]||box[2]<0||box[3]<0||(int64_t)box[0]+box[2]<(int64_t)viewport[0]+viewport[2]||(int64_t)box[1]+box[3]<(int64_t)viewport[1]+viewport[3])return 0;}
 return drawable_contains(g->draw_dc(),viewport);
}
/* Raw driver queries, outside metadata gate, inside the actual outer scope. */
#if defined(CV_CS_KNIFE_RIG_PREVIEW)
/* The CS rig only needs the four MatrixVP uniform locations to read the live VP.
   A skin whose shader is not catalog-confirmed never reaches application_prepare
   (application_ready stays false), so its request.locations used to stay zero and
   all four uniform reads hit location 0. Resolve them here with the same strict
   interface check, WITHOUT any FOV-application state check. Unresolved locations
   are poisoned (-1) so the rig refuses instead of reading the wrong uniform. */
static void cs_rig_locations(ResetDraw *d){
 ResetContext *c=reset_context(&d->executable);CvProgramGate *resource=c?reset_program(&d->executable):NULL;ResetProgram *program=NULL;
 for(unsigned i=0;i<4;i++)d->request.locations[i]=-1;
 if(resource)for(unsigned i=0;i<64;i++)if(reset_programs[i].gate==resource){program=&reset_programs[i];break;}
 if(!c||!program||!application_interface(c,program,d->executable.identity.program))return;
 memcpy(d->request.locations,program->locations,sizeof(program->locations));
}
#endif
static void application_prepare(ResetDraw *d){
 ResetContext *c=reset_context(&d->executable);CvProgramGate *resource=c?reset_program(&d->executable):NULL;ResetProgram *program=NULL;
 if(resource)for(unsigned i=0;i<64;i++)if(reset_programs[i].gate==resource){program=&reset_programs[i];break;}
 if(!c||!program||!application_interface(c,program,d->executable.identity.program)||!application_state(c,&d->request.facts))goto refuse;
 d->draw_gl=(CvDrawGl){c->gl.current,c->gl.integer,c->gl.uniform_f,(void(APIENTRY*)(GLint,GLsizei,const GLfloat*))reset_proc("glUniform4fv"),(void(APIENTRY*)(GLenum))reset_proc("glFrontFace")};if(!d->draw_gl.uniform4)goto refuse;
 d->request.gate=resource;d->request.context=c->handle;d->request.share_group=d->executable.identity.share_group;d->request.program=d->executable.identity.program;memcpy(d->request.locations,program->locations,sizeof(program->locations));
 AcquireSRWLockExclusive(&gate);int healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1; 
#ifdef CV_TRAINING_PREVIEW
 CvExecutableIdentity current;healthy=healthy&&InterlockedCompareExchange(&active_calls,0,0)==1&&!context_factory.active&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&d->executable,sizeof(current));
#endif
 ReleaseSRWLockExclusive(&gate);if(!healthy)goto refuse;
#ifdef CV_TRAINING_PREVIEW
 CvProgramPermit proof={0};int exclusive=CvProgramGateEnter(resource,CV_GATE_READ,1,&proof);
 if(exclusive){exclusive=CvProgramGateMatches(&proof,d->executable.identity.share_group,d->executable.identity.program_generation,d->executable.identity.link_generation);CvProgramGateLeave(&proof);}
 if(!exclusive||!d->training_qualified||!CvTrainingRefresh()||CvTrainingRevision()!=d->training_revision)goto refuse;
 /* Source+camera+full-reset and actual serialized scope are always required.
    Release has a renewable controller lease, not a semantic game-mode claim.
    CV_GAMEPLAY is the legacy planner's presentation gate: in release it means
    this individual draw has the verified normal first-person camera relation.
    No frame, menu, arbitrary shader or future draw inherits this permission. */
 d->request.facts.verified_flags|=CV_IDENTITY;
 d->request.facts.verified_flags|=CV_GAMEPLAY;
 d->request.facts.verified_flags|=CV_EXCLUSIVE_UNIFORM;
#endif
 return;
refuse:d->application_ready=0;InterlockedIncrement64(&application_state_refused);
}
static void application_dispatch_core(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
 DWORD saved=GetLastError();
#if defined(CV_RENDER_TRIM_PREVIEW) && !defined(CV_LOCAL_MATERIAL_PREVIEW)
 if(count&&*count>0&&!InterlockedCompareExchange(&application_faulted,0,0)&&render_trim_try(d)){GLsizei original=*count;*count=0;SetLastError(saved);dispatch(argument);DWORD after=GetLastError();*count=original;InterlockedIncrement64(&application_drawn);SetLastError(after);return;}
#else
 (void)count;
#endif
 if(!d->application_ready||InterlockedCompareExchange(&application_faulted,0,0)){SetLastError(saved);dispatch(argument);InterlockedIncrement64(&application_drawn);return;}
 CvApplyReport applied;SetLastError(saved);CvApplyDraw(&d->request,&d->draw_gl,dispatch,argument,&applied);DWORD after=GetLastError();
 if(applied.planned){InterlockedIncrement64(&application_planned);AcquireSRWLockExclusive(&gate);report.write_plans++;ReleaseSRWLockExclusive(&gate);}
 if(applied.drawn)InterlockedIncrement64(&application_drawn);if(applied.applied)InterlockedIncrement64(&application_applied);if(applied.restored)InterlockedIncrement64(&application_restored);
#ifdef CV_TRAINING_PREVIEW
 d->training_applied=applied.applied&&applied.restored;d->apply_reason=applied.reason;d->draw_restored=applied.restored;if(applied.applied){AcquireSRWLockExclusive(&gate);report.read_only=0;ReleaseSRWLockExclusive(&gate);}
#endif
 if(!applied.drawn||applied.poisoned||(applied.applied&&!applied.restored)){InterlockedExchange(&application_faulted,1);AcquireSRWLockExclusive(&gate);lose_history();ReleaseSRWLockExclusive(&gate);}
 /* No unprotected fallback on a partial-upload/restore/routing fault. The
    explicit fault is for the owning host to stop its renderer/session. Actual
    game admission and owning-host fault handling are not provided by a fixture. */
 SetLastError(after);
}
#ifdef CV_LOCAL_MATERIAL_PREVIEW
#include "producer-local-material.c.inc"
#endif
#ifdef CV_WEAPON_MESH_CAPTURE
#include "producer-mesh-capture.c.inc"
#endif
#ifdef CV_FOREGROUND_POSE_SAMPLES
#include "producer-pose-samples.c.inc"
#endif
#ifdef CV_KNIFE_MODEL_PREVIEW
#include "producer-knife-preview.c.inc"
#elif defined(CV_CS_KNIFE_RIG_PREVIEW)
#include "producer-cs-knife-rig.c.inc"
#endif
static void application_dispatch(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
#ifdef CV_RELEASE_VIEWMODEL
 render_texture_inspect(d);
#endif
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
 if(knife_preview_dispatch(d,dispatch,argument,count))return;
#endif
#ifdef CV_LOCAL_MATERIAL_PREVIEW
 if(local_material_dispatch(d,dispatch,argument,count))return;
#endif
 application_dispatch_core(d,dispatch,argument,count);
}
#ifdef CV_TRAINING_PREVIEW
#ifdef CV_FOREGROUND_BATCH_TRACE
#include "foreground_channel.h"
#endif
static void training_status(ResetDraw *d){
 if(d->application_candidate)CvTrainingRecord(1,d->executable.identity.program,d->executable.identity.context_generation,d->camera_reason,&d->request.facts,&d->camera_metrics,d->training_applied,d->draw_restored,d->apply_reason);
 else if((d->generic_refusal&15)==1)CvTrainingRecord(2,d->executable.identity.program,d->executable.identity.context_generation,d->generic_refusal,&d->request.facts,&d->camera_metrics,0,0,0);
 int armed=CvTrainingRefresh();AcquireSRWLockExclusive(&gate);sync_health();int healthy=observer&&CvObserverHealthy(observer)&&!report.history_lost&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches;unsigned failure=CvObserverLossReason(observer);
#ifdef CV_FOREGROUND_BATCH_TRACE
#ifdef CV_FOREGROUND_POSE_SAMPLES
 CvForegroundChannelDrawPose(healthy?&d->executable:NULL,healthy?&d->request.facts:NULL,d->diagnostic_mode,d->diagnostic_count,d->diagnostic_indexed,healthy&&d->training_qualified&&!InterlockedCompareExchange(&application_faulted,0,0)&&(!d->training_applied||d->draw_restored),&d->pose_sample);
#else
 CvForegroundChannelDraw(healthy?&d->executable:NULL,healthy?&d->request.facts:NULL,d->diagnostic_mode,d->diagnostic_count,d->diagnostic_indexed,healthy&&d->training_qualified&&!InterlockedCompareExchange(&application_faulted,0,0)&&(!d->training_applied||d->draw_restored));
#endif
#endif
 ReleaseSRWLockExclusive(&gate);
 int faulted=InterlockedCompareExchange(&application_faulted,0,0)?2:(!healthy?1:0);
 uint64_t detail_flags=d->request.facts.verified_flags|((uint64_t)(uint32_t)CvResetLastProfile()<<32);
#ifdef CV_RELEASE_VIEWMODEL
 uint64_t recoveries=CvObserverCameraRecoveries(observer);detail_flags|=(recoveries>0x3fffffu?0x3fffffu:recoveries)<<10;
#endif
 CvTrainingDetails(InterlockedCompareExchange64(&reset_source_draws,0,0),InterlockedCompareExchange64(&reset_packet_reads,0,0),InterlockedCompareExchange64(&reset_rejected,0,0),InterlockedCompareExchange64(&reset_calibrations,0,0),InterlockedCompareExchange64(&reset_refused_contexts,0,0),InterlockedCompareExchange(&reset_reject_stage,0,0),InterlockedCompareExchange64(&reset_scene_references,0,0),detail_flags);
 CvTrainingCacheHits(InterlockedCompareExchange64(&reset_cache_hits,0,0),CvObserverResetFailure(observer));
 CvTrainingPublish(healthy,faulted,faulted?(0x20000u|failure):(armed?(d->training_qualified?0:CV_BAD_CAMERA):CV_NOT_GAMEPLAY),
  InterlockedCompareExchange64(&application_applied,0,0),InterlockedCompareExchange64(&application_restored,0,0),InterlockedCompareExchange64(&application_state_refused,0,0),InterlockedCompareExchange64(&application_observed,0,0),InterlockedCompareExchange64(&reset_coverage_events,0,0),d->training_qualified,d->training_applied);
}
#endif
