#include "draw_census.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned passed;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed line %d: %s\n",__LINE__,#x);return 1;}passed++;}while(0)
int main(void){
 CvDrawCensus s={0};CvCensusKey k={1,2,3,4,5,4,0,0};unsigned char v[32]={1},f[32]={2};
 CHECK(!CvCensusRecord(&s,1,&k,v,f,3)&&s.total==0);
 CHECK(!CvCensusArm(&s,100,100)&&!CvCensusArm(&s,100,15101)&&!CvCensusArm(&s,0,100));
 CHECK(CvCensusArm(&s,100,12600));
 CHECK(CvCensusRecord(&s,101,&k,v,f,3)&&CvCensusRecord(&s,102,&k,v,f,6));
 CHECK(s.entries==1&&s.total==2);
 uint64_t submitted=0;for(unsigned i=0;i<CV_CENSUS_CAPACITY;i++)submitted+=s.table[i].submitted;CHECK(submitted==9);
 CHECK(CvCensusRecord(&s,103,&k,v,f,0)&&CvCensusRecord(&s,104,&k,v,f,-1));
 uint64_t nonpositive=0;for(unsigned i=0;i<CV_CENSUS_CAPACITY;i++)nonpositive+=s.table[i].nonpositive;CHECK(nonpositive==2);
 CHECK(!CvCensusRecord(&s,105,NULL,v,f,3)&&s.unattributed==1);
 unsigned before=s.entries;k.link_generation++;CHECK(CvCensusRecord(&s,106,&k,v,f,3)&&s.entries==before+1);
 before=s.entries;k.context_generation++;CHECK(CvCensusRecord(&s,107,&k,v,f,3)&&s.entries==before+1);
 before=s.entries;k.group++;CHECK(CvCensusRecord(&s,108,&k,v,f,3)&&s.entries==before+1);
 before=s.entries;k.indexed=1;CHECK(CvCensusRecord(&s,109,&k,v,f,3)&&s.entries==before+1);
 unsigned char other[32]={3};CHECK(!CvCensusRecord(&s,110,&k,other,f,3)&&s.unattributed==2);
 CHECK(!CvCensusArm(&s,111,1000));
 CvCensusPoll(&s,12600);CHECK(s.status==CV_CENSUS_EXPIRED&&s.ended==12600);
 uint64_t total=s.total;CHECK(!CvCensusRecord(&s,12601,&k,v,f,3)&&s.total==total);
 CHECK(!CvCensusArm(&s,12000,12600));
 CHECK(CvCensusArm(&s,13000,14000)&&s.total==0&&s.entries==0);
 CvCensusCancel(&s,13100);CHECK(s.status==CV_CENSUS_CANCELLED&&s.ended==13100);
 CHECK(!CvCensusArm(&s,13101,14000));
 CHECK(CvCensusArm(&s,15000,16000));CvCensusPoll(&s,14999);CHECK(s.status==CV_CENSUS_CLOCK);
 CHECK(CvCensusArm(&s,17000,18000));s.total=UINT64_MAX;CHECK(CvCensusRecord(&s,17001,&k,v,f,3)&&s.total==UINT64_MAX&&s.saturated==1);
 CHECK(CvCensusArm(NULL,1,10)==0);CvCensusCancel(NULL,1);CvCensusPoll(NULL,1);
 CvCensusCancel(&s,17002);CHECK(CvCensusArm(&s,20000,30000));
 for(unsigned i=0;i<1024;i++){k.program=i+1;CvCensusRecord(&s,20001,&k,v,f,3);}
 CHECK(s.entries<=CV_CENSUS_CAPACITY&&s.overflow>0&&s.total==1024);
 uint64_t sum=0;for(unsigned i=0;i<CV_CENSUS_CAPACITY;i++)sum+=s.table[i].draws;
 CHECK(sum+s.overflow+s.unattributed==s.total);
 printf("{\"passed\":%u,\"scope\":\"Owned bounded metadata aggregation; expiry, clock rollback, source/generation isolation, saturation and overflow; no GL or game\"}\n",passed);return 0;
}
