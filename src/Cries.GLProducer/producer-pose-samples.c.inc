/* Explicit lease only. Runs before original submission, outside metadata gate.
   Captures eight position samples, not an action classifier or replacement. */
#include "foreground_channel.h"
typedef struct {CvExecutableIdentity identity;uint64_t context,recursive,request,deadline;} PoseOwner;
static int pose_owner_valid(void *value){
 PoseOwner *p=value;if(!p||!CvForegroundChannelPoseLease(p->request,p->deadline)||p->context!=(uint64_t)(uintptr_t)actual_current()||CvProgramAuditTextureDeadline()||CvProgramAuditTrimDeadline()||CvProgramAuditCensusDeadline())return 0;
 uint64_t deadline=0,request=0;if(CvMeshChannelRequest(&deadline,&request)&&deadline)return 0;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity actual={0};
 int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&
  !report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&p->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&
  CvObserverExecutableIdentity(observer,thread_id(),0,&actual,sizeof(actual))&&!memcmp(&actual,&p->identity,sizeof(actual));
 ReleaseSRWLockExclusive(&gate);return okay;
}
static void foreground_pose_inspect(ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 DWORD error=GetLastError();if(!d||mode!=GL_TRIANGLES||count<3||!d->application_candidate||!d->training_qualified||
  (d->request.facts.role!=CV_WEAPON&&d->request.facts.role!=CV_ARMS)||d->request.facts.current_framebuffer||InterlockedCompareExchange(&application_faulted,0,0))goto done;
 uint64_t request=0,deadline=0;AcquireSRWLockExclusive(&gate);
 int wanted=CvForegroundChannelPoseRequest(&d->executable,&d->request.facts,&request,&deadline);ReleaseSRWLockExclusive(&gate);if(!wanted)goto done;
 d->pose_sample.reason=CV_MESH_REQUEST;
 ResetContext *c=reset_context(&d->executable);if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 PoseOwner owner={d->executable,c->handle,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0),request,deadline};if(!pose_owner_valid(&owner))goto done;
 if(c->gl.enabled(GL_DEBUG_OUTPUT)||c->gl.enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS))goto done;
 PFNGLGETATTRIBLOCATIONPROC attribute=(PFNGLGETATTRIBLOCATIONPROC)reset_proc("glGetAttribLocation");if(!attribute)goto done;
 AcquireSRWLockExclusive(&gate);unsigned legacy=observer&&CvObserverHealthy(observer)&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 CvMeshRequest input={c->handle,d->executable.identity.program,mode,(uint32_t)count,type,(uint64_t)(uintptr_t)indices,first,
  attribute(d->executable.identity.program,"in_POSITION0"),attribute(d->executable.identity.program,"in_TEXCOORD0"),pose_owner_valid,&owner,legacy};
 CvPoseGl gl={0};gl.mesh=(CvMeshGl){actual_current,c->gl.integer,c->gl.enabled,(PFNGLGETVERTEXATTRIBIVPROC)reset_proc("glGetVertexAttribiv"),
  (PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"),
  (PFNGLGETNAMEDBUFFERPARAMETERIVPROC)reset_proc("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)reset_proc("glGetNamedBufferParameteri64v"),
  (PFNGLGETNAMEDBUFFERSUBDATAPROC)reset_proc("glGetNamedBufferSubData")};
 gl.program_i=c->gl.program_i;gl.active_uniform=c->gl.active_uniform;gl.uniform_location=c->gl.uniform_location;gl.uniform_f=c->gl.uniform_f;
 CvPoseRead(&gl,&input,&d->pose_sample);
done:SetLastError(error);
}
