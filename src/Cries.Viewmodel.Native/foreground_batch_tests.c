#include "foreground_batch.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
static unsigned checks,emitted;static CvForegroundBatch last;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"foreground check %u line %d: %s\n",checks,__LINE__,#x);return 1;}}while(0)
static void sink(void *p,const CvForegroundBatch *b){(void)p;last=*b;emitted++;}
static CvExecutableIdentity executable(void){CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,5,0};memset(e.vertex,1,32);memset(e.fragment,2,32);return e;}
static CvFacts facts(uint64_t scene,uint64_t reset,uint64_t draw){CvFacts f={0};f.context_generation=2;f.program_generation=3;f.link_generation=4;f.scene_sequence=scene;f.reset_sequence=reset;f.draw_sequence=draw;f.role=CV_WEAPON;f.verified_flags=CV_REQUIRED_FLAGS;for(unsigned i=0;i<16;i++)f.candidate_vp[i]=(i%5)==0;return f;}
static void observe(CvForegroundCollector *s,unsigned tick,CvExecutableIdentity *e,CvFacts *f){CvForegroundObserve(s,tick,e,f,4,3,1,1,sink,NULL);}
static void start(CvForegroundCollector *s,CvExecutableIdentity *e){CvForegroundArm(s,1,100,12600);CvFacts f=facts(1,2,3);observe(s,101,e,&f);}
int main(void){
 CvForegroundCollector s={0};CvExecutableIdentity e=executable(),copy=e;CvFacts a=facts(10,20,21),b=facts(10,20,22),c=facts(30,40,41);
 CHECK(!CvForegroundArm(NULL,1,100,200));CHECK(!CvForegroundArm(&s,0,100,200));CHECK(!CvForegroundArm(&s,1,100,100));CHECK(!CvForegroundArm(&s,1,100,12601));
 start(&s,&e);CHECK(!s.batch.count);CvFacts seed=facts(1,2,4);observe(&s,102,&e,&seed);CHECK(!s.batch.count);
 observe(&s,103,&e,&a);b.role=CV_ARMS;observe(&s,104,&e,&b);CHECK(s.batch.count==2&&!emitted);
 observe(&s,160,&e,&c);CHECK(emitted==1&&last.reason==CV_FG_KEY_CHANGE&&last.count==2);CHECK(last.key.scene==10&&last.key.reset==20&&last.draws[0].draw==21&&last.draws[1].draw==22);CHECK(last.draws[1].role==CV_ARMS&&last.draws[0].tick==103);CHECK(s.batch.count==1&&s.batch.draws[0].draw==41);CHECK(!memcmp(&copy,&e,sizeof(e)));
 CvForegroundObserve(&s,161,NULL,NULL,4,3,1,0,sink,NULL);CHECK(emitted==2&&last.reason==CV_FG_NONCANDIDATE);c.draw_sequence++;observe(&s,162,&e,&c);CHECK(!s.batch.count);
 a=facts(50,60,61);observe(&s,220,&e,&a);observe(&s,221,&e,&a);CHECK(last.reason==CV_FG_ORDER&&!s.batch.count);
 start(&s,&e);a=facts(10,20,21);for(unsigned i=0;i<65;i++){a.draw_sequence=21+i;observe(&s,102+i,&e,&a);}CHECK(last.reason==CV_FG_CAPACITY&&last.count==64&&!s.batch.count);
 for(unsigned test=0;test<13;test++){
  start(&s,&e);a=facts(10,20,21);CvExecutableIdentity bad=e;
  switch(test){case 0:a.context_generation++;break;case 1:a.program_generation++;break;case 2:a.link_generation++;break;case 3:a.role=CV_WORLD;break;case 4:a.verified_flags=0;break;case 5:a.current_framebuffer=1;break;case 6:a.reset_sequence=0;break;case 7:a.draw_sequence=19;break;case 8:a.candidate_vp[0]=NAN;break;case 9:bad.identity.pending_delete=1;break;case 10:bad.identity.share_group=0;break;case 11:bad.identity.program=0;break;case 12:a.scene_sequence=21;break;}
  observe(&s,102,&bad,&a);CHECK(!s.batch.count);
 }
 start(&s,&e);a=facts(10,20,21);observe(&s,102,&e,&a);observe(&s,101,&e,&a);CHECK(!s.armed&&!s.batch.count);
 start(&s,&e);observe(&s,12600,&e,&a);CHECK(!s.armed);
 unsigned before=emitted;start(&s,&e);for(unsigned i=0;i<12000;i++){a=facts(10+i*3,11+i*3,12+i*3);observe(&s,102+i,&e,&a);}CHECK(s.armed&&emitted-before<=250&&emitted-before>200);observe(&s,12600,&e,&a);CHECK(!s.armed);
 start(&s,&e);a=facts(10,20,21);observe(&s,102,&e,&a);CvExecutableIdentity other=e;other.identity.context_generation=9;CvFacts foreign=facts(30,40,41);foreign.context_generation=9;observe(&s,160,&other,&foreign);CHECK(last.key.context==2&&s.batch.key.context==9&&s.batch.count==1);
 CHECK(CvForegroundArm(&s,2,200,1000)&&!s.batch.count&&s.request==2);observe(&s,201,&e,&a);CHECK(!s.batch.count);
 start(&s,&e);a=facts(10,20,21);CvForegroundObserve(&s,102,&e,&a,4,0,1,1,sink,NULL);CHECK(!s.batch.count);CvForegroundObserve(&s,103,&e,&a,4,3,2,1,sink,NULL);CHECK(!s.batch.count);
 CvForegroundCancel(&s);CHECK(!s.armed&&!s.request);printf("{\"passed\":%u,\"scope\":\"Owned bounded same-key qualified draw cohorts, no GL or action evidence\"}\n",checks);return 0;
}
