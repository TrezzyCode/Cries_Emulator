#include "draw_census.h"
#include <string.h>
_Static_assert(sizeof(CvCensusKey)==48,"Census key has no implicit padding");
_Static_assert(sizeof(CvCensusEntry)==144,"Census entry wire size");
static void increment(CvDrawCensus *s,uint64_t *value,uint64_t amount){if(UINT64_MAX-*value<amount){*value=UINT64_MAX;if(s->saturated!=UINT64_MAX)s->saturated++;}else *value+=amount;}
void CvCensusPoll(CvDrawCensus *s,uint64_t now){if(!s||s->status!=CV_CENSUS_ACTIVE)return;if(now<s->last){s->status=CV_CENSUS_CLOCK;s->ended=s->last;return;}s->last=now;if(now>=s->deadline){s->status=CV_CENSUS_EXPIRED;s->ended=s->deadline;}}
void CvCensusCancel(CvDrawCensus *s,uint64_t now){if(!s||s->status!=CV_CENSUS_ACTIVE)return;CvCensusPoll(s,now);if(s->status==CV_CENSUS_ACTIVE){s->status=CV_CENSUS_CANCELLED;s->ended=now;}}
int CvCensusArm(CvDrawCensus *s,uint64_t now,uint64_t deadline){
 if(!s||!now||!deadline||deadline<=now||deadline-now>15000)return 0;
 if(s->deadline==deadline){CvCensusPoll(s,now);return s->status==CV_CENSUS_ACTIVE;}
 if(s->status==CV_CENSUS_ACTIVE)return 0;
 memset(s,0,sizeof(*s));s->deadline=deadline;s->started=s->last=now;s->status=CV_CENSUS_ACTIVE;return 1;
}
static uint64_t hash_key(const CvCensusKey *k){uint64_t h=k->group^k->context_generation*UINT64_C(0x9e3779b97f4a7c15)^k->program_generation*UINT64_C(0xbf58476d1ce4e5b9)^k->link_generation*UINT64_C(0x94d049bb133111eb);h^=((uint64_t)k->program<<32)^k->mode^((uint64_t)k->indexed<<16)^k->role;h^=h>>30;h*=UINT64_C(0xbf58476d1ce4e5b9);h^=h>>27;return h;}
int CvCensusRecord(CvDrawCensus *s,uint64_t now,const CvCensusKey *k,const unsigned char vertex[32],const unsigned char fragment[32],int32_t count){
 if(!s||s->status!=CV_CENSUS_ACTIVE)return 0;CvCensusPoll(s,now);if(s->status!=CV_CENSUS_ACTIVE)return 0;
 increment(s,&s->total,1);
 if(!k||!vertex||!fragment||!k->group||!k->context_generation||!k->program_generation||!k->link_generation||!k->program||k->indexed>1){increment(s,&s->unattributed,1);return 0;}
 unsigned start=(unsigned)(hash_key(k)%CV_CENSUS_CAPACITY);
 for(unsigned i=0;i<CV_CENSUS_PROBES;i++){
  CvCensusEntry *e=&s->table[(start+i)%CV_CENSUS_CAPACITY];
  if(!e->used){e->key=*k;memcpy(e->vertex,vertex,32);memcpy(e->fragment,fragment,32);e->used=1;s->entries++;}
  else if(memcmp(&e->key,k,sizeof(*k)))continue;
  else if(memcmp(e->vertex,vertex,32)||memcmp(e->fragment,fragment,32)){
   /* An allegedly identical link with different sources is not attribution. */
   increment(s,&s->unattributed,1);return 0;
  }
  increment(s,&e->draws,1);if(count>0)increment(s,&e->submitted,(uint64_t)count);else increment(s,&e->nonpositive,1);return 1;
 }
 increment(s,&s->overflow,1);return 0;
}
