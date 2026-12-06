#include <stdio.h>
#include <string.h>
#include <math.h>
#include "draw_apply.h"
#include <GL/glext.h>
static unsigned passed,draws,face_calls;static int fault,expect_mirror,change_context;static GLenum winding;static float matrix[16],original[16];static HGLRC context;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line%d: %s\n",__LINE__,#x);return 1;}passed++;}while(0)
static HGLRC WINAPI current(void){return context;}
static void APIENTRY integer(GLenum n,GLint *v){if(n==GL_CURRENT_PROGRAM)*v=7;else if(n==GL_FRONT_FACE)*v=(GLint)winding;}
static void APIENTRY uniform(GLuint p,GLint location,GLfloat *v){(void)p;memcpy(v,matrix+location*4,16);}
static void APIENTRY upload(GLint location,GLsizei count,const GLfloat *v){(void)count;memcpy(matrix+location*4,v,16);}
static void APIENTRY front(GLenum value){face_calls++;if((fault==1&&face_calls==1)||(fault==2&&face_calls==2))return;winding=value;}
static void dispatch(void *unused){(void)unused;draws++;if(expect_mirror){if(winding!=GL_CW||matrix[0]!=-original[0])draws+=100;}else if(memcmp(matrix,original,sizeof(matrix)))draws+=100;if(change_context)context=(HGLRC)(uintptr_t)2;SetLastError(777);}
static void perspective(float m[16],double fov){memset(m,0,64);m[0]=(float)(.75/tan(fov*3.141592653589793/360));m[5]=(float)(1/tan(fov*3.141592653589793/360));m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static CvDrawRequest request(void){CvDrawRequest r={0};r.gate=CvProgramGateCreate(1,2,3);r.share_group=1;r.context=1;r.program=7;for(int i=0;i<4;i++)r.locations[i]=i;r.facts.context_generation=1;r.facts.program_generation=2;r.facts.link_generation=3;r.facts.scene_sequence=10;r.facts.reset_sequence=20;r.facts.draw_sequence=30;r.facts.role=CV_WEAPON;r.facts.verified_flags=CV_REQUIRED_FLAGS;r.facts.scene_viewport[2]=r.facts.current_viewport[2]=320;r.facts.scene_viewport[3]=r.facts.current_viewport[3]=240;perspective(r.facts.scene_vp,60);perspective(r.facts.candidate_vp,40);r.settings.enabled=3;memcpy(original,r.facts.candidate_vp,64);memcpy(matrix,original,64);winding=GL_CCW;context=(HGLRC)(uintptr_t)1;draws=face_calls=0;fault=expect_mirror=change_context=0;return r;}
int main(void){CvDrawGl gl={current,integer,uniform,upload,front};CvApplyReport report;
 {CvDrawRequest r=request();expect_mirror=1;SetLastError(555);CHECK(CvApplyDraw(&r,&gl,dispatch,NULL,&report));CHECK(draws==1&&face_calls==2&&winding==GL_CCW&&report.applied&&report.restored&&!report.poisoned&&!memcmp(matrix,original,64)&&GetLastError()==777);CHECK(CvProgramGateDestroy(r.gate));}
 {CvDrawRequest r=request();CvDrawGl absent=gl;absent.front_face=NULL;CHECK(!CvApplyDraw(&r,&absent,dispatch,NULL,&report));CHECK(draws==1&&!report.applied&&!face_calls&&!memcmp(matrix,original,64));CHECK(CvProgramGateDestroy(r.gate));}
 {CvDrawRequest r=request();fault=1;CHECK(!CvApplyDraw(&r,&gl,dispatch,NULL,&report));CHECK(draws==1&&report.poisoned&&report.restored&&!report.applied&&winding==GL_CCW&&!memcmp(matrix,original,64));CHECK(CvProgramGateDestroy(r.gate));}
 {CvDrawRequest r=request();fault=2;expect_mirror=1;CHECK(!CvApplyDraw(&r,&gl,dispatch,NULL,&report));CHECK(draws==1&&report.poisoned&&!report.restored&&report.applied&&winding==GL_CW&&!memcmp(matrix,original,64));CHECK(CvProgramGateDestroy(r.gate));}
 {CvDrawRequest r=request();expect_mirror=change_context=1;CHECK(!CvApplyDraw(&r,&gl,dispatch,NULL,&report));CHECK(draws==1&&face_calls==1&&!report.restored&&report.poisoned);CHECK(CvProgramGateDestroy(r.gate));}
 {CvDrawRequest r=request();r.facts.role=CV_WORLD;CHECK(!CvApplyDraw(&r,&gl,dispatch,NULL,&report));CHECK(draws==1&&!face_calls&&!memcmp(matrix,original,64));CHECK(CvProgramGateDestroy(r.gate));}
 printf("{\"passed\":%u,\"scope\":\"Owned mirror VP/front-face transaction, exact restoration and fault refusal; no game acceptance\"}\n",passed);return 0;}
