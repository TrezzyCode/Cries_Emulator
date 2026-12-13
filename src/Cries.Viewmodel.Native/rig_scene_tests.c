#include "rig_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static uint32_t blob[20000];static const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static size_t fixture(unsigned version,unsigned frames){
 memset(blob,0,sizeof(blob));uint32_t h[8]={0x31534743,version,1,frames,720,480,version-1,0};memcpy(blob,h,32);memcpy((unsigned char*)blob+32,identity,64);size_t at=96;
 if(version==2){for(unsigned i=0;i<frames;i++)blob[at/4+i]=1;at+=frames*4;}
 uint32_t part[4]={3,3,1,0x9ed8f2};memcpy((unsigned char*)blob+at,part,16);at+=16;
 CvSkinVertex v[3]={0};for(unsigned i=0;i<3;i++){v[i].position[0]=(float)i/4;v[i].normal[2]=1;v[i].weights[0]=1;}memcpy((unsigned char*)blob+at,v,sizeof(v));at+=sizeof(v);
 uint32_t ix[3]={0,1,2};memcpy((unsigned char*)blob+at,ix,12);at+=12;
 for(unsigned f=0;f<frames;f++){memcpy((unsigned char*)blob+at,identity,64);at+=64;}return at;
}
static void refused(size_t bytes){CvRigScene s,before;memset(&s,0xa5,sizeof(s));before=s;CHECK(!CvRigSceneDecode(blob,bytes,&s));CHECK(!memcmp(&s,&before,sizeof(s)));}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 CvRigScene s;size_t bytes=fixture(1,2);CHECK(CvRigSceneDecode(blob,bytes,&s));CHECK(s.count==1&&s.frames==2&&s.version==1&&CvRigSceneVisibility(&s,0)==1);CHECK(CvRigScenePalette(&s,0,1)==s.parts[0].palettes+16);CHECK(!CvRigScenePalette(&s,1,0)&&!CvRigScenePalette(&s,0,2)&&!CvRigSceneVisibility(&s,2));
 refused(bytes-1);refused(bytes+1);CHECK(!CvRigSceneDecode((unsigned char*)blob+1,bytes,&s));CHECK(!CvRigSceneDecode(NULL,bytes,&s)&&!CvRigSceneDecode(blob,bytes,NULL));
 for(unsigned at=0;at<8;at++){uint32_t saved=blob[at];blob[at]=UINT32_MAX;refused(bytes);blob[at]=saved;}
 blob[2]=0;refused(bytes);blob[2]=1;blob[3]=1;refused(bytes);blob[3]=121;refused(bytes);blob[3]=2;
 blob[4]=63;refused(bytes);blob[4]=720;blob[5]=1081;refused(bytes);blob[5]=480;
 float nan=NAN;memcpy((unsigned char*)blob+32,&nan,4);refused(bytes);bytes=fixture(1,2);
 for(unsigned field=0;field<4;field++){uint32_t saved=blob[24+field];blob[24+field]=UINT32_MAX;refused(bytes);blob[24+field]=saved;}
 CvSkinVertex *v=(CvSkinVertex*)((unsigned char*)blob+112);v[0].weights[0]=0;refused(bytes);v[0].weights[0]=1;v[0].joints[0]=1;refused(bytes);v[0].joints[0]=0;v[0].normal[2]=NAN;refused(bytes);bytes=fixture(1,2);
 uint32_t *ix=(uint32_t*)((unsigned char*)blob+112+3*sizeof(CvSkinVertex));ix[2]=3;refused(bytes);bytes=fixture(1,2);memcpy((unsigned char*)blob+bytes-4,&nan,4);refused(bytes);
 bytes=fixture(2,600);CHECK(CvRigSceneDecode(blob,bytes,&s)&&s.frames==600);CHECK(CvRigSceneVisibility(&s,599)==1);blob[24+599]=0;CHECK(CvRigSceneDecode(blob,bytes,&s)&&CvRigSceneVisibility(&s,599)==0);blob[24+599]=2;refused(bytes);bytes=fixture(2,2);CHECK(CvRigSceneDecode(blob,bytes,&s));
 uint32_t frame=999;unsigned finished=999;CHECK(!CvRigSceneFrame(1,2000,0,0,&frame,&finished)&&frame==999&&finished==999);CHECK(!CvRigSceneFrame(601,2000,0,0,&frame,&finished));CHECK(!CvRigSceneFrame(2,0,0,0,&frame,&finished));CHECK(!CvRigSceneFrame(2,60001,0,0,&frame,&finished));CHECK(!CvRigSceneFrame(2,2000,0,2,&frame,&finished));CHECK(!CvRigSceneFrame(2,2000,0,0,NULL,&finished));
 {uint32_t f=0,g=0;float a=-1;unsigned done=0;
  CHECK(CvRigSceneBlend(61,1000,0,0,&f,&g,&a)&&f==0&&g==1&&a==0.0f);CHECK(CvRigSceneBlend(61,1000,25,0,&f,&g,&a)&&f==1&&g==2&&a==0.5f);
  CHECK(CvRigSceneBlend(61,1000,1000,0,&f,&g,&a)&&f==60&&g==60&&a==0.0f);CHECK(CvRigSceneBlend(61,1000,1025,1,&f,&g,&a)&&f==1&&g==2&&a==0.5f);
  CHECK(!CvRigSceneBlend(61,0,1,0,&f,&g,&a));CHECK(!CvRigSceneBlend(61,1000,1,0,&f,NULL,&a));
  for(unsigned ms=0;ms<3000;ms+=7){uint32_t whole=0;CHECK(CvRigSceneBlend(91,1500,ms,1,&f,&g,&a)&&CvRigSceneFrame(91,1500,ms,1,&whole,&done)&&f==whole&&g>=f&&g<91&&a>=0.0f&&a<1.0f);}
 }
 for(unsigned n=2;n<=600;n++){CHECK(CvRigSceneFrame(n,2000,0,0,&frame,&finished)&&frame==0&&!finished);CHECK(CvRigSceneFrame(n,2000,2000,0,&frame,&finished)&&frame==n-1&&finished);CHECK(CvRigSceneFrame(n,2000,UINT64_MAX,0,&frame,&finished)&&frame==n-1&&finished);CHECK(CvRigSceneFrame(n,2000,2000,1,&frame,&finished)&&!frame&&!finished);CHECK(CvRigSceneFrame(n,2000,UINT64_MAX,1,&frame,&finished)&&frame==(UINT64_MAX%2000)*(n-1)/2000&&!finished);}
 for(int i=1;i<argc;i++){FILE *f=fopen(argv[i],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long size=ftell(f);CHECK(size>0&&(unsigned long)size<=CV_RIG_BYTES);rewind(f);void *data=malloc((size_t)size);CHECK(data);CHECK(fread(data,1,(size_t)size,f)==(size_t)size);CHECK(!fclose(f));CHECK(CvRigSceneDecode(data,(size_t)size,&s));CHECK(CvRigSceneVisibility(&s,s.frames-1)!=0);free(data);}
 printf("{\"rigSceneChecks\":%u,\"privateScenes\":%d,\"runtimeInstalled\":false,\"actionDetection\":false}\n",checks,argc-1);return 0;
}
