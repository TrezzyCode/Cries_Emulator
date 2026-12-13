#include "rig_intent.h"
#include "rig_action_pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(v) do{checks++;if(!(v)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#v);exit(1);}}while(0)
static unsigned checks;static uint32_t durations[7]={0,2000,1000,1167,1167,1167,4867};
static void sample(CvRigIntent *s,uint64_t t,unsigned buttons,uint32_t expected){uint32_t a=0;uint64_t time=0;CHECK(CvRigIntentSample(s,1,t,1,buttons,durations,&a,&time));CHECK(a==expected);CHECK(time<durations[a]);}
static uint32_t attack(CvRigIntent *s,uint64_t now,unsigned buttons){uint32_t a=0;uint64_t time=0;if(!CvRigIntentSample(s,1,now,1,buttons,durations,&a,&time)||!(a==CV_RIG_ATTACK||a==CV_RIG_ATTACK2)){fprintf(stderr,"attack() got action=%u at now=%llu\n",a,(unsigned long long)now);exit(2);}CHECK(time<durations[a]);return a;}
static void advance(CvRigIntent *s,uint64_t from,uint64_t end,unsigned buttons){for(uint64_t t=from;t<end;t+=100){uint32_t a;uint64_t time;CHECK(CvRigIntentSample(s,1,t,1,buttons,durations,&a,&time));CHECK(a>=1&&a<=6&&time<durations[a]);}}
int main(void){CvRigIntent s={0};uint32_t a=77;uint64_t t=88;
 CHECK(!CvRigIntentSample(NULL,1,1,1,0,durations,&a,&t));
 sample(&s,1000,1,CV_RIG_DRAW);advance(&s,1100,2000,1);sample(&s,2000,1,CV_RIG_IDLE);CHECK(!s.engaged); /* held before arm */
 sample(&s,2001,0,CV_RIG_IDLE);uint32_t first=attack(&s,2002,1);sample(&s,2003,1,first);advance(&s,2100,3160,0);uint32_t second=attack(&s,3169,1);CHECK(s.started==3169&&second!=first);sample(&s,3170,0,second);advance(&s,3200,4335,0);sample(&s,4336,0,CV_RIG_IDLE);
 sample(&s,4337,2,CV_RIG_IDLE);CHECK(!s.engaged);sample(&s,4338,0,CV_RIG_IDLE);advance(&s,4400,5500,0);sample(&s,5504,0,CV_RIG_IDLE);
 sample(&s,5505,4,CV_RIG_INSPECT);sample(&s,5506,0,CV_RIG_INSPECT);attack(&s,5507,1); /* cosmetic interrupt */
 CHECK(!CvRigIntentSample(&s,1,5600,0,1,durations,&a,&t)&&!s.action);sample(&s,5601,1,CV_RIG_DRAW);CHECK(!s.engaged); /* focus release */
 sample(&s,7300,0,CV_RIG_DRAW);CHECK(s.started==7300); /* source gap */
 /* A short drop-out of the knife draw keeps the action; only a long absence replays the draw. */
 {CvRigIntent g={0};sample(&g,7000,0,CV_RIG_DRAW);attack(&g,7001,1);uint64_t began=g.started;uint32_t a=0;uint64_t t=0;CHECK(CvRigIntentSample(&g,1,7601,1,0,durations,&a,&t)&&g.started==began);CHECK(CvRigIntentSample(&g,1,7601+CV_RIG_INTENT_ABSENCE_MS+1,1,0,durations,&a,&t)&&a==CV_RIG_DRAW);}
 sample(&s,7200,0,CV_RIG_DRAW);CHECK(s.started==7200); /* clock reversal */
 CHECK(CvRigIntentSample(&s,2,7201,1,0,durations,&a,&t)&&a==CV_RIG_DRAW&&s.revision==2);
 for(unsigned k=1;k<=6;k++){uint32_t copy[7];memcpy(copy,durations,sizeof(copy));copy[k]=0;CHECK(!CvRigIntentSample(&s,2,6000,1,0,copy,&a,&t)&&!s.action);copy[k]=60001;CHECK(!CvRigIntentSample(&s,2,6000,1,0,copy,&a,&t));}
 CHECK(!CvRigIntentSample(&s,0,6000,1,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,0,1,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,2,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,8,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,NULL,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,durations,NULL,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,durations,&a,NULL));
 /* Both clips must be reachable, without forced alternation or retiming
    an already-playing action. Fixed local clock makes QA reproducible. */
 memset(&s,0,sizeof(s));sample(&s,10000,0,CV_RIG_DRAW);unsigned seen=0,repeats=0;uint32_t previous=0;
 for(unsigned i=0;i<128;i++){
  uint64_t now=10001+(uint64_t)i*3;s.action=CV_RIG_IDLE;s.started=now;sample(&s,now,0,CV_RIG_IDLE);uint32_t picked=attack(&s,now+1,1);seen|=1u<<picked;if(previous==picked)repeats++;previous=picked;
  sample(&s,now+2,3,picked); /* ignored right-button bit cannot change clip */
 }
 /* Consecutive light swings must alternate, so a streak of one clip can never
    read as "only one animation". */
 CHECK(seen==((1u<<CV_RIG_ATTACK)|(1u<<CV_RIG_ATTACK2))&&repeats==0);
 memset(&s,0,sizeof(s));sample(&s,30000,0,CV_RIG_DRAW);CHECK(attack(&s,30001,1)==CV_RIG_ATTACK);advance(&s,30010,31300,0);CHECK(attack(&s,31301,1)==CV_RIG_ATTACK2);advance(&s,31310,32600,0);CHECK(attack(&s,32601,1)==CV_RIG_ATTACK);
 /* Holding through the end of a light swing chains the heavy clip, and the
    release afterwards returns to idle. */
 memset(&s,0,sizeof(s));sample(&s,40000,0,CV_RIG_DRAW);uint32_t held=attack(&s,40001,1);
 {uint32_t a=0;uint64_t t=0;uint64_t now=40002;while(now<40001+durations[held]){CHECK(CvRigIntentSample(&s,1,now,1,1,durations,&a,&t)&&a==held);now+=16;}
  CHECK(CvRigIntentSample(&s,1,now,1,1,durations,&a,&t)&&a==CV_RIG_HEAVY);
  uint64_t start=now;
  /* Releasing part-way through the heavy clip must fall back to the looping
     idle, not snap to the original skin and not restart a light swing. */
  while(now<start+durations[CV_RIG_HEAVY]-120){now+=16;CHECK(CvRigIntentSample(&s,1,now,1,1,durations,&a,&t)&&a==CV_RIG_HEAVY);}
  while(now<start+durations[CV_RIG_HEAVY]+64){now+=16;CHECK(CvRigIntentSample(&s,1,now,1,0,durations,&a,&t));}
  CHECK(a==CV_RIG_IDLE);}
 memset(&s,0,sizeof(s));sample(&s,20000,0,CV_RIG_DRAW);attack(&s,20001,1); /* fresh attack interrupts only local draw */
 /* Slot-key double tap: the second press inside the window is the only thing
    that reports an inspect edge. Holds, releases, clock reversal and a third
    press must not fabricate one. */
 {CvRigKeyTap tap={0};
  CHECK(!CvRigIntentDoubleTap(NULL,100,1,350));CHECK(!CvRigIntentDoubleTap(&tap,100,1,0));CHECK(!CvRigIntentDoubleTap(&tap,100,0,350));
  CHECK(!CvRigIntentDoubleTap(&tap,1000,1,350));   /* first press starts the pair */
  CHECK(!CvRigIntentDoubleTap(&tap,1050,1,350));   /* still held: no edge */
  CHECK(!CvRigIntentDoubleTap(&tap,1060,0,350));   /* release */
  CHECK(CvRigIntentDoubleTap(&tap,1200,1,350));    /* second press inside the window */
  CHECK(!CvRigIntentDoubleTap(&tap,1201,1,350));   /* held again */
  CHECK(!CvRigIntentDoubleTap(&tap,1210,0,350));
  CHECK(!CvRigIntentDoubleTap(&tap,1300,1,350));   /* pair consumed: new first press */
  CHECK(!CvRigIntentDoubleTap(&tap,1310,0,350));
  CHECK(CvRigIntentDoubleTap(&tap,1350,1,350));    /* 50ms later still a pair */
  CHECK(!CvRigIntentDoubleTap(&tap,1360,0,350));
  CHECK(!CvRigIntentDoubleTap(&tap,2000,1,350));
  CHECK(!CvRigIntentDoubleTap(&tap,2010,0,350));
  CHECK(CvRigIntentDoubleTap(&tap,2350,1,350));    /* exactly 350ms: accepted */
  CHECK(!CvRigIntentDoubleTap(&tap,2360,0,350));
  CHECK(!CvRigIntentDoubleTap(&tap,3000,1,350));
  CHECK(!CvRigIntentDoubleTap(&tap,3010,0,350));
  CHECK(!CvRigIntentDoubleTap(&tap,3351,1,350));   /* 351ms: too slow */
  CHECK(!CvRigIntentDoubleTap(&tap,3360,0,350));
  {CvRigKeyTap rev={0};CHECK(!CvRigIntentDoubleTap(&rev,5000,1,350));CHECK(!CvRigIntentDoubleTap(&rev,5010,0,350));CHECK(!CvRigIntentDoubleTap(&rev,4000,1,350));CHECK(!CvRigIntentDoubleTap(&rev,4010,0,350));CHECK(CvRigIntentDoubleTap(&rev,4100,1,350));}
 /* Weapon switch: only a gun drawn after the knife left the screen counts. */
  CHECK(!CvRigIntentSwitched(5000,0,4000));CHECK(!CvRigIntentSwitched(5000,4990,4995));CHECK(!CvRigIntentSwitched(5000,4000,4000));CHECK(!CvRigIntentSwitched(5000,4000,4020));
  CHECK(CvRigIntentSwitched(5000,4000,4031));CHECK(CvRigIntentSwitched(4200,4000,4100));CHECK(!CvRigIntentSwitched(4100,4000,4050));CHECK(!CvRigIntentSwitched(5000,4000,5001));
 } printf("{\"rigCosmeticIntentChecks\":%u,\"gameActionRecognition\":false,\"inputMutation\":false}\n",checks);return 0;}
