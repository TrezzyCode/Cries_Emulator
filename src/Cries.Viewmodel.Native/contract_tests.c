#include "viewmodel.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static unsigned passed;
static void projection(float m[16],double fov){memset(m,0,16*sizeof(float));double y=1/tan(fov*3.141592653589793/360);m[0]=(float)(y*.75);m[5]=(float)y;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static CvFacts facts(void) {
 CvFacts f={0};f.context_generation=1;f.program_generation=2;f.link_generation=3;
 f.scene_sequence=10;f.reset_sequence=20;f.draw_sequence=30;f.role=CV_WEAPON;f.verified_flags=CV_REQUIRED_FLAGS;
 f.scene_viewport[2]=f.current_viewport[2]=320;f.scene_viewport[3]=f.current_viewport[3]=240;
 projection(f.scene_vp,60);projection(f.candidate_vp,40);return f;
}
static void retained(CvFacts f,CvSettings s,unsigned reason){float out[16];CvResult r;CHECK(!CriesViewmodelPlan(&f,&s,out,&r));CHECK((r.reason&reason)!=0);CHECK(!memcmp(out,f.candidate_vp,sizeof(out)));passed++;}
int main(void) {
 CvFacts f=facts();CvSettings s={1,0,0,0,0};float out[16];CvResult r;
 CHECK(CriesViewmodelAbiVersion()==2);passed++;
 for(unsigned degrees=60;degrees<=120;degrees+=30){CvSettings wide={1,0,0,(float)degrees,0};CHECK(CriesViewmodelPlan(&f,&wide,out,&r));CHECK(fabs(atan(1/out[5])*360/3.141592653589793-degrees)<1e-4);CHECK(out[10]==f.candidate_vp[10]&&out[11]==f.candidate_vp[11]&&out[14]==f.candidate_vp[14]&&out[15]==f.candidate_vp[15]);passed++;}
 for(int direction=-1;direction<=1;direction+=2){CvSettings z={1,0,0,0,direction*.1f};CHECK(CriesViewmodelPlan(&f,&z,out,&r));double dz=direction*.1;CHECK(fabs(out[14]-(f.candidate_vp[14]+f.candidate_vp[10]*dz))<1e-6&&fabs(out[15]+dz)<1e-6);double nearGain=1/(1+out[15]),farGain=2/(2+out[15]);CHECK(fabs(nearGain-farGain)>.03);for(unsigned col=0;col<3;col++)CHECK(!memcmp(out+col*4,f.candidate_vp+col*4,4*sizeof(float)));passed++;}
 {CvSettings bad={1,0,0,0,NAN};retained(f,bad,CV_BAD_SETTINGS);bad.offset_z=1.001f;retained(f,bad,CV_BAD_SETTINGS);}
 {CvSettings z={1,0,0,0,.1f};CvFacts bad=f;bad.candidate_vp[2]=.2f;retained(bad,z,CV_BAD_CAMERA);bad=f;bad.candidate_vp[10]=1.002f;retained(bad,z,CV_BAD_CAMERA);}
 s.enabled=0;retained(f,s,CV_DISABLED);s.enabled=1;retained(f,s,CV_NEUTRAL);
 s.target_vertical_degrees=40;retained(f,s,CV_NEUTRAL);s.target_vertical_degrees=0;
 const unsigned expected_reasons[7]={CV_BAD_IDENTITY,CV_NO_COVERAGE,CV_NO_EXCLUSIVE_ACCESS,CV_NOT_GAMEPLAY,CV_BAD_STATE,CV_BAD_IDENTITY,CV_BAD_INTERFACE};
 for(unsigned i=0;i<7;i++){CvFacts bad=f;bad.verified_flags&=~(1u<<i);retained(bad,s,expected_reasons[i]);}
 for(unsigned role=0;role<=CV_HUD;role++)if(role!=CV_WEAPON&&role!=CV_ARMS){CvFacts bad=f;bad.role=role;retained(bad,s,CV_BAD_ROLE);}
 {CvFacts bad=f;bad.program_generation=0;retained(bad,s,CV_BAD_IDENTITY);}
 {CvFacts bad=f;bad.reset_sequence=31;retained(bad,s,CV_BAD_ORDER);}
 {CvFacts bad=f;bad.current_viewport[2]++;retained(bad,s,CV_BAD_STATE);}
 {CvFacts bad=f;bad.current_framebuffer=5;retained(bad,s,CV_BAD_STATE);}
 {CvFacts bad=f;memcpy(bad.candidate_vp,bad.scene_vp,sizeof(bad.scene_vp));retained(bad,s,CV_BAD_CAMERA);}
 {CvFacts bad=f;bad.candidate_vp[0]=NAN;retained(bad,s,CV_BAD_CAMERA);}
 {CvFacts bad=f;bad.candidate_vp[12]=1;retained(bad,s,CV_BAD_CAMERA);}
 {CvSettings bad=s;bad.offset_x=INFINITY;retained(f,bad,CV_BAD_SETTINGS);}
 {CvSettings bad=s;bad.offset_y=1.001f;retained(f,bad,CV_BAD_SETTINGS);bad.offset_x=-1.001f;retained(f,bad,CV_BAD_SETTINGS);}
 {CvSettings bad=s;bad.target_vertical_degrees=121;retained(f,bad,CV_BAD_SETTINGS);}
 {CvFacts huge=f;for(unsigned i=0;i<16;i++){huge.scene_vp[i]*=1.1e38f;huge.candidate_vp[i]*=1.1e38f;}CvSettings narrow=s;narrow.target_vertical_degrees=35;retained(huge,narrow,CV_BAD_CAMERA);}
 for(unsigned axis=0;axis<2;axis++)for(int direction=-1;direction<=1;direction+=2) {
  CvSettings move={1,0,0,0,0};if(axis==0)move.offset_x=(float)direction;else move.offset_y=(float)direction;
  CHECK(CriesViewmodelPlan(&f,&move,out,&r));
  for(unsigned col=0;col<4;col++)for(unsigned row=0;row<4;row++) {
   float expected=f.candidate_vp[col*4+row]+(row==axis?direction*f.candidate_vp[col*4+3]:0);
   CHECK(fabsf(out[col*4+row]-expected)<1e-6f);
  }
  passed++;
 }
 s=(CvSettings){1,0,0,44,0};CHECK(CriesViewmodelPlan(&f,&s,out,&r));CHECK(r.focal_scale<1);
 for(int dx=-1;dx<=1;dx+=2)for(int dy=-1;dy<=1;dy+=2)for(int dz=-1;dz<=1;dz+=2){
  CvSettings base={1,0,0,120,(float)dz},wide={1,(float)dx,(float)dy,120,(float)dz};float reference[16];
  CHECK(CriesViewmodelPlan(&f,&base,reference,&r)&&CriesViewmodelPlan(&f,&wide,out,&r));
  for(unsigned col=0;col<4;col++){CHECK(fabs(out[col*4]-reference[col*4]-dx*reference[col*4+3])<1e-6);CHECK(fabs(out[col*4+1]-reference[col*4+1]-dy*reference[col*4+3])<1e-6);CHECK(out[col*4+2]==reference[col*4+2]&&out[col*4+3]==reference[col*4+3]);}passed++;
 }
 CHECK(CriesViewmodelPlan(&f,&s,out,&r));
 CHECK(fabs(r.original_vertical_degrees-40)<1e-4);passed++;
 s.target_vertical_degrees=36;CHECK(CriesViewmodelPlan(&f,&s,out,&r));CHECK(r.focal_scale>1);passed++;
 {CvSettings combined={1,-.08f,.06f,44,0};CHECK(CriesViewmodelPlan(&f,&combined,out,&r));
  for(unsigned col=0;col<4;col++){
   CHECK(fabs(out[col*4]-(r.focal_scale*f.candidate_vp[col*4]+combined.offset_x*f.candidate_vp[col*4+3]))<1e-6);
   CHECK(fabs(out[col*4+1]-(r.focal_scale*f.candidate_vp[col*4+1]+combined.offset_y*f.candidate_vp[col*4+3]))<1e-6);
   CHECK(out[col*4+2]==f.candidate_vp[col*4+2]&&out[col*4+3]==f.candidate_vp[col*4+3]);
  }passed++;
 }
 {float alias[16];CvFacts a=f;memcpy(alias,a.candidate_vp,sizeof(alias));CHECK(CriesViewmodelPlan(&a,&s,a.candidate_vp,&r));CHECK(memcmp(alias,a.candidate_vp,sizeof(alias))!=0);passed++;}
 {CvFacts a=f;a.role=CV_ARMS;float arms[16];CHECK(CriesViewmodelPlan(&a,&s,arms,&r));CHECK(CriesViewmodelPlan(&f,&s,out,&r));CHECK(!memcmp(arms,out,sizeof(arms)));passed++;}
 {CvSettings right={1,.2f,-.1f,90,.1f},left=right;float a[16],b[16];left.enabled=3;CHECK(CriesViewmodelPlan(&f,&right,a,&r)&&CriesViewmodelPlan(&f,&left,b,&r));for(unsigned col=0;col<4;col++){CHECK(b[col*4]==-a[col*4]);CHECK(!memcmp(b+col*4+1,a+col*4+1,12));}passed++;left=(CvSettings){3,0,0,0,0};CHECK(CriesViewmodelPlan(&f,&left,b,&r)&&b[0]==-f.candidate_vp[0]);left.enabled=2;retained(f,left,CV_BAD_SETTINGS);}
 printf("{\"passed\":%u,\"scope\":\"Standalone native planning contract; no emulator integration\"}\n",passed);return 0;
}
