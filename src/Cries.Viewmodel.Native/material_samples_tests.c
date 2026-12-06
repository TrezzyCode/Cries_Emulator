#include "material_samples.h"
#include "material_binding.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,queries;static GLint fake_unit=3,fake_texture=21;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void APIENTRY uniform(GLuint p,GLint l,GLint *v){if(p!=7||l!=2){*v=-1;return;}queries++;*v=fake_unit;}
static void APIENTRY indexed(GLenum name,GLuint unit,GLint *v){queries++;*v=name==GL_TEXTURE_BINDING_2D&&unit==3?fake_texture:-1;}
int main(void){
 CvMaterialBudget s={0};CHECK(!CvMaterialSelect(&s,1));CHECK(!CvMaterialArm(&s,0,1));CHECK(!CvMaterialArm(&s,100,15101));CHECK(CvMaterialArm(&s,100,12600));
 CHECK(!CvMaterialArm(&s,101,13000));
 unsigned samples=0;for(unsigned i=0;i<100000;i++)samples+=(unsigned)CvMaterialSelect(&s,101);
 CHECK(samples==4&&s.probes==4&&s.eligible==100000&&s.limited>0&&s.random_hits==s.probes+s.limited);
 for(unsigned i=0;i<10000;i++)CvMaterialSelect(&s,201);CHECK(s.probes==8);
 for(unsigned t=301;t<12600;t+=100)for(unsigned i=0;i<10000;i++)CvMaterialSelect(&s,t);
 CHECK(s.probes<=500&&s.random_hits==s.probes+s.limited);
 CvMaterialPoll(&s,12600,12600);CHECK(s.status==2&&!CvMaterialSelect(&s,12601));CHECK(!CvMaterialArm(&s,12000,12600));
 CHECK(CvMaterialArm(&s,13000,14000));CvMaterialPoll(&s,13001,0);CHECK(s.status==3&&!CvMaterialArm(&s,13002,14000));
 CHECK(CvMaterialArm(&s,15000,16000));CvMaterialPoll(&s,14999,16000);CHECK(s.status==4);
 CHECK(CvMaterialArm(&s,17000,30000));s.probes=512;s.random_hits=512;for(unsigned i=0;i<10000;i++)CvMaterialSelect(&s,17001);CHECK(s.probes==512&&s.limited>0);
 CvMaterialPoll(NULL,1,1);CHECK(!CvMaterialArm(NULL,1,2)&&!CvMaterialSelect(NULL,1));
 CvMaterialBindingGl gl={uniform,indexed};GLuint unit=0,texture=0;
 CHECK(CvMaterialBindingRead(&gl,7,2,8,&unit,&texture)&&unit==3&&texture==21&&queries==2);
 queries=0;CHECK(!CvMaterialBindingRead(&gl,7,-1,8,&unit,&texture)&&queries==0&&texture==0&&unit==UINT32_MAX);
 CHECK(!CvMaterialBindingRead(&gl,0,2,8,&unit,&texture)&&queries==0);
 CHECK(!CvMaterialBindingRead(&gl,7,2,4097,&unit,&texture)&&queries==0);
 fake_unit=8;CHECK(!CvMaterialBindingRead(&gl,7,2,8,&unit,&texture)&&queries==1&&texture==0);
 fake_unit=-1;CHECK(!CvMaterialBindingRead(&gl,7,2,8,&unit,&texture)&&queries==2);
 fake_unit=3;fake_texture=0;CHECK(!CvMaterialBindingRead(&gl,7,2,8,&unit,&texture)&&texture==0&&unit==UINT32_MAX);
 gl.indexed=NULL;queries=0;CHECK(!CvMaterialBindingRead(&gl,7,2,8,&unit,&texture)&&queries==0);
 CHECK(sizeof(CvMaterialSample)==96);
 printf("{\"passed\":%u,\"scope\":\"Owned sampling budgets, expiry, cap, cancellation and binding refusal; no game\"}\n",checks);return 0;
}
