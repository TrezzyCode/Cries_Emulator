#include "submitted_record.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;static CvSubmittedRecorder recorder;static CvSubmittedRecord out[64];
static CvSubmittedSnapshot snapshot;static unsigned char vertex[32],fragment[32];
static void init(void){memset(&recorder,0,sizeof(recorder));memset(&snapshot,0,sizeof(snapshot));snapshot.key=(CvSubmittedKey){1,2,3,4,5};snapshot.sequence=6;snapshot.last_submit=10;snapshot.matrix[0]=snapshot.matrix[5]=snapshot.matrix[10]=snapshot.matrix[15]=1;memset(vertex,0x12,32);memset(fragment,0x34,32);}
static void observe(uint64_t tick,uint64_t draw){CvSubmittedRecordObserve(&recorder,tick,draw,22,1,4,3,0,vertex,fragment,&snapshot);}
static void begin(void){CHECK(CvSubmittedRecordArm(&recorder,9,1,10,12510));}
int main(void){
 init();observe(10,1);CHECK(recorder.report.queued==0);CHECK(!CvSubmittedRecordArm(&recorder,0,1,10,100));CHECK(!CvSubmittedRecordArm(&recorder,9,0,10,100));CHECK(!CvSubmittedRecordArm(&recorder,9,1,10,12511));CHECK(!CvSubmittedRecordArm(&recorder,9,1,10,10));
 begin();CHECK(!CvSubmittedRecordArm(&recorder,9,2,10,100));observe(11,1);CHECK(recorder.report.recorded==1&&recorder.report.queued==1);CHECK(!CvSubmittedRecordDrain(&recorder,8,1,out,1));CHECK(!CvSubmittedRecordDrain(&recorder,9,2,out,1));CHECK(!CvSubmittedRecordDrain(&recorder,9,1,out,65));CHECK(recorder.report.queued==1);
 CHECK(CvSubmittedRecordDrain(&recorder,9,1,out,1)==1);CHECK(out[0].request==1&&out[0].ordinal==1&&out[0].draw==1&&out[0].tick==11&&out[0].thread==22&&out[0].role==1&&out[0].mode==4&&out[0].count==3&&out[0].indexed==0&&out[0].reserved==0);CHECK(!memcmp(out[0].vertex,vertex,32)&&!memcmp(out[0].fragment,fragment,32));CHECK(!memcmp(out[0].snapshot.matrix,snapshot.matrix,64));CHECK(recorder.report.drained==1&&recorder.report.queued==0);CvSubmittedRecord zero={0};CHECK(!memcmp(&recorder.records[0],&zero,sizeof(zero)));
 observe(12,2);CvSubmittedRecordPoll(&recorder,12510,1);CHECK(recorder.report.status==CV_SUBMITTED_EXPIRED&&recorder.report.queued==1);observe(12511,3);CHECK(recorder.report.recorded==2);CHECK(CvSubmittedRecordDrain(&recorder,9,1,out,1)==1);CHECK(out[0].ordinal==2);CHECK(!CvSubmittedRecordArm(&recorder,9,1,12512,12612));CHECK(CvSubmittedRecordArm(&recorder,9,2,12512,12612));CHECK(recorder.report.queued==0&&recorder.report.recorded==0);
 init();begin();for(uint64_t i=1;i<=CV_SUBMITTED_QUEUE;i++)observe(10+i,i);CHECK(recorder.report.queued==CV_SUBMITTED_QUEUE&&recorder.report.status==CV_SUBMITTED_ACTIVE);observe(11+CV_SUBMITTED_QUEUE,CV_SUBMITTED_QUEUE+1);CHECK(recorder.report.status==CV_SUBMITTED_CAPACITY&&recorder.report.dropped==1&&recorder.report.recorded==CV_SUBMITTED_QUEUE);
 uint64_t ordinal=1;while(recorder.report.queued){unsigned n=CvSubmittedRecordDrain(&recorder,9,1,out,64);CHECK(n>0);for(unsigned i=0;i<n;i++)CHECK(out[i].ordinal==ordinal++);}CHECK(ordinal==CV_SUBMITTED_QUEUE+1);CHECK(recorder.report.drained==CV_SUBMITTED_QUEUE);
 init();begin();for(uint64_t i=1;i<=2000;i++){observe(10,i);if(i%37==0){unsigned n=CvSubmittedRecordDrain(&recorder,9,1,out,64);CHECK(n==37);for(unsigned j=0;j<n;j++)CHECK(out[j].ordinal==i-36+j);}}CHECK(recorder.report.status==CV_SUBMITTED_ACTIVE&&recorder.report.queued==2000%37);
 init();begin();for(uint64_t i=1;i<=CV_SUBMITTED_TOTAL;i++){observe(10,i);if(i%64==0)CHECK(CvSubmittedRecordDrain(&recorder,9,1,out,64)==64);}observe(10,CV_SUBMITTED_TOTAL+1);CHECK(recorder.report.status==CV_SUBMITTED_CAPACITY&&recorder.report.dropped==1&&recorder.report.recorded==CV_SUBMITTED_TOTAL);
 init();begin();observe(10,1);CvSubmittedRecordPoll(&recorder,11,0);CHECK(recorder.report.status==CV_SUBMITTED_LOST&&!recorder.report.queued);CHECK(!CvSubmittedRecordDrain(&recorder,9,1,out,1));CHECK(!memcmp(&recorder.records[0],&zero,sizeof(zero)));
 init();begin();observe(11,1);CvSubmittedRecordPoll(&recorder,10,1);CHECK(recorder.report.status==CV_SUBMITTED_LOST);CHECK(!recorder.report.queued);
 init();begin();observe(10,2);observe(10,2);CHECK(recorder.report.status==CV_SUBMITTED_LOST&&!recorder.report.queued);
 init();begin();observe(10,1);CvSubmittedRecordCancel(&recorder);CHECK(recorder.report.status==CV_SUBMITTED_CANCELLED&&!recorder.report.queued);CHECK(!CvSubmittedRecordDrain(&recorder,9,1,out,1));CHECK(!CvSubmittedRecordArm(&recorder,9,1,11,100));
 init();begin();observe(10,1);CvSubmittedRecordStop(&recorder);CHECK(recorder.report.status==CV_SUBMITTED_STOPPED&&recorder.report.queued==1);CHECK(CvSubmittedRecordDrain(&recorder,9,1,out,1)==1);
 for(unsigned variant=0;variant<8;variant++){init();begin();CvSubmittedRecordObserve(&recorder,10,1,variant==0?0:22,variant==1?3:1,variant==2?1:4,variant==3?0:variant==4?4:variant==5?1000002:3,variant==6?2:0,vertex,fragment,variant==7?NULL:&snapshot);CHECK(recorder.report.recorded==0);CHECK(variant==7?recorder.report.missing==1:recorder.report.ignored==1);}
 for(unsigned variant=0;variant<8;variant++){init();begin();if(variant==0)snapshot.key.program=0;if(variant==1)snapshot.sequence=0;if(variant==2)snapshot.last_submit=9;if(variant==3)snapshot.last_submit=11;if(variant==4)snapshot.matrix[0]=NAN;if(variant==5)snapshot.matrix[0]=INFINITY;if(variant==6)snapshot.matrix[0]=1000001;if(variant==7)snapshot.matrix[15]=0;observe(10,1);CHECK(recorder.report.missing==1&&!recorder.report.recorded);}
 init();begin();CvSubmittedRecordObserve(&recorder,10,1,22,1,4,3,0,NULL,NULL,&snapshot);CHECK(recorder.report.missing==1&&!recorder.report.queued);
 printf("{\"submittedRecorderChecks\":%u,\"queueCapacity\":%u,\"maxRecords\":%u,\"osOrGlCalls\":0,\"runtimeInstalled\":false}\n",checks,CV_SUBMITTED_QUEUE,CV_SUBMITTED_TOTAL);return 0;
}
