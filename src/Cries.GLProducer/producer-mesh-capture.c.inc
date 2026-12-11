/* Explicitly leased, exact-material submitted parts with bounded backpressure. No draws/GL state
   are changed. Disabled/completed requests perform no clock or GL query. */
#include "mesh_channel.h"
#ifdef CV_KNIFE_MESH_DIAGNOSTIC
#include "knife_mesh_policy.h"
#endif
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
#include "knife_rig_relation.h"
#include "training_session.h"
/* Metadata-only checkpoints, once per stage/request. Emitted only while BOTH
   the existing mesh and event leases are explicitly armed. No extra GL calls,
   channel layout changes, file IO or wider capture permission. */
static unsigned mesh_rig_notes;
static void mesh_rig_note(ResetDraw *d,unsigned stage,unsigned detail){
 if(!d||stage<1||stage>17||(mesh_rig_notes&(1u<<stage)))return;
 mesh_rig_notes|=1u<<stage;
 CvTrainingRecord(3,d->executable.identity.program,d->executable.identity.context_generation,stage,&d->request.facts,NULL,0,0,detail);
}
static CvKnifeRigCapture mesh_rig_anchor;
static CvExecutableIdentity mesh_rig_knife;
static unsigned mesh_rig_learned;
#endif
static uint64_t mesh_request_seen,mesh_finished;static unsigned mesh_descriptions;static CvMeshSet mesh_parts,mesh_seen;
typedef struct {CvExecutableIdentity identity;uint64_t context,recursive,deadline,request;} MeshOwner;
static int mesh_owner_valid(void *value){
 MeshOwner *o=value;uint64_t deadline=0,request=0,now=GetTickCount64();
 if(!CvMeshChannelRequest(&deadline,&request)||deadline!=o->deadline||request!=o->request||now>=deadline||deadline-now>15000||o->context!=(uint64_t)(uintptr_t)actual_current()||CvProgramAuditTextureDeadline()||CvProgramAuditTrimDeadline()||CvProgramAuditCensusDeadline())return 0;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;
 int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&o->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&o->identity,sizeof(current));
 ReleaseSRWLockExclusive(&gate);return okay;
}
static void weapon_mesh_inspect(ResetDraw *draw,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 uint64_t deadline=0,request=0;if(!CvMeshChannelRequest(&deadline,&request)||request==mesh_finished
#ifndef CV_KNIFE_RIG_DIAGNOSTIC
 ||!CvMeshChannelReady()
#endif
)return;
 DWORD saved=GetLastError();uint64_t now=GetTickCount64();
 if(request!=mesh_request_seen){mesh_request_seen=request;memset(&mesh_parts,0,sizeof(mesh_parts));memset(&mesh_seen,0,sizeof(mesh_seen));mesh_descriptions=0;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 mesh_rig_notes=0;memset(&mesh_rig_anchor,0,sizeof(mesh_rig_anchor));memset(&mesh_rig_knife,0,sizeof(mesh_rig_knife));mesh_rig_learned=0;
#endif
 }
 if(now>=deadline||deadline-now>15000){mesh_finished=request;goto done;}
 if(!draw||mode!=GL_TRIANGLES||count<=0||!draw->application_candidate||!draw->training_qualified||(draw->request.facts.role!=CV_WEAPON
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 &&draw->request.facts.role!=CV_ARMS
#endif
 )||draw->request.facts.current_framebuffer||InterlockedCompareExchange(&application_faulted,0,0))goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 int rig_arm=draw->request.facts.role==CV_ARMS;
 if(rig_arm){mesh_rig_note(draw,1,(unsigned)count);if(!CvKnifeRigCaptureMatches(&mesh_rig_anchor,&draw->executable,&draw->request.facts,request,deadline,now))goto done;mesh_rig_note(draw,2,1);}
 else{
  if(!CvKnifeRigKnifeSource(&draw->executable)||count!=3939||type!=GL_UNSIGNED_SHORT||first)goto done;
  /* Warm affinity refresh is metadata-only and READ-ONLY. The first knife
     payload is fully hashed below. No immutable-buffer or render permission
     is inferred across acknowledgements or pose/scene changes. */
  if(mesh_rig_learned&&!memcmp(&mesh_rig_knife,&draw->executable,sizeof(mesh_rig_knife)))CvKnifeRigCaptureObserve(&mesh_rig_anchor,&draw->executable,&draw->request.facts,request,deadline,now);
 }
#endif
 if(!CvMeshChannelReady())goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,3,1);
#endif
 if(mesh_seen.count>=CV_MESH_PARTS||mesh_descriptions>=4096){mesh_finished=request;goto done;}mesh_descriptions++;
 ResetContext *c=reset_context(&draw->executable);if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,4,1);
#endif
 if(c->gl.enabled(GL_DEBUG_OUTPUT)||c->gl.enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){
  void(APIENTRY *pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *callback=(void*)1;if(!pointer)goto done;pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)goto done;
 }
 MeshOwner owner={draw->executable,c->handle,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0),deadline,request};if(!mesh_owner_valid(&owner))goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,5,1);
#endif
 GLint location=c->gl.uniform_location(draw->executable.identity.program,"_MainTex"),unit=-1,texture=0;
 PFNGLGETUNIFORMIVPROC uniform=(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv");
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,6,(unsigned)location);
#endif
 if(location<0||!uniform)goto done;uniform(draw->executable.identity.program,location,&unit);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,7,(unsigned)unit);
#endif
 int sampler_allowed=unit==0;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 /* The exact same-cohort arm source uses unit 1 in the real host. Query
    its actual sampler's indexed binding, without changing the active unit.
    The ordinary exact-material knife/rifle path remains restricted to 0. */
 if(rig_arm){GLint limit=-1;c->gl.integer(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&limit);sampler_allowed=limit>0&&limit<=4096&&unit>=0&&unit<limit;}
#endif
 if(!sampler_allowed)goto done;c->gl.integer_i(GL_TEXTURE_BINDING_2D,(GLuint)unit,&texture);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,8,(unsigned)texture);
#endif
 if(texture<1)goto done;
 float transform[4]={1,1,0,0};
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 /* The exact reviewed arms vertex source passes in_TEXCOORD0.xy through
    unchanged and declares no _MainTex_ST. Only that same-cohort source may
    use identity UV; this is not a missing-uniform fallback for other sources. */
 if(!rig_arm)
#endif
 {GLint transform_location=c->gl.uniform_location(draw->executable.identity.program,"_MainTex_ST");if(transform_location<0)goto done;c->gl.uniform_f(draw->executable.identity.program,transform_location,transform);for(unsigned j=0;j<4;j++)if(!isfinite(transform[j])||fabsf(transform[j])>1000000.0f)goto done;}
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,9,1);
#endif
 PFNGLGETATTRIBLOCATIONPROC attribute=(PFNGLGETATTRIBLOCATIONPROC)reset_proc("glGetAttribLocation");if(!attribute)goto done;
 AcquireSRWLockExclusive(&gate);unsigned legacy=observer&&CvObserverHealthy(observer)&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 CvMeshRequest input={c->handle,draw->executable.identity.program,mode,(uint32_t)count,type,(uint64_t)(uintptr_t)indices,first,attribute(draw->executable.identity.program,"in_POSITION0"),attribute(draw->executable.identity.program,"in_TEXCOORD0"),mesh_owner_valid,&owner,legacy};
 CvMeshGl gl={actual_current,c->gl.integer,c->gl.enabled,(PFNGLGETVERTEXATTRIBIVPROC)reset_proc("glGetVertexAttribiv"),(PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"),(PFNGLGETNAMEDBUFFERPARAMETERIVPROC)reset_proc("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)reset_proc("glGetNamedBufferParameteri64v"),(PFNGLGETNAMEDBUFFERSUBDATAPROC)reset_proc("glGetNamedBufferSubData")};
 CvMeshSnapshot layout={0};int described=CvMeshDescribe(&gl,&input,&layout);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,10,layout.reason);
#endif
 if(!described)goto done;
 CvMeshKey key={0};key.context=c->handle;key.context_generation=draw->executable.identity.context_generation;key.program_generation=draw->executable.identity.program_generation;key.link_generation=draw->executable.identity.link_generation;key.program=input.program;key.texture=(uint32_t)texture;key.vao=layout.vao;key.ebo=layout.ebo;key.mode=mode;key.count=input.count;key.type=type;key.offset=input.offset;key.first=first;key.position=layout.position;key.uv=layout.uv;
 if(CvMeshSetContains(&mesh_seen,&key))goto done;
 if(!CvMeshSetAdd(&mesh_seen,&key,0))goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,11,1);
#endif
 CvTextureReadGl tex={c->gl.integer,(PFNGLGETTEXTURELEVELPARAMETERIVPROC)reset_proc("glGetTextureLevelParameteriv"),(PFNGLGETTEXTUREIMAGEPROC)reset_proc("glGetTextureImage")};if(!tex.level||!tex.image)goto done;
 CvTexturePreview preview;int texture_read=CvRenderTextureRead(&tex,(GLuint)texture,&preview);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,12,(unsigned)texture_read);
#endif
 if(!texture_read)goto done;preview.program=draw->executable.identity.program;preview.unit=(uint32_t)unit;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 int allowed=rig_arm?CvKnifeRigCaptureMatches(&mesh_rig_anchor,&draw->executable,&draw->request.facts,request,deadline,GetTickCount64()):CvKnifeMeshDiagnosticAllowed(&draw->executable,&preview);
#else
 CvRenderTrim seed;CvTrimReset(&seed);int allowed=CvLocalMaterialSeed(&seed,&draw->executable,&preview,now);
#ifdef CV_KNIFE_MESH_DIAGNOSTIC
 if(!allowed)allowed=CvKnifeMeshDiagnosticAllowed(&draw->executable,&preview);
#endif
#endif
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,13,(unsigned)allowed);
#endif
 if(!allowed||!mesh_owner_valid(&owner))goto done;
 CvMeshPart part={0};part.ordinal=mesh_parts.count+1;part.scene=draw->request.facts.scene_sequence;part.reset=draw->request.facts.reset_sequence;part.draw=draw->request.facts.draw_sequence;
 for(unsigned i=0;i<4;i++){char name[80];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_ObjectToWorld[%u]",i);GLint at=c->gl.uniform_location(input.program,name);if(at<0)goto done;float value[16];for(unsigned j=0;j<16;j++)value[j]=NAN;c->gl.uniform_f(input.program,at,value);for(unsigned j=0;j<4;j++)part.object_to_world[i*4+j]=value[j];for(unsigned j=4;j<16;j++)if(!isnan(value[j]))goto done;}
 for(unsigned i=0;i<16;i++)if(!isfinite(part.object_to_world[i])||fabsf(part.object_to_world[i])>1000000.0f)goto done;
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,14,1);
#endif
 CvMeshSnapshot result={0};CvMeshRead(&gl,&input,&result);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
 if(rig_arm)mesh_rig_note(draw,15,result.reason);
#endif
 if(mesh_owner_valid(&owner)&&CvMeshChannelPublish(deadline,request,&draw->executable,(uint32_t)texture,preview.digest,transform,&input,&result,&part)){
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
  if(rig_arm)mesh_rig_note(draw,16,1);
#endif
  CvMeshSetAdd(&mesh_parts,&key,result.reason==CV_MESH_OK?result.vertex_bytes+result.index_bytes:0);
#ifdef CV_KNIFE_RIG_DIAGNOSTIC
  if(!rig_arm&&result.reason==CV_MESH_OK&&result.vertex_count==898&&result.index_count==3939&&result.vertex_bytes==17960&&result.index_bytes==15756){
   unsigned char digest[32];if((size_t)result.vertex_bytes+result.index_bytes>=33716&&CvObserverHash(result.payload,33716,digest)&&CvKnifeRigKnifePayload(digest)){mesh_rig_knife=draw->executable;mesh_rig_learned=1;mesh_rig_note(draw,17,1);CvKnifeRigCaptureObserve(&mesh_rig_anchor,&draw->executable,&draw->request.facts,request,deadline,GetTickCount64());}
  }
#endif
 }
 CvMeshFree(&result);
done:SetLastError(saved);
}
