#include "knife_mount.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static void point(const float m[16],const float v[4],float out[4]){for(unsigned r=0;r<4;r++){out[r]=0;for(unsigned c=0;c<4;c++)out[r]+=m[c*4+r]*v[c];}}
int main(void){
 float world[16]={0,1,0,0,-1,0,0,0,0,0,1,0,10,20,30,1};
 float grip[16]={2,0,0,0,0,2,0,0,0,0,2,0,1,2,3,1};
 float vp[16]={1.25f,0,0,0,0,2,0,0,.3f,-.2f,1.001f,1,0,0,-.05f,0};
 float palette[16],projection[16];CHECK(CvKnifeMountBuild(vp,world,grip,palette,projection));CHECK(!memcmp(projection,vp,64));
 const float local[4]={2,3,4,1};float v[4],clip[4];point(palette,local,v);CHECK(v[0]==2&&v[1]==25&&v[2]==41&&v[3]==1);point(projection,v,clip);CHECK(fabsf(clip[0]-14.8f)<1e-5f&&fabsf(clip[1]-41.8f)<1e-5f&&clip[3]==41);
 float host_clip[4];point(vp,v,host_clip);CHECK(!memcmp(host_clip,clip,sizeof(clip)));
 /* Existing X/Y/FOV and left-hand changes must not be re-applied. */
 float mirrored[16];memcpy(mirrored,vp,64);for(unsigned c=0;c<4;c++)mirrored[c*4]=-mirrored[c*4];CHECK(CvKnifeMountBuild(mirrored,world,grip,palette,projection));point(projection,v,host_clip);CHECK(host_clip[0]==-clip[0]&&host_clip[1]==clip[1]&&host_clip[3]==clip[3]);CHECK(!memcmp(projection,mirrored,64));
 CHECK(CvKnifeMountBuild(vp,identity,identity,palette,projection));CHECK(!memcmp(palette,identity,64));
 float alias_world[16],alias_vp[16];memcpy(alias_world,world,64);memcpy(alias_vp,vp,64);CHECK(CvKnifeMountBuild(alias_vp,alias_world,grip,alias_world,alias_vp));point(alias_world,local,v);CHECK(v[0]==2&&v[1]==25&&v[2]==41);CHECK(!memcmp(alias_vp,vp,64));
 CHECK(!CvKnifeMountBuild(vp,world,grip,palette,palette));CHECK(!CvKnifeMountBuild(vp,world,grip,palette,palette+1));
 CHECK(!CvKnifeMountBuild(NULL,world,grip,palette,projection));CHECK(!CvKnifeMountBuild(vp,NULL,grip,palette,projection));CHECK(!CvKnifeMountBuild(vp,world,NULL,palette,projection));CHECK(!CvKnifeMountBuild(vp,world,grip,NULL,projection));CHECK(!CvKnifeMountBuild(vp,world,grip,palette,NULL));
 for(unsigned which=0;which<3;which++)for(unsigned at=0;at<16;at++)for(unsigned bad=0;bad<3;bad++){
  float a[16],b[16],c[16];memcpy(a,vp,64);memcpy(b,world,64);memcpy(c,grip,64);float *m=which==0?a:which==1?b:c;m[at]=bad==0?NAN:bad==1?INFINITY:1000001;
  memset(palette,0x61,64);memset(projection,0x72,64);float old_p[16],old_q[16];memcpy(old_p,palette,64);memcpy(old_q,projection,64);CHECK(!CvKnifeMountBuild(a,b,c,palette,projection));CHECK(!memcmp(palette,old_p,64)&&!memcmp(projection,old_q,64));
 }
 for(unsigned axis=0;axis<3;axis++){float bad[16];memcpy(bad,world,64);for(unsigned r=0;r<3;r++)bad[axis*4+r]=0;CHECK(!CvKnifeMountBuild(vp,bad,grip,palette,projection));}
 float skew[16];memcpy(skew,grip,64);skew[4]=2;skew[5]=0;CHECK(!CvKnifeMountBuild(vp,world,skew,palette,projection));
 for(unsigned at=3;at<16;at+=4){float bad[16];memcpy(bad,grip,64);bad[at]=.5f;CHECK(!CvKnifeMountBuild(vp,world,bad,palette,projection));}
 float zero[16]={0};CHECK(!CvKnifeMountBuild(zero,world,grip,palette,projection));
 float big[16];memcpy(big,grip,64);big[0]=big[5]=big[10]=10000;CHECK(!CvKnifeMountBuild(vp,big,big,palette,projection));
 printf("{\"knifeMountChecks\":%u,\"hostProjectionPreserved\":true,\"liveGripCalibrated\":false,\"runtimeInstalled\":false}\n",checks);return 0;
}
