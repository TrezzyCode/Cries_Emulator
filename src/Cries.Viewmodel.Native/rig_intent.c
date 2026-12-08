#include "rig_intent.h"
#include "rig_action_pack.h"
#include <string.h>
int CvRigIntentSample(CvRigIntent *s,uint64_t revision,uint64_t now,unsigned allowed,uint32_t buttons,const uint32_t durations[7],uint32_t *action,uint64_t *time){
 if(!s)return 0;
 if(!revision||!now||allowed!=1||buttons>7||!durations||!action||!time){memset(s,0,sizeof(*s));return 0;}
 for(unsigned i=1;i<=6;i++)if(!durations[i]||durations[i]>60000){memset(s,0,sizeof(*s));return 0;}
 if(!s->action||s->action>6||s->revision!=revision||now<s->last||now-s->last>250){
  memset(s,0,sizeof(*s));s->revision=revision;s->last=s->started=now;s->action=CV_RIG_DRAW;s->buttons=buttons;
 }
 uint32_t rising=buttons&~s->buttons;s->buttons=buttons;s->last=now;
 uint64_t elapsed=now-s->started;
 if(s->action!=CV_RIG_IDLE&&elapsed>=durations[s->action]){s->action=CV_RIG_IDLE;s->started=now;elapsed=0;}
 /* Never replay an input held before arming/focus. A confirmed new edge must
    engage the corresponding hold; gaps, focus and lease changes clear it. */
 s->engaged&=buttons;s->engaged|=rising&3;
 if(s->action==CV_RIG_IDLE||s->action==CV_RIG_INSPECT){
  uint32_t next=0;
  if(s->engaged&CV_RIG_INTENT_RIGHT)next=CV_RIG_HEAVY;
  else if(s->engaged&CV_RIG_INTENT_LEFT){next=s->alternate?CV_RIG_ATTACK2:CV_RIG_ATTACK;s->alternate^=1;}
  else if(s->action==CV_RIG_IDLE&&(rising&CV_RIG_INTENT_INSPECT))next=CV_RIG_INSPECT;
  if(next){s->action=next;s->started=now;elapsed=0;}
 }
 *action=s->action;*time=s->action==CV_RIG_IDLE?elapsed%durations[CV_RIG_IDLE]:elapsed;return 1;
}
