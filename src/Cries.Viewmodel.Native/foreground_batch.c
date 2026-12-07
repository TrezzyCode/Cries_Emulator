#include "foreground_batch.h"
#include <math.h>
#include <string.h>
_Static_assert(sizeof(CvForegroundDraw)==CV_FOREGROUND_RECORD_BYTES,"foreground record ABI");
static int same(const CvForegroundKey *a,const CvForegroundKey *b){return !memcmp(a,b,sizeof(*a));}
void CvForegroundCancel(CvForegroundCollector *s){if(s)memset(s,0,sizeof(*s));}
int CvForegroundArm(CvForegroundCollector *s,uint64_t request,uint64_t now,uint64_t deadline){
 if(!s)return 0;CvForegroundCancel(s);if(!request||deadline<=now||deadline-now>12500)return 0;
 s->request=request;s->deadline=deadline;s->last=now;s->armed=1;return 1;
}
static void close_batch(CvForegroundCollector *s,uint64_t now,unsigned reason,CvForegroundEmit emit,void *owner){
 if(!s->batch.count)return;s->batch.ended=now;s->batch.reason=reason;
 if(s->emitted<CV_FOREGROUND_BATCHES){emit(owner,&s->batch);s->emitted++;}
 memset(&s->batch,0,sizeof(s->batch));if(s->emitted>=CV_FOREGROUND_BATCHES)s->armed=0;
}
void CvForegroundObserve(CvForegroundCollector *s,uint64_t now,const CvExecutableIdentity *e,const CvFacts *f,
                        unsigned mode,int count,int indexed,int qualified,CvForegroundEmit emit,void *owner){
 if(!s||!s->armed||!emit)return;
 if(now<s->last||now>=s->deadline){CvForegroundCancel(s);return;}s->last=now;
 CvForegroundKey key={0};int valid=e&&f&&qualified==1&&mode==4&&count>=3&&count<=1000000&&count%3==0&&(indexed==0||indexed==1)&&
  !e->identity.pending_delete&&e->identity.share_group&&e->identity.context_generation&&e->identity.program_generation&&
  e->identity.link_generation&&e->identity.program&&f->scene_sequence&&f->reset_sequence&&f->draw_sequence&&
  f->scene_sequence<f->reset_sequence&&f->reset_sequence<f->draw_sequence&&
  f->context_generation==e->identity.context_generation&&f->program_generation==e->identity.program_generation&&
  f->link_generation==e->identity.link_generation&&(f->role==CV_WEAPON||f->role==CV_ARMS)&&
  (f->verified_flags&CV_REQUIRED_FLAGS)==CV_REQUIRED_FLAGS&&f->scene_framebuffer==0&&f->current_framebuffer==0;
 if(valid){for(unsigned i=0;i<16;i++)if(!isfinite(f->candidate_vp[i])||fabsf(f->candidate_vp[i])>1000000.0f)valid=0;}
 if(!valid){
  if(s->batch.count){s->blocked=1;s->blocked_key=s->batch.key;close_batch(s,now,CV_FG_NONCANDIDATE,emit,owner);}return;
 }
 key=(CvForegroundKey){e->identity.context_generation,e->identity.share_group,f->scene_sequence,f->reset_sequence};
 /* A request can arrive in the middle of a cohort. Omit that first key. */
 if(!s->seeded){s->seed=key;s->seeded=1;return;}if(same(&s->seed,&key))return;
 if(s->blocked){if(same(&s->blocked_key,&key))return;s->blocked=0;}
 if(s->batch.count&&!same(&s->batch.key,&key))close_batch(s,now,CV_FG_KEY_CHANGE,emit,owner);
 if(!s->armed)return;
 if(s->batch.count&&f->draw_sequence<=s->batch.draws[s->batch.count-1].draw){
  s->blocked=1;s->blocked_key=key;close_batch(s,now,CV_FG_ORDER,emit,owner);return;
 }
 if(s->batch.count==CV_FOREGROUND_DRAWS){s->blocked=1;s->blocked_key=key;close_batch(s,now,CV_FG_CAPACITY,emit,owner);return;}
 if(!s->batch.count){
  if(now<s->next_start){s->blocked=1;s->blocked_key=key;return;}
  s->batch.key=key;s->batch.started=now;s->next_start=now>UINT64_MAX-50?UINT64_MAX:now+50;
 }
 CvForegroundDraw *d=&s->batch.draws[s->batch.count++];memset(d,0,sizeof(*d));
 d->draw=f->draw_sequence;d->program_generation=e->identity.program_generation;d->link_generation=e->identity.link_generation;
 d->program=e->identity.program;d->role=f->role;d->flags=f->verified_flags;d->mode=mode;d->count=(uint32_t)count;d->indexed=(uint32_t)indexed;d->qualified=1;d->tick=now;
 memcpy(d->vertex,e->vertex,32);memcpy(d->fragment,e->fragment,32);memcpy(d->candidate_vp,f->candidate_vp,64);
}
