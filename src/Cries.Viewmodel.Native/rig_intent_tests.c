#include "rig_intent.h"
#include "rig_action_pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(v) do{checks++;if(!(v)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#v);exit(1);}}while(0)
static unsigned checks;static uint32_t durations[7]={0,2000,1000,1167,1167,1167,4867};
static void sample(CvRigIntent *s,uint64_t t,unsigned buttons,uint32_t expected){uint32_t a=0;uint64_t time=0;CHECK(CvRigIntentSample(s,1,t,1,buttons,durations,&a,&time));CHECK(a==expected);CHECK(time<durations[a]);}
static uint32_t attack(CvRigIntent *s,uint64_t now,unsigned buttons){uint32_t a=0;uint64_t time=0;CHECK(CvRigIntentSample(s,1,now,1,buttons,durations,&a,&time));CHECK(a==CV_RIG_ATTACK||a==CV_RIG_ATTACK2);CHECK(time<durations[a]);return a;}
static void advance(CvRigIntent *s,uint64_t from,uint64_t end,unsigned buttons){for(uint64_t t=from;t<end;t+=100){uint32_t a;uint64_t time;CHECK(CvRigIntentSample(s,1,t,1,buttons,durations,&a,&time));CHECK(a>=1&&a<=6&&time<durations[a]);}}
int main(void){CvRigIntent s={0};uint32_t a=77;uint64_t t=88;
 CHECK(!CvRigIntentSample(NULL,1,1,1,0,durations,&a,&t));
 sample(&s,1000,1,CV_RIG_DRAW);advance(&s,1100,2000,1);sample(&s,2000,1,CV_RIG_IDLE);CHECK(!s.engaged); /* held before arm */
 sample(&s,2001,0,CV_RIG_IDLE);uint32_t first=attack(&s,2002,1);sample(&s,2003,1,first);advance(&s,2100,3100,1);uint32_t second=attack(&s,3169,1);CHECK(s.started==3169);sample(&s,3170,0,second);advance(&s,3200,4300,0);sample(&s,4336,0,CV_RIG_IDLE);
 sample(&s,4337,2,CV_RIG_IDLE);CHECK(!s.engaged);sample(&s,4338,0,CV_RIG_IDLE);advance(&s,4400,5500,0);sample(&s,5504,0,CV_RIG_IDLE);
 sample(&s,5505,4,CV_RIG_INSPECT);sample(&s,5506,0,CV_RIG_INSPECT);attack(&s,5507,1); /* cosmetic interrupt */
 CHECK(!CvRigIntentSample(&s,1,5600,0,1,durations,&a,&t)&&!s.action);sample(&s,5601,1,CV_RIG_DRAW);CHECK(!s.engaged); /* focus release */
 sample(&s,6000,0,CV_RIG_DRAW);CHECK(s.started==6000); /* source gap */
 sample(&s,5900,0,CV_RIG_DRAW);CHECK(s.started==5900); /* clock reversal */
 CHECK(CvRigIntentSample(&s,2,5901,1,0,durations,&a,&t)&&a==CV_RIG_DRAW&&s.revision==2);
 for(unsigned k=1;k<=6;k++){uint32_t copy[7];memcpy(copy,durations,sizeof(copy));copy[k]=0;CHECK(!CvRigIntentSample(&s,2,6000,1,0,copy,&a,&t)&&!s.action);copy[k]=60001;CHECK(!CvRigIntentSample(&s,2,6000,1,0,copy,&a,&t));}
 CHECK(!CvRigIntentSample(&s,0,6000,1,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,0,1,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,2,0,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,8,durations,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,NULL,&a,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,durations,NULL,&t));CHECK(!CvRigIntentSample(&s,1,1,1,0,durations,&a,NULL));
 /* Both clips must be reachable, without forced alternation or retiming
    an already-playing action. Fixed local clock makes QA reproducible. */
 memset(&s,0,sizeof(s));sample(&s,10000,0,CV_RIG_DRAW);unsigned seen=0,repeats=0;uint32_t previous=0;
 for(unsigned i=0;i<128;i++){
  uint64_t now=10001+(uint64_t)i*3;s.action=CV_RIG_IDLE;s.started=now;sample(&s,now,0,CV_RIG_IDLE);uint32_t picked=attack(&s,now+1,1);seen|=1u<<picked;if(previous==picked)repeats++;previous=picked;
  sample(&s,now+2,3,picked); /* ignored right-button bit cannot change clip */
 }
 CHECK(seen==((1u<<CV_RIG_ATTACK)|(1u<<CV_RIG_ATTACK2))&&repeats>0);
 printf("{\"rigCosmeticIntentChecks\":%u,\"gameActionRecognition\":false,\"inputMutation\":false}\n",checks);return 0;}
