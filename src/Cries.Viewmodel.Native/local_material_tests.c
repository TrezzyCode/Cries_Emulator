#include "local_material.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,draws,binds;static int fault,fail_stage,expect_private,unexpected;static GLuint binding,sampler,active,program;static HGLRC context;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static HGLRC WINAPI current(void){return context;}
static void APIENTRY integer(GLenum n,GLint *v){*v=n==GL_CURRENT_PROGRAM?(GLint)program:n==GL_ACTIVE_TEXTURE?(GLint)active:-1;}
static void APIENTRY indexed(GLenum n,GLuint unit,GLint *v){*v=unit!=3?-1:n==GL_TEXTURE_BINDING_2D?(GLint)binding:n==GL_SAMPLER_BINDING?(GLint)sampler:-1;}
static GLboolean APIENTRY is_texture(GLuint t){return (GLboolean)(t==21||t==22);}
static void APIENTRY bind_unit(GLuint unit,GLuint t){binds++;if(unit!=3){unexpected++;return;}if((fault==1&&binds==1)||(fault==2&&binds==2))return;binding=t;}
static int validate(void *owner,unsigned stage){if(owner!=(void*)(uintptr_t)123)unexpected++;return fail_stage!=(int)stage;}
static void dispatch(void *unused);
static void recursive(void *unused){(void)unused;CvLocalMaterialReport nested;CvLocalMaterialDraw(NULL,NULL,dispatch,NULL,&nested);if(nested.drawn||!nested.faulted||nested.reason!=CV_LOCAL_REENTRY)unexpected++;draws++;SetLastError(777);}
static void dispatch(void *unused){(void)unused;draws++;if(binding!=(expect_private?22u:21u))unexpected++;if(fault==3)context=(HGLRC)(uintptr_t)2;if(fault==4)sampler=8;if(fault==5)program=8;SetLastError(777);}
static CvLocalMaterialRequest setup(void){draws=binds=unexpected=0;fault=expect_private=0;fail_stage=-1;binding=21;sampler=9;active=GL_TEXTURE1;program=7;context=(HGLRC)(uintptr_t)1;return (CvLocalMaterialRequest){1,2,3,4,5,6,7,3,21,22,8,1,validate,(void*)(uintptr_t)123};}
int main(void){CvLocalMaterialGl g={current,integer,indexed,bind_unit,is_texture};CvLocalMaterialReport out;
 {CvLocalMaterialRequest r=setup();expect_private=1;SetLastError(555);CHECK(CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out));CHECK(out.applied&&out.restored&&out.drawn&&!out.faulted&&draws==1&&binds==2&&binding==21&&active==GL_TEXTURE1&&sampler==9&&program==7&&!unexpected&&GetLastError()==777);}
 {CvLocalMaterialRequest r=setup();r.qualified=0;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&!out.applied&&out.reason==CV_LOCAL_UNQUALIFIED&&!unexpected);}
 {CvLocalMaterialRequest r=setup();r.resource_generation=0;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&out.reason==CV_LOCAL_ARGUMENT);}
 {CvLocalMaterialRequest r=setup();r.replacement=21;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds);}
 {CvLocalMaterialRequest r=setup();r.unit=8;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds);}
 {CvLocalMaterialRequest r=setup();r.max_units=4097;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds);}
 {CvLocalMaterialRequest r=setup();fail_stage=0;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&out.reason==CV_LOCAL_IDENTITY);}
 {CvLocalMaterialRequest r=setup();r.original=20;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&out.reason==CV_LOCAL_SNAPSHOT);}
 {CvLocalMaterialRequest r=setup();r.replacement=999;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&out.reason==CV_LOCAL_SNAPSHOT);}
 {CvLocalMaterialRequest r=setup();r.context=2;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&!binds&&out.reason==CV_LOCAL_CONTEXT);}
 {CvLocalMaterialRequest r=setup();fault=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binds==2&&binding==21&&out.faulted&&out.restored&&!out.applied&&!unexpected);}
 {CvLocalMaterialRequest r=setup();fail_stage=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binds==2&&binding==21&&out.faulted&&out.restored&&!unexpected);}
 {CvLocalMaterialRequest r=setup();fault=2;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binds==2&&binding==22&&out.faulted&&!out.restored&&!unexpected);}
 {CvLocalMaterialRequest r=setup();fault=3;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binds==1&&out.faulted&&!out.restored&&!unexpected);}
 {CvLocalMaterialRequest r=setup();fault=4;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binding==21&&out.faulted&&!out.restored);}
 {CvLocalMaterialRequest r=setup();fault=5;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binding==21&&out.faulted&&!out.restored);}
 {CvLocalMaterialRequest r=setup();fail_stage=2;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binding==21&&out.faulted&&out.restored);}
 {CvLocalMaterialRequest r=setup();fail_stage=3;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binds==1&&binding==22&&out.faulted&&!out.restored);}
 {CvLocalMaterialRequest r=setup();fail_stage=4;expect_private=1;CHECK(!CvLocalMaterialDraw(&r,&g,dispatch,NULL,&out)&&draws==1&&binding==21&&out.faulted&&out.restored);}
 {CvLocalMaterialRequest r=setup();CvLocalMaterialGl absent=g;absent.bind_unit=NULL;CHECK(!CvLocalMaterialDraw(&r,&absent,dispatch,NULL,&out)&&draws==1&&!binds);}
 {setup();CHECK(!CvLocalMaterialDraw(NULL,&g,dispatch,NULL,&out)&&draws==1&&!binds);}
 {CvLocalMaterialRequest r=setup();CHECK(!CvLocalMaterialDraw(&r,&g,NULL,NULL,&out)&&!draws&&!binds);}
 {CvLocalMaterialRequest r=setup();CHECK(!CvLocalMaterialDraw(&r,&g,recursive,NULL,&out)&&draws==1&&binds==2&&binding==21&&out.faulted&&out.restored&&(out.reason&CV_LOCAL_REENTRY)&&!unexpected);}
 printf("{\"passed\":%u,\"scope\":\"Owned draw-local texture binding, exact restore, disabled/unqualified/generation refusal, silent setter failure and lost-context/lifetime faults; no game or classifier\"}\n",checks);return 0;
}
