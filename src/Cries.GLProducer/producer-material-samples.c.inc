/* Optional read-only, rate-limited sampler-binding diagnostics. No image reads,
   resource mutations, filtering, binding shadow-state or lifetime assumption.
   Source hashes select a DIAGNOSTIC family, never a draw admission policy. */
#include "material_binding.h"
static CvMaterialBudget material_budget;
static uint64_t material_published;
static struct {CvExecutableIdentity e;int used,location,max_units;} material_interfaces[16];
static int material_source(const ResetDraw *draw){
 const CvExecutableIdentity *e=&draw->executable;
#ifdef CV_WEAPON_MATERIAL_SAMPLES
 /* Diagnostic classification only, never cosmetic-transform admission. */
 return !e->identity.pending_delete&&draw->application_candidate&&draw->training_qualified&&draw->request.facts.role==CV_WEAPON;
#else
 static const unsigned char vertex[32]={0x0d,0x19,0x9e,0xf4,0x94,0x36,0x2c,0xc6,0xef,0x76,0xda,0x8b,0xc4,0x2d,0x00,0x06,0xa8,0x95,0xfa,0x9a,0xc4,0x0b,0x96,0xd6,0x0f,0x98,0xff,0xac,0xf5,0x5f,0x64,0x2a};
 static const unsigned char fragment[32]={0xf8,0x41,0x7f,0x20,0x39,0xc9,0x91,0xab,0x33,0x1e,0xa0,0xf0,0xa6,0xec,0xae,0x0a,0x08,0xb0,0x62,0x38,0x87,0x4c,0x1e,0x56,0x04,0x9d,0xde,0xf2,0xbf,0x38,0x09,0x6d};
 return e&&!e->identity.pending_delete&&!memcmp(e->vertex,vertex,32)&&!memcmp(e->fragment,fragment,32);
#endif
}
static void material_emit(const CvExecutableIdentity *e,uint32_t type,uint32_t reason,unsigned mode,int indexed,GLuint unit,GLuint texture){
 CvMaterialSample r={1,type,reason,e?e->identity.program:0,texture,unit,mode,(uint32_t)indexed,material_budget.deadline,e?e->identity.share_group:0,e?e->identity.program_generation:0,e?e->identity.link_generation:0,material_budget.eligible,material_budget.probes,material_budget.random_hits,material_budget.limited};
 AcquireSRWLockExclusive(&gate);CvProgramAuditMaterialSample(e,&r);ReleaseSRWLockExclusive(&gate);
}
static void material_sample_draw(ResetDraw *d,int known,GLenum mode,GLsizei count,GLenum type){
 uint64_t requested=CvProgramAuditCensusDeadline();if(!requested&&material_budget.status!=1)return;
 DWORD saved=GetLastError();uint64_t now=GetTickCount64();unsigned was=material_budget.status;
 CvMaterialPoll(&material_budget,now,requested);
 if(was==1&&material_budget.status!=1)material_emit(NULL,1,material_budget.status,0,0,UINT32_MAX,0);
 if(requested!=material_budget.deadline&&CvMaterialArm(&material_budget,now,requested)){
  memset(material_interfaces,0,sizeof(material_interfaces));material_published=now;
 }
 if(material_budget.status!=1)goto done;
 if(now-material_published>=1000){material_emit(NULL,1,1,0,0,UINT32_MAX,0);material_published=now;}
 if(!known||count<=0||!material_source(d)||!CvMaterialSelect(&material_budget,now))goto done;
 unsigned reason=1;GLuint unit=UINT32_MAX,texture=0;CvExecutableIdentity e=d->executable;
 AcquireSRWLockExclusive(&gate);
 int healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&CvObserverCurrentRole(observer,thread_id())==
#ifdef CV_WEAPON_MATERIAL_SAMPLES
 CV_WEAPON;
#else
 0;
#endif
 ReleaseSRWLockExclusive(&gate);if(!healthy)goto emit;
 uint64_t recursive=(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0);
 reason=2;ResetContext *c=reset_context(&e);
 if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto emit;
 reason=6;if(c->gl.enabled(GL_DEBUG_OUTPUT)||c->gl.enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){
  void(APIENTRY *get_pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *callback=(void*)(uintptr_t)1;
  if(!get_pointer)goto emit;get_pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)goto emit;
 }
 reason=3;unsigned slot=16;
 for(unsigned i=0;i<16;i++)if(material_interfaces[i].used&&!memcmp(&material_interfaces[i].e,&e,sizeof(e))){slot=i;break;}
 if(slot==16){
  for(unsigned i=0;i<16;i++)if(!material_interfaces[i].used){slot=i;break;}if(slot==16)goto emit;
  material_interfaces[slot].used=1;material_interfaces[slot].e=e;material_interfaces[slot].location=-1;
  GLint uniforms=-1,max_units=0;c->gl.program_i(e.identity.program,GL_ACTIVE_UNIFORMS,&uniforms);
  if(uniforms<1||uniforms>64)goto emit;int found=0;
  for(GLint i=0;i<uniforms;i++){
   char name[128]={0};GLsizei length=-1;GLint size=-1;GLenum uniform_type=0;
   c->gl.active_uniform(e.identity.program,(GLuint)i,sizeof(name),&length,&size,&uniform_type,name);
   if(length<1||length>=(GLsizei)sizeof(name)||name[length])goto emit;
   if(!strcmp(name,"_MainTex")&&size==1&&uniform_type==GL_SAMPLER_2D)found++;
  }
  if(found!=1)goto emit;
  c->gl.integer(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&max_units);if(max_units<1||max_units>4096)goto emit;
  material_interfaces[slot].max_units=max_units;material_interfaces[slot].location=c->gl.uniform_location(e.identity.program,"_MainTex");
 }
 if(material_interfaces[slot].location<0)goto emit;
 CvMaterialBindingGl gl={(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv"),c->gl.integer_i};reason=4;
 if(!CvMaterialBindingRead(&gl,e.identity.program,material_interfaces[slot].location,material_interfaces[slot].max_units,&unit,&texture))goto emit;
 reason=5;AcquireSRWLockExclusive(&gate);CvExecutableIdentity after;
 healthy=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&after,sizeof(after))&&!memcmp(&e,&after,sizeof(e));ReleaseSRWLockExclusive(&gate);
 if(!healthy||c->handle!=(uint64_t)(uintptr_t)actual_current())goto emit;
 reason=7;if(CvProgramAuditCensusDeadline()!=material_budget.deadline||GetTickCount64()>=material_budget.deadline)goto emit;
 reason=0;
emit:if(reason){unit=UINT32_MAX;texture=0;}material_emit(&e,0,reason,mode,type!=0,unit,texture);
done:SetLastError(saved);
}
