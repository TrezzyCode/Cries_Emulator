#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "observer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;static CvSubmittedSnapshot result;
static const char vertex[]="owned submitted-route vertex",fragment[]="owned submitted-route fragment";
static const char *names[4]={"hlslcc_mtx4x4unity_ObjectToWorld[0]","hlslcc_mtx4x4unity_ObjectToWorld[1]","hlslcc_mtx4x4unity_ObjectToWorld[2]","hlslcc_mtx4x4unity_ObjectToWorld[3]"};
static int loc[4]={4,8,12,16};static float matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,.2f,-.3f,.4f,1};
static void shaders(CvObserver *o){CvShaderCreate(o,1,11,CV_GL_VERTEX);CvShaderSource(o,1,11,vertex,strlen(vertex));CvShaderCompile(o,1,11);CvShaderCompileResult(o,1,11,1);CvShaderCreate(o,1,12,CV_GL_FRAGMENT);CvShaderSource(o,1,12,fragment,strlen(fragment));CvShaderCompile(o,1,12);CvShaderCompileResult(o,1,12,1);}
static void program(CvObserver *o){CvProgramCreate(o,1,20);CvProgramAttach(o,1,20,11,1);CvProgramAttach(o,1,20,12,1);CvProgramLink(o,1,20);CvProgramLinkResult(o,1,20,1);CvProgramUse(o,1,20);}
static void metadata(CvObserver *o){CvMatrixInterface(o,1,20,names[0],CV_GL_FLOAT_VEC4,4);for(unsigned i=0;i<4;i++)CvUniformLocation(o,1,20,names[i],loc[i]);}
static CvObserver *fixture(unsigned role){CvObservedCatalog c={0};CHECK(CvObserverHash(vertex,strlen(vertex),c.vertex));CHECK(CvObserverHash(fragment,strlen(fragment),c.fragment));c.role=role;c.matrix_name="vp";CvObserver *o=CvObserverCreate(&c,1);CHECK(o);CvContextCreate(o,100,0);CvMakeCurrent(o,1,100,1);shaders(o);program(o);return o;}
static int read(CvObserver *o){return CvObserverSubmittedRead(o,1,GetTickCount64(),&result);}
static void begin(CvObserver *o){uint64_t now=GetTickCount64();CHECK(CvObserverSubmittedBegin(o,now,now+12500));}
static void full(CvObserver *o){CvUniform4(o,1,loc[0],4,matrix);}
int main(void){
 CvObserver *o=fixture(CV_WEAPON);metadata(o);full(o);CHECK(!read(o));begin(o);CHECK(!read(o));full(o);CHECK(read(o));CHECK(!memcmp(result.matrix,matrix,64));CvSubmittedKey first=result.key;
 CHECK(!CvObserverSubmittedBegin(o,GetTickCount64(),GetTickCount64()+12500));CvObserverSubmittedEnd(o);CHECK(!read(o));begin(o);CHECK(!read(o));
 for(unsigned i=0;i<4;i++){CvUniform4(o,1,loc[i],1,matrix+4*i);CHECK(read(o)==(i==3));}
 CvContextCreate(o,200,100);CvMakeCurrent(o,1,200,1);CvProgramUse(o,1,20);CHECK(!read(o));full(o);CHECK(read(o));CHECK(result.key.context_generation!=first.context_generation&&result.key.share_group==first.share_group);
 CvMakeCurrent(o,1,100,1);CHECK(!read(o));CvUniform4(o,1,loc[0],1,matrix);CHECK(!read(o));full(o);CHECK(read(o));CHECK(result.key.context_generation==first.context_generation);
 CvContextDelete(o,200,1);CHECK(read(o));CvProgramLink(o,1,20);CHECK(!read(o));CvProgramLinkResult(o,1,20,1);metadata(o);CHECK(!read(o));full(o);CHECK(read(o));CHECK(result.key.link_generation!=first.link_generation);
 CvProgramInvalidate(o,1,20);CHECK(!read(o));full(o);CHECK(!read(o));CvProgramLink(o,1,20);CvProgramLinkResult(o,1,20,1);metadata(o);full(o);CHECK(read(o));
 CvProgramDelete(o,1,20);CHECK(!read(o));CvProgramUse(o,1,0);program(o);metadata(o);CHECK(!read(o));full(o);CHECK(read(o));CHECK(result.key.program_generation!=first.program_generation);
 CvObserverLoss(o);memset(&result,0xa5,sizeof(result));CHECK(!read(o));CvSubmittedSnapshot zero={0};CHECK(!memcmp(&result,&zero,sizeof(result)));CvObserverDestroy(o);
 o=fixture(CV_ARMS);begin(o);full(o);CHECK(!read(o));metadata(o);full(o);CHECK(read(o));CvObserverDestroy(o);
 o=fixture(CV_WORLD);metadata(o);begin(o);full(o);CHECK(!read(o));CvObserverDestroy(o);
 o=fixture(CV_WEAPON);metadata(o);begin(o);CvMatrixInterface(o,1,20,names[0],0x8b5c,1);full(o);CHECK(!read(o));metadata(o);full(o);CHECK(!read(o));CvObserverDestroy(o);
 o=fixture(CV_WEAPON);metadata(o);begin(o);full(o);CHECK(read(o));CvUniformLocation(o,1,20,"unknown_alias",loc[0]);CHECK(!read(o));CvObserverDestroy(o);
 o=fixture(CV_WEAPON);metadata(o);begin(o);full(o);CHECK(read(o));CvUniform4(o,1,loc[0],0,NULL);CHECK(!read(o));full(o);CHECK(read(o));CvObserverDestroy(o);
 printf("{\"submittedObserverChecks\":%u,\"glCalls\":0,\"runtimeInstalled\":false}\n",checks);return 0;
}
