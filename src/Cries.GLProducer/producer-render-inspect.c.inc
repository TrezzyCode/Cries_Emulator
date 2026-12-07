/* Explicit bounded read-only capture for material review, NOT a draw filter.
   Default MMF deadline=0: no GL getter or texture readback on the normal path.
   The outer serial submission scope remains held; never hold metadata gate
   across GL calls. Captured images remain private diagnostic artifacts. */
static struct {uint64_t context,generation,link;int location;} texture_programs[128];
static struct {uint64_t context,generation,link;GLuint texture;} texture_seen[48];
static unsigned texture_seen_count;static uint64_t texture_capture_deadline,texture_last_read;
#ifdef CV_RENDER_TRIM_PREVIEW
#include "render_trim_raw.h"
#ifndef CV_LOCAL_MATERIAL_PREVIEW
static GLint trim_sampler_location=-1;
#endif
static void trim_write_proof(CvTrimFramebufferProof *p){
 DWORD saved=GetLastError();memset(p,0,sizeof(*p));p->reason=CV_TRIM_FBO_CONTEXT;
 uint64_t deadline=CvProgramAuditTrimDeadline(),now=GetTickCount64();
 if(!CvProgramAuditTextureRequested()&&(!deadline||now>=deadline||deadline-now>15000)){p->reason=CV_TRIM_FBO_EXPIRED;goto done;}
 CvContextIdentity current={0};CvTrimWriteKey key={0};uint32_t observed=0;
 AcquireSRWLockExclusive(&gate);
 int healthy=render_trim.valid&&!render_trim.unsafe&&observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverCurrentContext(observer,thread_id(),&current,sizeof(current))&&CvObserverFramebuffer(observer,thread_id(),&observed);
 if(healthy)key=(CvTrimWriteKey){current.handle,current.generation,current.share_group,render_trim.epoch,render_trim.captured,render_trim.executable.identity.share_group,render_trim.texture,observed};
 ReleaseSRWLockExclusive(&gate);if(!healthy)goto done;
 uint64_t recursive=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 if(current.handle!=(uint64_t)(uintptr_t)actual_current())goto done;
 CvExecutableIdentity identity={0};identity.identity.context_generation=current.generation;identity.identity.share_group=current.share_group;ResetContext *c=reset_context(&identity);
 if(!c||c->group!=current.share_group||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 int cached=CvTrimWriteCacheGet(&trim_write_cache,&key,p);
 if(!cached){CvTrimRawGl raw={0};raw.gl=&c->gl;CvTrimFramebufferGl gl={&raw,c->gl.framebuffer_attachment,(PFNGLCHECKFRAMEBUFFERSTATUSPROC)reset_proc("glCheckFramebufferStatus")};CvTrimRawFramebufferProof(&gl,key.subject_texture,p);p->group=current.share_group;}
 AcquireSRWLockExclusive(&gate);CvContextIdentity after={0};
 healthy=render_trim.valid&&!render_trim.unsafe&&render_trim.epoch==key.epoch&&render_trim.captured==key.captured&&render_trim.texture==key.subject_texture&&render_trim.executable.identity.share_group==key.subject_group&&observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverCurrentContext(observer,thread_id(),&after,sizeof(after))&&!memcmp(&current,&after,sizeof(current));
 if(!healthy){p->result=CV_TRIM_FBO_UNKNOWN;p->reason=CV_TRIM_FBO_REENTRY;}
 else if(!p->framebuffer_known||p->framebuffer!=observed){p->result=CV_TRIM_FBO_UNKNOWN;p->reason=CV_TRIM_FBO_BINDING;}
 else if(!cached&&p->result==CV_TRIM_FBO_INDEPENDENT&&!CvTrimWriteCachePut(&trim_write_cache,&key,p)){p->result=CV_TRIM_FBO_UNKNOWN;p->reason=CV_TRIM_FBO_CAPACITY;}
 ReleaseSRWLockExclusive(&gate);
done:SetLastError(saved);
}
static int trim_target_binding(unsigned target,int copy,uint64_t *group,uint32_t *binding){
 DWORD saved=GetLastError();int okay=0;CvExecutableIdentity current;uint64_t epoch=0;
 uint64_t deadline=CvProgramAuditTrimDeadline(),now=GetTickCount64();
 /* After both explicit leases expire, revoke instead of retaining extra GL
    getters on ordinary frames. A later experiment must capture a fresh token. */
 if(!CvProgramAuditTextureRequested()&&(!deadline||now>=deadline||deadline-now>15000))goto done;
 AcquireSRWLockExclusive(&gate);
 int healthy=render_trim.valid&&observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current));
 if(healthy)epoch=render_trim.epoch;ReleaseSRWLockExclusive(&gate);
 if(!healthy)goto done;
 ResetContext *c=NULL;for(unsigned i=0;i<RESET_CONTEXTS;i++)if(reset_contexts[i].ready&&reset_contexts[i].generation==current.identity.context_generation&&reset_contexts[i].group==current.identity.share_group){c=&reset_contexts[i];break;}
 if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 uint64_t recursive=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 CvTrimRawGl raw={0};raw.gl=&c->gl;okay=copy?CvTrimRawCopy2D(&raw,target,binding):CvTrimRawFramebuffer(&raw,target,binding);
 AcquireSRWLockExclusive(&gate);okay=okay&&render_trim.valid&&render_trim.epoch==epoch&&observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);ReleaseSRWLockExclusive(&gate);
 if(okay)*group=current.identity.share_group;
done:SetLastError(saved);return okay;
}
#endif
static void render_texture_inspect(ResetDraw *draw){
 if(!CvProgramAuditTextureRequested())return;
 DWORD saved=GetLastError();CvProgramDiagnostic d;memset(&d,0,sizeof(d));
 AcquireSRWLockExclusive(&gate);
 int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverCurrentRole(observer,thread_id())==
#ifdef CV_WEAPON_MATERIAL_SAMPLES
 CV_WEAPON;
 okay=okay&&draw&&draw->application_candidate&&draw->training_qualified&&draw->request.facts.role==CV_WEAPON&&CvObserverDiagnosticProgram(observer,thread_id(),&d,sizeof(d))&&!memcmp(&draw->executable,&d.executable,sizeof(d.executable));
#else
 0&&CvObserverDiagnosticProgram(observer,thread_id(),&d,sizeof(d));(void)draw;
#endif
 ReleaseSRWLockExclusive(&gate);
 if(!okay||d.facts.current_framebuffer||d.depth_test!=1||
#ifndef CV_WEAPON_MATERIAL_SAMPLES
 d.depth_write!=0||
#endif
 (d.depth_function!=GL_LESS&&d.depth_function!=GL_LEQUAL)||d.color[0]!=1||d.color[1]!=1||d.color[2]!=1)goto done;
 ResetContext *c=NULL;for(unsigned i=0;i<RESET_CONTEXTS;i++)if(reset_contexts[i].ready&&reset_contexts[i].generation==d.executable.identity.context_generation&&reset_contexts[i].group==d.executable.identity.share_group){c=&reset_contexts[i];break;}
 if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 uint64_t deadline=CvProgramAuditTextureDeadline();
 if(deadline!=texture_capture_deadline){texture_capture_deadline=deadline;texture_seen_count=0;texture_last_read=0;memset(texture_seen,0,sizeof(texture_seen));}
 if(texture_seen_count>=48)goto done;
 if(c->gl.enabled(GL_DEBUG_OUTPUT)||c->gl.enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){
  void(APIENTRY *get_pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *callback=(void*)(uintptr_t)1;
  if(!get_pointer)goto done;get_pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)goto done;
 }
 int location=-1;unsigned slot=128;
 for(unsigned i=0;i<128;i++)if(texture_programs[i].context==d.executable.identity.context_generation&&texture_programs[i].generation==d.executable.identity.program_generation&&texture_programs[i].link==d.executable.identity.link_generation){location=texture_programs[i].location;slot=i;break;}
 if(slot==128){for(unsigned i=0;i<128;i++)if(!texture_programs[i].generation){slot=i;break;}if(slot==128)goto done;
  GLint count=-1;c->gl.program_i(d.executable.identity.program,GL_ACTIVE_UNIFORMS,&count);if(count<1||count>4096)goto done;int sampler=0;
  for(GLint j=0;j<count;j++){char name[128]={0};GLsizei length=-1;GLint size=-1;GLenum type=0;c->gl.active_uniform(d.executable.identity.program,(GLuint)j,sizeof(name),&length,&size,&type,name);if(length<1||length>=(GLsizei)sizeof(name)||name[length])goto done;if(!strcmp(name,"_MainTex")&&size==1&&type==GL_SAMPLER_2D)sampler++;}
  location=sampler==1?c->gl.uniform_location(d.executable.identity.program,"_MainTex"):-1;texture_programs[slot].context=d.executable.identity.context_generation;texture_programs[slot].generation=d.executable.identity.program_generation;texture_programs[slot].link=d.executable.identity.link_generation;texture_programs[slot].location=location;
 }
 if(location<0)goto done;
 PFNGLGETUNIFORMIVPROC uniform=(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv");PFNGLGETTEXTURELEVELPARAMETERIVPROC level=(PFNGLGETTEXTURELEVELPARAMETERIVPROC)reset_proc("glGetTextureLevelParameteriv");PFNGLGETTEXTUREIMAGEPROC image=(PFNGLGETTEXTUREIMAGEPROC)reset_proc("glGetTextureImage");if(!uniform||!level||!image)goto done;
 GLint unit=-1,max_units=0,texture=0;uniform(d.executable.identity.program,location,&unit);c->gl.integer(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&max_units);if(unit<0||unit>=max_units)goto done;
 c->gl.integer_i(GL_TEXTURE_BINDING_2D,(GLuint)unit,&texture);if(texture<1)goto done;
 for(unsigned i=0;i<texture_seen_count;i++)if(texture_seen[i].context==d.executable.identity.context_generation&&texture_seen[i].generation==d.executable.identity.program_generation&&texture_seen[i].link==d.executable.identity.link_generation&&texture_seen[i].texture==(GLuint)texture)goto done;
 uint64_t now=GetTickCount64();if(now-texture_last_read<50)goto done;texture_last_read=now;
 unsigned i=texture_seen_count++;texture_seen[i].context=d.executable.identity.context_generation;texture_seen[i].generation=d.executable.identity.program_generation;texture_seen[i].link=d.executable.identity.link_generation;texture_seen[i].texture=(GLuint)texture;
 CvTexturePreview result;CvTextureReadGl gl={c->gl.integer,level,image};uint64_t reentry=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 if(!CvRenderTextureRead(&gl,(GLuint)texture,&result))goto done;
 result.program=d.executable.identity.program;result.unit=(uint32_t)unit;GLint source=0,destination=0;c->gl.integer(GL_BLEND_SRC_RGB,&source);c->gl.integer(GL_BLEND_DST_RGB,&destination);result.blend_source=(uint32_t)source;result.blend_destination=(uint32_t)destination;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;
 okay=observer&&CvObserverHealthy(observer)&&reentry==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&d.executable,sizeof(current));ReleaseSRWLockExclusive(&gate);
 if(okay&&CvProgramAuditTextureRequested()){
  CvProgramAuditTexture(&d.executable,&result);
#ifdef CV_RENDER_TRIM_PREVIEW
#ifdef CV_LOCAL_MATERIAL_PREVIEW
  local_material_learn(&d.executable,&result,location);
#else
  if(CvTrimLearn(&render_trim,&d.executable,&result,GetTickCount64()))trim_sampler_location=location;
#endif
#endif
 }
done:SetLastError(saved);
}
#if defined(CV_RENDER_TRIM_PREVIEW) && !defined(CV_LOCAL_MATERIAL_PREVIEW)
static int render_trim_try(ResetDraw *draw){
 static uint64_t last_deadline,finished_deadline,last_report;uint64_t deadline=CvProgramAuditTrimDeadline();
 if(!deadline){if(last_deadline){CvProgramAuditTrim(&render_trim);finished_deadline=last_deadline;last_deadline=0;}return 0;}
 uint64_t now=GetTickCount64();if(deadline==finished_deadline)return 0;
 if(now>=deadline||deadline-now>15000){if(last_deadline==deadline)CvProgramAuditTrim(&render_trim);finished_deadline=deadline;last_deadline=0;return 0;}
 if(deadline!=last_deadline){last_deadline=deadline;last_report=0;render_trim.considered=render_trim.matched=render_trim.zeroed=0;}
 if(now-last_report>=500){CvProgramAuditTrim(&render_trim);last_report=now;}
 if(!CvTrainingRefresh()||draw->application_candidate||draw->application_ready||!render_trim.valid||render_trim.unsafe)return 0;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;int healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverCurrentRole(observer,thread_id())==0&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current));ReleaseSRWLockExclusive(&gate);
 if(!healthy||memcmp(&current,&render_trim.executable,sizeof(current)))return 0;
 ResetContext *c=NULL;for(unsigned i=0;i<RESET_CONTEXTS;i++)if(reset_contexts[i].ready&&reset_contexts[i].generation==current.identity.context_generation&&reset_contexts[i].group==current.identity.share_group){c=&reset_contexts[i];break;}
 if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current())return 0;
 GLint texture=0;c->gl.integer_i(GL_TEXTURE_BINDING_2D,0,&texture);
 if(!CvTrimMatch(&render_trim,&current,(uint32_t)texture,now,deadline))return 0;
 CvTrimRawGl raw={&c->gl,(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv"),(PFNGLGETQUERYIVPROC)reset_proc("glGetQueryiv"),(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv")};
 uint64_t reentry=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 if(!CvTrimRawAccept(&raw,current.identity.program,trim_sampler_location,0,(GLuint)texture)||reentry!=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)||CvProgramAuditTrimDeadline()!=deadline||GetTickCount64()>=deadline||!render_trim.valid||render_trim.unsafe||render_trim.epoch!=render_trim.learned_epoch)return 0;
 render_trim.zeroed++;return 1;
}
#endif
