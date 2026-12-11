/* Explicit 12.5s private rigid-knife trial. No game files/logic/actions change.
   Re-reads the submitted geometry each admitted draw: deliberately diagnostic,
   NOT a production fast path or a frame-rate optimization. */
#include "knife_preview_channel.h"
#include "knife_resource.h"
#include "knife_mount.h"
#include "skinned_direct_gl.h"
extern const unsigned char CvKnifeResourceData[];extern const uint32_t CvKnifeResourceBytes;
typedef struct {CvExecutableIdentity identity;ResetContext *context;uint64_t deadline,revision,recursive;uint32_t client;int valid;} KnifePrepared;
static KnifePrepared knife_prepared;
static CvSkinPreview *knife_mesh;static CvKnifeResource knife_resource;
static uint64_t knife_context_generation,knife_context_handle;static unsigned knife_create_attempted;
static int knife_owner(void *value){
 KnifePrepared *p=value;if(!p||!p->context||!CvKnifePreviewLease(p->deadline,p->revision)||(uint64_t)(uintptr_t)actual_current()!=p->context->handle||CvProgramAuditTextureDeadline()||CvProgramAuditTrimDeadline()||CvProgramAuditCensusDeadline()||InterlockedCompareExchange(&knife_async_unsafe,0,0))return 0;
 DWORD foreground=0;GetWindowThreadProcessId(GetForegroundWindow(),&foreground);if(foreground!=GetCurrentProcessId()&&foreground!=p->client)return 0;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!context_factory.active&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&p->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&p->identity,sizeof(current));ReleaseSRWLockExclusive(&gate);return okay;
}
static int knife_digest(const unsigned char *v,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[2*i]!=digits[v[i]>>4]||hex[2*i+1]!=digits[v[i]&15])return 0;return 1;}
static void knife_preview_prepare(ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 knife_prepared.valid=0;uint64_t deadline=0,revision=0;uint32_t client=0;
 if(!CvKnifePreviewRequest(&deadline,&revision,&client)||!d||!d->application_candidate||d->request.facts.role!=CV_WEAPON)return;
 if(!knife_digest(d->executable.vertex,"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf")||!knife_digest(d->executable.fragment,"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5"))return;
 CvKnifePreviewDrawInfo(mode,(uint32_t)count,type);
 if(mode!=GL_TRIANGLES||count!=3939||type!=GL_UNSIGNED_SHORT||first){CvKnifePreviewRecord(deadline,revision,8,0);return;}
 if(!d->application_ready||!d->training_qualified||d->source||d->request.facts.current_framebuffer||d->executable.identity.pending_delete||!d->executable.identity.context_generation||!d->executable.identity.share_group||!d->executable.identity.program_generation||!d->executable.identity.link_generation||!d->executable.identity.program||InterlockedCompareExchange(&application_faulted,0,0)){CvKnifePreviewRecord(deadline,revision,9,0);return;}
 DWORD saved=GetLastError();unsigned reason=1;CvMeshSnapshot read={0};ResetContext *c=reset_context(&d->executable);
 if(!c)goto done;
 KnifePrepared owner={d->executable,c,deadline,revision,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0),client,0};if(!knife_owner(&owner))goto done;
 if(c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
 void(APIENTRY *pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *debug=(void*)1;if(!pointer)goto done;pointer(GL_DEBUG_CALLBACK_FUNCTION,&debug);if(debug)goto done;
 PFNGLGETATTRIBLOCATIONPROC attribute=(PFNGLGETATTRIBLOCATIONPROC)reset_proc("glGetAttribLocation");if(!attribute)goto done;
 AcquireSRWLockExclusive(&gate);unsigned legacy=observer&&CvObserverHealthy(observer)&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 CvMeshRequest request={c->handle,d->executable.identity.program,mode,(uint32_t)count,type,(uint64_t)(uintptr_t)indices,first,attribute(d->executable.identity.program,"in_POSITION0"),attribute(d->executable.identity.program,"in_TEXCOORD0"),knife_owner,&owner,legacy};
 CvMeshGl gl={actual_current,c->gl.integer,c->gl.enabled,(PFNGLGETVERTEXATTRIBIVPROC)reset_proc("glGetVertexAttribiv"),(PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"),(PFNGLGETNAMEDBUFFERPARAMETERIVPROC)reset_proc("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)reset_proc("glGetNamedBufferParameteri64v"),(PFNGLGETNAMEDBUFFERSUBDATAPROC)reset_proc("glGetNamedBufferSubData")};
 reason=2;if(!CvMeshRead(&gl,&request,&read)||read.reason||read.vertex_count!=898||read.index_count!=3939||read.vertex_bytes!=17960||read.index_bytes!=15756)goto done;
 unsigned char digest[32];if((size_t)read.vertex_bytes+read.index_bytes<33716||!CvObserverHash(read.payload,33716,digest)||!knife_digest(digest,"a94b50025f43c680c9fab5d899c8d4b412f35027958030a441144f4ef8dc77fa")||!knife_owner(&owner))goto done;
 owner.valid=1;knife_prepared=owner;reason=0;
done:CvMeshFree(&read);if(reason)CvKnifePreviewRecord(deadline,revision,reason,0);SetLastError(saved);
}
static int knife_raster_safe(ResetContext *c){
 GLint value=-1;c->gl.integer(GL_TRANSFORM_FEEDBACK_ACTIVE,&value);if(value)return 0;
 const GLenum forbidden[]={GL_STENCIL_TEST,GL_COLOR_LOGIC_OP,GL_RASTERIZER_DISCARD,GL_POLYGON_OFFSET_FILL,GL_POLYGON_OFFSET_LINE,GL_POLYGON_OFFSET_POINT};for(unsigned i=0;i<sizeof(forbidden)/sizeof(*forbidden);i++)if(c->gl.enabled(forbidden[i]))return 0;
 GLint max=0;c->gl.integer(GL_MAX_CLIP_DISTANCES,&max);if(max<0||max>32)return 0;for(GLint i=0;i<max;i++)if(c->gl.enabled(GL_CLIP_DISTANCE0+(GLenum)i))return 0;
 PFNGLGETQUERYIVPROC query=(PFNGLGETQUERYIVPROC)reset_proc("glGetQueryiv");if(!query)return 0;
 const GLenum queries[]={GL_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED_CONSERVATIVE,GL_TIME_ELAPSED,GL_PRIMITIVES_GENERATED,GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN};for(unsigned i=0;i<sizeof(queries)/sizeof(*queries);i++){value=-1;query(queries[i],GL_CURRENT_QUERY,&value);if(value)return 0;}
 GLint framebuffer=-1;c->gl.integer(GL_DRAW_FRAMEBUFFER_BINDING,&framebuffer);return framebuffer==0;
}
typedef struct {ResetDraw *draw;CvDrawDispatch original;void *argument;KnifePrepared owner;} KnifeCall;
static void knife_preview_original(void *value){
 KnifeCall *call=value;KnifePrepared *p=&call->owner;ResetContext *c=p->context;DWORD saved=GetLastError();unsigned reason=3;int replaced=0;
 if(!knife_owner(p)||!knife_raster_safe(c))goto fallback;
 if(!knife_mesh){reason=4;if(knife_create_attempted)goto fallback;knife_create_attempted=1;
  if(!CvSkinDirectGlInit(reset_proc)||!CvKnifeResourceDecode(CvKnifeResourceData,CvKnifeResourceBytes,&knife_resource)||!knife_owner(p))goto fallback;
  knife_mesh=CvSkinPreviewCreate(reset_proc,knife_resource.vertices,knife_resource.vertex_count,knife_resource.indices,knife_resource.index_count,1);
  if(!knife_mesh)goto fallback;knife_context_generation=p->identity.identity.context_generation;knife_context_handle=c->handle;
 }
 reason=5;if(knife_context_handle!=c->handle||knife_context_generation!=p->identity.identity.context_generation||!knife_owner(p))goto fallback;
 float world[16],vp[16],palette[16],projection[16];GLuint program=p->identity.identity.program;
 for(unsigned i=0;i<4;i++){char name[80];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_ObjectToWorld[%u]",i);GLint location=c->gl.uniform_location(program,name);if(location<0)goto fallback;float column[16];for(unsigned j=0;j<16;j++)column[j]=NAN;c->gl.uniform_f(program,location,column);for(unsigned j=0;j<4;j++)world[4*i+j]=column[j];for(unsigned j=4;j<16;j++)if(!isnan(column[j]))goto fallback;
  for(unsigned j=0;j<16;j++)column[j]=NAN;c->gl.uniform_f(program,call->draw->request.locations[i],column);for(unsigned j=0;j<4;j++)vp[4*i+j]=column[j];for(unsigned j=4;j<16;j++)if(!isnan(column[j]))goto fallback;
 }
 if(!CvKnifeMountBuild(vp,world,knife_resource.grip,palette,projection)||!knife_owner(p))goto fallback;
 GLboolean cull=c->gl.enabled(GL_CULL_FACE);void(APIENTRY *enable)(GLenum)=(void(APIENTRY*)(GLenum))reset_proc("glEnable"),(*disable)(GLenum)=(void(APIENTRY*)(GLenum))reset_proc("glDisable");if(!enable||!disable)goto fallback;
 if(cull)disable(GL_CULL_FACE);const float color[3]={.43f,.7f,.91f};CvSkinDrawReport report={0};CvSkinPreviewDrawChecked(knife_mesh,palette,projection,color,&report);if(cull)enable(GL_CULL_FACE);
 if((report.drawn&&!report.restored)||c->gl.enabled(GL_CULL_FACE)!=cull){reason=7;InterlockedExchange(&application_faulted,1);AcquireSRWLockExclusive(&gate);lose_history();ReleaseSRWLockExclusive(&gate);CvKnifePreviewRecord(p->deadline,p->revision,reason,0);SetLastError(saved);return;}
 if(report.drawn&&report.restored){replaced=1;CvKnifePreviewRecord(p->deadline,p->revision,0,1);SetLastError(saved);return;}reason=6;
fallback:CvKnifePreviewRecord(p->deadline,p->revision,reason,replaced);SetLastError(saved);call->original(call->argument);
}
static int knife_preview_dispatch(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
 if(!knife_prepared.valid)return 0;KnifeCall call={d,dispatch,argument,knife_prepared};knife_prepared.valid=0;application_dispatch_core(d,knife_preview_original,&call,count);return 1;
}
