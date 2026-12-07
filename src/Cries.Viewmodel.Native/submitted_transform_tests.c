#include "submitted_transform.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static CvSubmittedKey key={1,2,3,4,5};
static const char *names[4]={"hlslcc_mtx4x4unity_ObjectToWorld[0]","hlslcc_mtx4x4unity_ObjectToWorld[1]","hlslcc_mtx4x4unity_ObjectToWorld[2]","hlslcc_mtx4x4unity_ObjectToWorld[3]"};
static int loc[4]={2,7,19,30};
static CvSubmittedTransform c;
static CvSubmittedSnapshot out;
static uint64_t serial;
static float matrix[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, .2f,-.3f,.4f,1};
static void metadata(void){CvSubmittedInterface(&c,&key,++serial,10,names[0],0x8b52,4);for(unsigned i=0;i<4;i++)CvSubmittedLocation(&c,&key,++serial,10,names[i],loc[i]);}
static void init(int lease){serial=1;CHECK(CvSubmittedBind(&c,&key,serial,10));metadata();if(lease)CHECK(CvSubmittedBegin(&c,&key,10,12510));}
static void full(uint64_t now){CvSubmittedUniform4(&c,&key,++serial,now,loc[0],4,matrix);}
static int read(uint64_t now){return CvSubmittedRead(&c,&key,now,&out);}
int main(void){
 const float *poison=(const float *)(uintptr_t)1;
 init(0);CvSubmittedUniform4(&c,&key,++serial,11,loc[0],4,poison);CHECK(!read(11));CHECK(c.columns==0);
 CHECK(CvSubmittedBegin(&c,&key,12,100));CHECK(!read(12));full(13);CHECK(read(13));CHECK(!memcmp(out.matrix,matrix,64));CHECK(out.last_submit==13);
 CHECK(!CvSubmittedBegin(&c,&key,14,150));CHECK(read(14));CHECK(!read(100));CHECK(c.columns==0&&c.deadline==0);
 CvSubmittedUniform4(&c,&key,++serial,101,loc[0],4,poison);CHECK(!read(101));
 CHECK(!CvSubmittedBegin(&c,&key,102,12603));CHECK(!CvSubmittedBegin(&c,&key,102,102));
 CHECK(CvSubmittedBegin(&c,&key,103,200));CHECK(!read(103));full(104);CHECK(read(104));CvSubmittedEnd(&c);CHECK(!read(104));
 init(1);for(unsigned i=0;i<4;i++){CvSubmittedUniform4(&c,&key,++serial,11+i,loc[i],1,matrix+4*i);CHECK(read(11+i)==(i==3));}CHECK(!memcmp(out.matrix,matrix,64));
 matrix[12]=.8f;CvSubmittedUniform4(&c,&key,++serial,15,loc[3],1,matrix+12);CHECK(read(15)&&out.matrix[12]==.8f);
 CvSubmittedUniform4(&c,&key,++serial,16,-1,999,poison);CHECK(read(16));
 CvSubmittedUniform4(&c,&key,++serial,17,999,999,poison);CHECK(read(17));
 CvSubmittedUniform4(&c,&key,++serial,18,loc[3],2,poison);CHECK(!read(18));full(19);CHECK(read(19));
 CvSubmittedUniform4(&c,&key,++serial,20,loc[0],0,poison);CHECK(!read(20));
 for(unsigned variant=0;variant<5;variant++){
  init(1);full(11);CHECK(read(11));float bad[16];memcpy(bad,matrix,64);bad[variant]=variant==0?NAN:variant==1?INFINITY:variant==2?1000001.f:1.f;
  if(variant==4)bad[15]=0;CvSubmittedUniform4(&c,&key,++serial,12,loc[0],4,bad);CHECK(!read(12));
 }
 for(unsigned variant=0;variant<5;variant++){
  init(1);full(11);CHECK(read(11));CvSubmittedKey other=key;
  if(variant==0)other.context_generation++;if(variant==1)other.share_group++;if(variant==2)other.program_generation++;if(variant==3)other.link_generation++;if(variant==4)other.program++;
  memset(&out,0xa5,sizeof(out));CHECK(!CvSubmittedRead(&c,&other,12,&out));CvSubmittedSnapshot zero={0};CHECK(!memcmp(&out,&zero,sizeof(out)));
  CHECK(!read(13));CHECK(CvSubmittedBind(&c,&key,1,14));CHECK(c.columns==0&&!c.interface_known);
 }
 init(1);full(11);CvSubmittedUnknown(&c,&key,++serial,12);CHECK(!read(12));full(13);CHECK(read(13));
 init(1);full(11);CHECK(read(11));CvSubmittedKey shared=key;shared.context_generation++;
 CHECK(CvSubmittedRecontext(&c,&shared,12));CHECK(c.columns==0&&c.location_mask==15&&c.interface_known&&c.deadline==12510);
 CHECK(!CvSubmittedRead(&c,&shared,12,&out));CvSubmittedUniform4(&c,&shared,++serial,13,loc[0],4,matrix);CHECK(CvSubmittedRead(&c,&shared,13,&out));CHECK(!memcmp(out.matrix,matrix,64));
 CHECK(CvSubmittedRecontext(&c,&shared,14));CHECK(CvSubmittedRead(&c,&shared,14,&out));shared.share_group++;
 CHECK(!CvSubmittedRecontext(&c,&shared,15));CHECK(c.bad&&!c.location_mask&&!c.interface_known);
 init(1);full(11);CHECK(read(11));CvSubmittedInvalidate(&c);CHECK(!read(12)&&c.bad&&!c.location_mask&&!c.interface_known);full(13);CHECK(!read(13));CHECK(!CvSubmittedBegin(&c,&key,14,100));
 init(1);full(11);CvSubmittedUniform4(&c,&key,serial,12,loc[0],4,poison);CHECK(!read(12)&&c.bad);
 init(1);full(11);CHECK(!read(9)&&c.bad);
 init(1);CvSubmittedInterface(&c,&key,++serial,11,names[0],0x8b5c,1);full(12);CHECK(!read(12)&&c.bad);
 init(1);CvSubmittedLocation(&c,&key,++serial,11,"unrelated",loc[0]);full(12);CHECK(!read(12)&&c.bad);
 init(1);CvSubmittedLocation(&c,&key,++serial,11,names[2],loc[0]);full(12);CHECK(!read(12)&&c.bad);
 init(1);CvSubmittedLocation(&c,&key,++serial,11,names[2],77);full(12);CHECK(!read(12)&&c.bad);
 serial=1;CHECK(CvSubmittedBind(&c,&key,serial,10));CvSubmittedLocation(&c,&key,++serial,10,"unrelated",loc[0]);metadata();CHECK(c.bad);
 serial=1;CHECK(CvSubmittedBind(&c,&key,serial,10));CHECK(CvSubmittedBegin(&c,&key,10,100));CvSubmittedUniform4(&c,&key,++serial,11,2,4,poison);CHECK(!read(11));
 for(unsigned i=0;i<33;i++){init(0);for(unsigned j=0;j<=i;j++){char name[24];snprintf(name,sizeof(name),"other%u",j);CvSubmittedLocation(&c,&key,++serial,11,name,100+(int)j);}CHECK(c.bad==(i==32));}
 CvSubmittedKey invalid=key;invalid.link_generation=0;CHECK(!CvSubmittedBind(&c,&invalid,1,0));CHECK(!read(0));CHECK(!CvSubmittedBind(NULL,&key,1,0));
 printf("{\"submittedTransformChecks\":%u,\"glCalls\":0,\"runtimeInstalled\":false}\n",checks);return 0;
}
