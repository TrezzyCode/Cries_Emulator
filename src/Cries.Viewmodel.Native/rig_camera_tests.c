#include "rig_camera.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static void multiply(const float *a,const float *b,float *c){for(unsigned j=0;j<4;j++)for(unsigned i=0;i<4;i++){c[j*4+i]=0;for(unsigned k=0;k<4;k++)c[j*4+i]+=a[k*4+i]*b[j*4+k];}}
static void equivalent(const float *a,const float *b){for(unsigned i=0;i<16;i++)CHECK(fabsf(a[i]-b[i])<2e-4f);}
int main(void){
 const float native_projection[16]={1.2f,0,0,0,0,1.6f,0,0,.12f,-.17f,1.005f,1,0,0,-.1f,0};
 const float views[3][16]={{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},{0,1,0,0,-1,0,0,0,0,0,1,0,4,-9,-2,1},{0,0,-1,0,1,0,0,0,0,-1,0,0,-11,3,7,1}};
 for(unsigned view=0;view<3;view++)for(unsigned variant=0;variant<4;variant++){
  float projection[16],original[16],active[16],actual[16],expected[16];memcpy(projection,native_projection,64);
  if(variant&1){for(unsigned c=0;c<4;c++){projection[c*4]*=-.75f;projection[c*4+1]*=.75f;projection[c*4]+=.37f*projection[c*4+3];projection[c*4+1]-=.272f*projection[c*4+3];}}
  if(variant&2){projection[15]=.21f;projection[12]=-.13f;projection[13]=.07f;}
  multiply(native_projection,views[view],original);multiply(projection,views[view],active);
  CHECK(CvRigCameraProjection(original,active,.025f,20,actual));memcpy(expected,projection,64);for(unsigned row=0;row<4;row++)expected[row]=-expected[row];
  float a=(20.f+.025f)/(20.f-.025f),b=-2.f*20.f*.025f/(20.f-.025f);for(unsigned c=0;c<4;c++)expected[c*4+2]=a*expected[c*4+3]+(c==3?b:0);equivalent(actual,expected);
  for(unsigned i=0;i<16;i++){original[i]*=4.25f;active[i]*=4.25f;}CHECK(CvRigCameraProjection(original,active,.025f,20,actual));equivalent(actual,expected);
 }
 float actual[16],original[16],active[16];memcpy(original,native_projection,64);memcpy(active,native_projection,64);CHECK(CvRigCameraProjection(original,active,.025f,20,original));
 CHECK(!CvRigCameraProjection(NULL,active,.025f,20,actual));CHECK(!CvRigCameraProjection(active,NULL,.025f,20,actual));CHECK(!CvRigCameraProjection(active,active,.025f,20,NULL));
 for(unsigned which=0;which<2;which++)for(unsigned i=0;i<16;i++){memcpy(original,native_projection,64);memcpy(active,native_projection,64);(which?active:original)[i]=NAN;memset(actual,0x61,64);float saved[16];memcpy(saved,actual,64);CHECK(!CvRigCameraProjection(original,active,.025f,20,actual));CHECK(!memcmp(actual,saved,64));}
 memcpy(original,native_projection,64);original[3]=original[7]=original[11]=0;original[15]=1;CHECK(!CvRigCameraProjection(original,native_projection,.025f,20,actual));
 memcpy(original,native_projection,64);original[4]=.6f;CHECK(!CvRigCameraProjection(original,native_projection,.025f,20,actual));
 CHECK(!CvRigCameraProjection(native_projection,native_projection,0,20,actual));CHECK(!CvRigCameraProjection(native_projection,native_projection,.5f,.1f,actual));

 /* The classifier must agree with the projection function on every case. */
 {float cases[8][16],act[16],out[16];for(unsigned k=0;k<8;k++)memcpy(cases[k],native_projection,64);
  cases[1][3]=cases[1][7]=cases[1][11]=0;cases[1][15]=1;cases[2][4]=.6f;memset(cases[3],0,64);cases[4][2]=NAN;cases[5][0]*=3;cases[6][12]=5e6f;cases[7][5]=-cases[7][5];
  for(unsigned k=0;k<8;k++){memcpy(act,native_projection,64);int ok=CvRigCameraProjection(cases[k],act,.025f,20,out);unsigned why=CvRigCameraProjectionDiagnose(cases[k],act,.025f,20);CHECK((why==0)==(ok!=0));if(!ok)CHECK((why>>20)>=1&&(why>>20)<=9);}
  memcpy(act,native_projection,64);CHECK(CvRigCameraProjectionDiagnose(act,act,.025f,20)==0);
  memset(cases[3],0,64);{unsigned why=CvRigCameraProjectionDiagnose(cases[3],act,.025f,20);CHECK((why>>20)==4&&(why&(1u<<18)));}
  memcpy(cases[2],native_projection,64);cases[2][4]=.6f;{unsigned why=CvRigCameraProjectionDiagnose(cases[2],act,.025f,20);CHECK((why>>20)==6);}
  {float skew[16],other[16];memcpy(skew,native_projection,64);skew[4]=.6f;memcpy(other,native_projection,64);unsigned why=CvRigCameraProjectionDiagnose(skew,other,.025f,20);CHECK(((why>>8)&15u)<15u&&((why>>4)&15u)==0u);
   memcpy(skew,native_projection,64);memcpy(other,native_projection,64);other[3]+=.5f;other[7]+=.5f;why=CvRigCameraProjectionDiagnose(skew,other,.025f,20);CHECK(((why>>4)&15u)>0u&&((why>>8)&15u)<15u);
   memcpy(other,native_projection,64);memset(skew,0,64);why=CvRigCameraProjectionDiagnose(skew,other,.025f,20);CHECK(((why>>4)&15u)==15u);}
  {float o[16],a[16],s[16];for(unsigned i=0;i<16;i++){o[i]=1.0f+i;a[i]=-100.5f*i-3.25f;s[i]=.001f*(i+1);}
   for(unsigned i=0;i<48;i++){unsigned w=CvRigCameraDumpWord(o,a,s,i);CHECK((w>>24)==0xABu&&((w>>18)&63u)==i);uint32_t bits=((w>>2)&0xFFFFu)<<16;float f;memcpy(&f,&bits,4);const float *m=i<16?o:i<32?a:s;float expect=m[i&15];CHECK(fabsf(f-expect)<=fabsf(expect)*.01f+1e-9f);}
   CHECK((CvRigCameraDumpWord(o,a,s,48)>>18&63u)==0);CHECK(((CvRigCameraDumpWord(o,a,s,5)>>24)&15u)>10u);}
  CHECK((CvRigCameraProjectionDiagnose(NULL,act,.025f,20)>>20)==1);}
 printf("{\"rigCameraChecks\":%u,\"hostClipXYAndHandednessRetained\":true,\"privateRigDepthOnly\":true,\"runtimeInstalled\":false}\n",checks);return 0;
}
