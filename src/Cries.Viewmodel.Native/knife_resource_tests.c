#include "knife_resource.h"
#include "observer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;static unsigned char data[512] __attribute__((aligned(16)));
static const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static void reset(void){memset(data,0,sizeof(data));uint32_t header[8]={0x314d4b43,1,3,3,180,0,0,0};memcpy(data,header,32);memcpy(data+32,identity,64);CvSkinVertex v[3]={{{0,0,0},{0,0,1},{1,0,0,0},{0,0,0,0}},{{1,0,0},{0,0,1},{1,0,0,0},{0,0,0,0}},{{0,1,0},{0,0,1},{1,0,0,0},{0,0,0,0}}};uint32_t indices[3]={0,1,2};memcpy(data+128,v,sizeof(v));memcpy(data+128+sizeof(v),indices,12);CHECK(CvObserverHash(data+128,180,data+96));}
int main(void){
 reset();CvKnifeResource value;CHECK(CvKnifeResourceDecode(data,308,&value));CHECK(value.vertex_count==3&&value.index_count==3&&value.vertices==(const CvSkinVertex*)(data+128)&&!memcmp(value.grip,identity,64));
 CHECK(!CvKnifeResourceDecode(NULL,308,&value));CHECK(!CvKnifeResourceDecode(data,308,NULL));CHECK(!CvKnifeResourceDecode(data+1,308,&value));CHECK(!CvKnifeResourceDecode(data,127,&value));CHECK(!CvKnifeResourceDecode(data,1048577,&value));
 for(unsigned word=0;word<8;word++){reset();data[word*4]^=1;memset(&value,0x61,sizeof(value));CvKnifeResource saved=value;CHECK(!CvKnifeResourceDecode(data,308,&value));CHECK(!memcmp(&value,&saved,sizeof(value)));}
 for(unsigned at=96;at<128;at++){reset();data[at]^=1;CHECK(!CvKnifeResourceDecode(data,308,&value));}
 reset();data[128]^=1;CHECK(!CvKnifeResourceDecode(data,308,&value));reset();((CvSkinVertex*)(data+128))->position[0]=NAN;CHECK(CvObserverHash(data+128,180,data+96));CHECK(!CvKnifeResourceDecode(data,308,&value));
 reset();((uint32_t*)(data+296))[1]=3;CHECK(CvObserverHash(data+128,180,data+96));CHECK(!CvKnifeResourceDecode(data,308,&value));reset();((float*)(data+32))[3]=.1f;CHECK(!CvKnifeResourceDecode(data,308,&value));
 printf("{\"rigidKnifeResourceChecks\":%u,\"immutableDataView\":true,\"gameResourcesRead\":false}\n",checks);return 0;
}
