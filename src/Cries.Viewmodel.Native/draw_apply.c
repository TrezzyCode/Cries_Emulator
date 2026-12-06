#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "draw_apply.h"

static int target(const CvDrawRequest *r,const CvDrawGl *gl){
 if((uint64_t)(uintptr_t)gl->current()!=r->context)return 0;
 GLint program=0;gl->get_integer(0x8b8d,&program);return program>0&&(uint32_t)program==r->program;
}
static int read_vp(const CvDrawRequest *r,const CvDrawGl *gl,float out[16]){
 /* A mistaken provider must not let a mat4 getter overwrite a four-float
    column buffer. One uniform-array element can have up to 16 scalar matrix
    components. Guard that full result and reject anything except four values.
    The provider still must independently verify actual float-vec4 type/size. */
 for(unsigned column=0;column<4;column++){
  float value[16];for(unsigned i=0;i<16;i++)value[i]=NAN;
  gl->get_uniform(r->program,r->locations[column],value);
  for(unsigned i=0;i<4;i++)if(!isfinite(value[i]))return 0;
  for(unsigned i=4;i<16;i++)if(!isnan(value[i]))return 0;
  memcpy(out+column*4,value,4*sizeof(float));
 }
 return 1;
}
static void upload(const CvDrawRequest *r,const CvDrawGl *gl,const float value[16]){
 for(unsigned i=0;i<4;i++)gl->uniform4(r->locations[i],1,value+i*4);
}
static int restore(const CvDrawRequest *r,const CvDrawGl *gl,const float original[16]){
 float value[16];if(!target(r,gl))return 0;
 upload(r,gl,original);return read_vp(r,gl,value)&&!memcmp(value,original,sizeof(value));
}
static int face(const CvDrawRequest *r,const CvDrawGl *gl,GLint wanted){
 if(!target(r,gl))return 0;gl->front_face((GLenum)wanted);GLint actual=0;gl->get_integer(GL_FRONT_FACE,&actual);return actual==wanted&&target(r,gl);
}
static int restore_all(const CvDrawRequest *r,const CvDrawGl *gl,const float original[16],int mirror,GLint original_face){
 int face_ok=!mirror||face(r,gl,original_face);int vp_ok=restore(r,gl,original);return face_ok&&vp_ok;
}
static int original_draw(const CvDrawRequest *r,CvDrawDispatch draw,void *argument,CvApplyReport *report,DWORD error){
 CvProgramPermit read={0};
 if(r&&r->gate&&!CvProgramGateEnter(r->gate,CV_GATE_READ,0,&read)){report->reason|=CV_APPLY_GATE;SetLastError(error);return 0;}
 SetLastError(error);draw(argument);DWORD after=GetLastError();report->drawn=1;
 if(read.gate&&!CvProgramGateLeave(&read))report->reason|=CV_APPLY_GATE;
 SetLastError(after);return 0;
}
int CvApplyDraw(const CvDrawRequest *r,const CvDrawGl *gl,CvDrawDispatch draw,void *argument,CvApplyReport *out){
 DWORD entry=GetLastError();CvApplyReport local={0};CvApplyReport *report=out?out:&local;memset(report,0,sizeof(*report));
 if(!draw){report->reason=CV_APPLY_ARGUMENT;SetLastError(entry);return 0;}
 if(!r||!r->gate||!gl||!gl->current||!gl->get_integer||!gl->get_uniform||!gl->uniform4||!r->context||!r->program){report->reason=CV_APPLY_ARGUMENT;return original_draw(r,draw,argument,report,entry);}
 for(unsigned i=0;i<4;i++){
  if(r->locations[i]<0){report->reason=CV_APPLY_ARGUMENT;return original_draw(r,draw,argument,report,entry);}
  for(unsigned j=0;j<i;j++)if(r->locations[i]==r->locations[j]){report->reason=CV_APPLY_ARGUMENT;return original_draw(r,draw,argument,report,entry);}
 }
 float changed[16];
 int mirror=(r->settings.enabled&2)!=0;if(mirror&&!gl->front_face){report->reason=CV_APPLY_ARGUMENT;return original_draw(r,draw,argument,report,entry);}
 if(!CriesViewmodelPlan(&r->facts,&r->settings,changed,&report->plan)){report->reason=CV_APPLY_PLAN_REJECTED;return original_draw(r,draw,argument,report,entry);}
 report->planned=1;CvProgramPermit permit={0};
 if(!CvProgramGateEnter(r->gate,CV_GATE_APPLY,1,&permit)){report->reason=CV_APPLY_GATE;return original_draw(r,draw,argument,report,entry);}
 if(!CvProgramGateMatches(&permit,r->share_group,r->facts.program_generation,r->facts.link_generation)||!target(r,gl)){
  report->reason=CV_APPLY_STALE_TARGET;CvProgramGateLeave(&permit);return original_draw(r,draw,argument,report,entry);
 }
 float backup[16],value[16];
 if(!read_vp(r,gl,backup)||memcmp(backup,r->facts.candidate_vp,sizeof(backup))){
  report->reason=CV_APPLY_SNAPSHOT;CvProgramGatePoison(r->gate);report->poisoned=1;CvProgramGateLeave(&permit);return original_draw(r,draw,argument,report,entry);
 }
 GLint original_face=0;if(mirror){gl->get_integer(GL_FRONT_FACE,&original_face);if(original_face!=GL_CW&&original_face!=GL_CCW){report->reason=CV_APPLY_SNAPSHOT;CvProgramGateLeave(&permit);return original_draw(r,draw,argument,report,entry);}}
 upload(r,gl,changed);
 if(!read_vp(r,gl,value)||memcmp(value,changed,sizeof(value))){
  report->reason=CV_APPLY_UPLOAD;report->restored=restore_all(r,gl,backup,mirror,original_face);
  if(!report->restored)report->reason|=CV_APPLY_RESTORE;
  CvProgramGatePoison(r->gate);report->poisoned=1;CvProgramGateLeave(&permit);
  /* Never dispatch with an unverified partial upload. The owner must handle an
     unrecoverable state fault; it is not an ordinary unmodified fallback. */
  if(!report->restored){SetLastError(entry);return 0;}
  return original_draw(r,draw,argument,report,entry);
 }
 if(mirror&&!face(r,gl,original_face==GL_CW?GL_CCW:GL_CW)){
  report->reason=CV_APPLY_UPLOAD;report->restored=restore_all(r,gl,backup,mirror,original_face);CvProgramGatePoison(r->gate);report->poisoned=1;CvProgramGateLeave(&permit);if(!report->restored){report->reason|=CV_APPLY_RESTORE;SetLastError(entry);return 0;}return original_draw(r,draw,argument,report,entry);
 }
 SetLastError(entry);draw(argument);DWORD draw_error=GetLastError();report->drawn=report->applied=1;
 report->restored=restore_all(r,gl,backup,mirror,original_face);
 if(!report->restored){report->reason=CV_APPLY_RESTORE;CvProgramGatePoison(r->gate);report->poisoned=1;}
 if(!CvProgramGateLeave(&permit)){report->reason|=CV_APPLY_GATE;report->restored=0;}
 SetLastError(draw_error);return report->restored!=0;
}
