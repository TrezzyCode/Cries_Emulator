#include "session_snapshot.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"control snapshot line%d\n",__LINE__);return 1;}passed++;}while(0)
int main(void){unsigned passed=0;uint64_t now=10000;CvSessionSnapshot cache={0},out={0},read={1,1,12000,7,{1,.48f,-.363f,120,.33f}};
 CHECK(!CvSessionSnapshotSelect(0,NULL,&cache,now,&out));CHECK(CvSessionSnapshotSelect(1,&read,&cache,now,&out)&&out.revision==7&&out.settings.offset_x==.48f);
 CvSessionSnapshot torn=read;torn.settings.offset_x=-1;torn.lease=999999;torn.revision=99;
 for(unsigned i=0;i<10000;i++)CHECK(CvSessionSnapshotSelect(0,&torn,&cache,now+1,&out)&&out.revision==7&&out.settings.offset_x==.48f&&out.lease==12000);
 CHECK(!CvSessionSnapshotSelect(0,&torn,&cache,12000,&out));CHECK(CvSessionSnapshotSelect(1,&read,&cache,now,&out));
 read.flags=0;CHECK(CvSessionSnapshotSelect(1,&read,&cache,now,&out)&&!out.flags);CHECK(CvSessionSnapshotSelect(0,&torn,&cache,now,&out)&&!out.flags);
 read.flags=3;CHECK(!CvSessionSnapshotSelect(1,&read,&cache,now,&out));CHECK(!CvSessionSnapshotSelect(0,&torn,&cache,now,&out));
 read.flags=5;CHECK(!CvSessionSnapshotSelect(1,&read,&cache,now,&out));CHECK(!CvSessionSnapshotSelect(0,&torn,&cache,now,&out));
 read.flags=1;read.lease=12000;read.revision=8;read.settings.offset_x=.2f;CHECK(CvSessionSnapshotSelect(1,&read,&cache,now,&out)&&out.revision==8&&out.settings.offset_x==.2f);
 read.revision=0;CHECK(!CvSessionSnapshotSelect(1,&read,&cache,now,&out)&&!CvSessionSnapshotSelect(0,&torn,&cache,now,&out));
 printf("{\"passed\":%u,\"scope\":\"Committed control snapshot survives10000 seqlock contentions; no lease extension, immediate committed disable/stop/invalid revocation\"}\n",passed);return 0;
}
