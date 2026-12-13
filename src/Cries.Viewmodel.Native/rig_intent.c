#include "rig_intent.h"
#include "rig_action_pack.h"
#include <string.h>
/* The game's own inspect gesture is the weapon-slot key pressed twice. This
   detector only reports the second press inside the window; it never holds
   state across a release and never fabricates an edge. */
int CvRigIntentDoubleTap(CvRigKeyTap *t,uint64_t now,int down,uint64_t window){
 if(!t||!window||!now)return 0;
 if(!down){t->down=0;return 0;}
 if(t->down)return 0;
 t->down=1;
 if(t->last&&now>=t->last&&now-t->last<=window){t->last=0;return 1;}
 t->last=now;return 0;
}
int CvRigIntentSwitched(uint64_t now,uint64_t last_knife,uint64_t last_other){
 return last_knife&&now>last_knife+100&&last_other>last_knife+30&&last_other<=now;
}
int CvRigIntentSample(CvRigIntent *s,uint64_t revision,uint64_t now,unsigned allowed,uint32_t buttons,const uint32_t durations[7],uint32_t *action,uint64_t *time){
 if(!s)return 0;
 if(!revision||!now||allowed!=1||buttons>7||!durations||!action||!time){memset(s,0,sizeof(*s));return 0;}
 for(unsigned i=1;i<=6;i++)if(!durations[i]||durations[i]>60000){memset(s,0,sizeof(*s));return 0;}
 /* Live real match: swinging made the knife draw drop out for ~0.5 s at a time, and a 250 ms limit restarted the draw clip over and over. A real weapon switch is detected separately (CvRigIntentSwitched), so only a long absence restarts here. */
 if(!s->action||s->action>6||s->revision!=revision||now<s->last||now-s->last>CV_RIG_INTENT_ABSENCE_MS){
  memset(s,0,sizeof(*s));s->revision=revision;s->last=s->started=now;s->action=CV_RIG_DRAW;s->buttons=buttons;
  s->rng=(uint32_t)(now^(now>>32)^revision^(revision>>32))^0x9e3779b9u;if(!s->rng)s->rng=0x6d2b79f5u;
 }
 uint32_t rising=buttons&~s->buttons;s->buttons=buttons;s->last=now;
 uint64_t elapsed=now-s->started;
 /* Never replay an input held before arming/focus. A confirmed new edge must
    engage the corresponding hold; gaps, focus and lease changes clear it. */
 int held_before=s->engaged;
 s->engaged&=buttons&CV_RIG_INTENT_LEFT;s->engaged|=rising&CV_RIG_INTENT_LEFT;
 if(s->action!=CV_RIG_IDLE&&elapsed>=durations[s->action]){
  /* Only a button already held when a light swing ends chains the heavy clip;
     a fresh press in that same frame starts a new light swing instead. */
  s->action=(s->action==CV_RIG_ATTACK||s->action==CV_RIG_ATTACK2)&&held_before?CV_RIG_HEAVY:CV_RIG_IDLE;
  s->started=now;elapsed=0;
 }
 if(s->action==CV_RIG_IDLE||s->action==CV_RIG_INSPECT||s->action==CV_RIG_DRAW){
  uint32_t next=0;
  if(s->engaged&CV_RIG_INTENT_LEFT){
   /* Strict alternation: a streak of identical swings reads as "only one
      animation", so consecutive light swings always differ. */
   next=s->last_attack==CV_RIG_ATTACK?CV_RIG_ATTACK2:CV_RIG_ATTACK;
   s->last_attack=next;
  }
  else if(s->action==CV_RIG_IDLE&&(rising&CV_RIG_INTENT_INSPECT))next=CV_RIG_INSPECT;
  if(next){s->action=next;s->started=now;elapsed=0;}
 }
 *action=s->action;*time=s->action==CV_RIG_IDLE?elapsed%durations[CV_RIG_IDLE]:elapsed;return 1;
}
