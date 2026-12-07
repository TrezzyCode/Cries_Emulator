/* One explicitly leased, exact-material submitted primitive. No draws/GL state
   are changed. Disabled/completed requests perform no clock or GL query. */
#include "mesh_channel.h"
static uint64_t mesh_request_seen,mesh_finished,mesh_attempt_tick;static unsigned mesh_attempts;
typedef struct {CvExecutableIdentity identity;uint64_t context,recursive,deadline,request;} MeshOwner;
static int mesh_owner_valid(void *value){
 MeshOwner *o=value;uint64_t deadline=0,request=0,now=GetTickCount64();
 if(!CvMeshChannelRequest(&deadline,&request)||deadline!=o->deadline||request!=o->request||now>=deadline||deadline-now>15000||o->context!=(uint64_t)(uintptr_t)actual_current()||CvProgramAuditTextureDeadline()||CvProgramAuditTrimDeadline()||CvProgramAuditCensusDeadline())return 0;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;
 int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&o->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&o->identity,sizeof(current));
 ReleaseSRWLockExclusive(&gate);return okay;
}
static void weapon_mesh_inspect(ResetDraw *draw,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 uint64_t deadline=0,request=0;if(!CvMeshChannelRequest(&deadline,&request)||request==mesh_finished)return;
 DWORD saved=GetLastError();uint64_t now=GetTickCount64();
 if(request!=mesh_request_seen){mesh_request_seen=request;mesh_attempts=0;mesh_attempt_tick=0;}
 if(now>=deadline||deadline-now>15000){mesh_finished=request;goto done;}
 if(!draw||mode!=GL_TRIANGLES||count<=0||!draw->application_candidate||!draw->training_qualified||draw->request.facts.role!=CV_WEAPON||draw->request.facts.current_framebuffer||InterlockedCompareExchange(&application_faulted,0,0))goto done;
 if(mesh_attempts>=8||now-mesh_attempt_tick<100)goto done;mesh_attempts++;mesh_attempt_tick=now;
 ResetContext *c=reset_context(&draw->executable);if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 if(c->gl.enabled(GL_DEBUG_OUTPUT)||c->gl.enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){
  void(APIENTRY *pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *callback=(void*)1;if(!pointer)goto done;pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)goto done;
 }
 MeshOwner owner={draw->executable,c->handle,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0),deadline,request};if(!mesh_owner_valid(&owner))goto done;
 GLint location=c->gl.uniform_location(draw->executable.identity.program,"_MainTex"),unit=-1,texture=0;
 PFNGLGETUNIFORMIVPROC uniform=(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv");if(location<0||!uniform)goto done;uniform(draw->executable.identity.program,location,&unit);if(unit!=0)goto done;c->gl.integer_i(GL_TEXTURE_BINDING_2D,0,&texture);if(texture<1)goto done;
 CvTextureReadGl tex={c->gl.integer,(PFNGLGETTEXTURELEVELPARAMETERIVPROC)reset_proc("glGetTextureLevelParameteriv"),(PFNGLGETTEXTUREIMAGEPROC)reset_proc("glGetTextureImage")};if(!tex.level||!tex.image)goto done;
 CvTexturePreview preview;if(!CvRenderTextureRead(&tex,(GLuint)texture,&preview))goto done;preview.program=draw->executable.identity.program;preview.unit=0;
 CvRenderTrim seed;CvTrimReset(&seed);if(!CvLocalMaterialSeed(&seed,&draw->executable,&preview,now)||!mesh_owner_valid(&owner))goto done;
 GLint transform_location=c->gl.uniform_location(draw->executable.identity.program,"_MainTex_ST");float transform[4]={NAN,NAN,NAN,NAN};if(transform_location<0)goto done;c->gl.uniform_f(draw->executable.identity.program,transform_location,transform);for(unsigned j=0;j<4;j++)if(!isfinite(transform[j])||fabsf(transform[j])>1000000.0f)goto done;
 PFNGLGETATTRIBLOCATIONPROC attribute=(PFNGLGETATTRIBLOCATIONPROC)reset_proc("glGetAttribLocation");if(!attribute)goto done;
 AcquireSRWLockExclusive(&gate);unsigned legacy=observer&&CvObserverHealthy(observer)&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 CvMeshRequest input={c->handle,draw->executable.identity.program,mode,(uint32_t)count,type,(uint64_t)(uintptr_t)indices,first,attribute(draw->executable.identity.program,"in_POSITION0"),attribute(draw->executable.identity.program,"in_TEXCOORD0"),mesh_owner_valid,&owner,legacy};
 CvMeshGl gl={actual_current,c->gl.integer,c->gl.enabled,(PFNGLGETVERTEXATTRIBIVPROC)reset_proc("glGetVertexAttribiv"),(PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"),(PFNGLGETNAMEDBUFFERPARAMETERIVPROC)reset_proc("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)reset_proc("glGetNamedBufferParameteri64v"),(PFNGLGETNAMEDBUFFERSUBDATAPROC)reset_proc("glGetNamedBufferSubData")};
 CvMeshSnapshot result={0};CvMeshRead(&gl,&input,&result);
 if(mesh_owner_valid(&owner))CvMeshChannelPublish(deadline,request,&draw->executable,(uint32_t)texture,preview.digest,transform,&input,&result);
 CvMeshFree(&result);mesh_finished=request;
done:SetLastError(saved);
}
