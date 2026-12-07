#include "submitted_record.h"
#include <math.h>
#include <string.h>
static void clear_queue(CvSubmittedRecorder *r){memset(r->records,0,sizeof(r->records));r->head=0;r->report.queued=0;}
static void lost(CvSubmittedRecorder *r){clear_queue(r);r->report.status=CV_SUBMITTED_LOST;}
int CvSubmittedRecordArm(CvSubmittedRecorder *r,uint32_t owner,uint64_t request,uint64_t now,uint64_t deadline){
 if(!r||!owner||!request||request<=r->last_request||r->report.status==CV_SUBMITTED_ACTIVE||deadline<=now||deadline-now>12500)return 0;
 clear_queue(r);memset(&r->report,0,sizeof(r->report));r->report.abi=1;r->report.status=CV_SUBMITTED_ACTIVE;
 r->report.owner=owner;r->report.request=request;r->report.started=now;r->report.last_tick=now;r->report.deadline=deadline;
 r->last_request=request;r->last_draw=0;return 1;
}
void CvSubmittedRecordPoll(CvSubmittedRecorder *r,uint64_t now,int coverage_ok){
 if(!r||r->report.status==CV_SUBMITTED_OFF)return;
 if(!coverage_ok||now<r->report.last_tick){lost(r);return;}
 r->report.last_tick=now;
 if(r->report.status==CV_SUBMITTED_ACTIVE&&now>=r->report.deadline)r->report.status=CV_SUBMITTED_EXPIRED;
}
static int valid(const CvSubmittedSnapshot *s,uint64_t now,uint64_t started){
 if(!s||!s->key.context_generation||!s->key.share_group||!s->key.program_generation||!s->key.link_generation||!s->key.program||!s->sequence||s->last_submit<started||s->last_submit>now)return 0;
 for(unsigned i=0;i<16;i++)if(!isfinite(s->matrix[i])||fabsf(s->matrix[i])>1000000)return 0;
 return fabsf(s->matrix[3])<=1e-5f&&fabsf(s->matrix[7])<=1e-5f&&fabsf(s->matrix[11])<=1e-5f&&fabsf(s->matrix[15]-1)<=1e-5f;
}
void CvSubmittedRecordObserve(CvSubmittedRecorder *r,uint64_t now,uint64_t draw,uint32_t thread,uint32_t role,uint32_t mode,int count,int indexed,const unsigned char vertex[32],const unsigned char fragment[32],const CvSubmittedSnapshot *s){
 if(!r)return;CvSubmittedRecordPoll(r,now,1);if(r->report.status!=CV_SUBMITTED_ACTIVE)return;
 if(!draw||draw<=r->last_draw){lost(r);return;}r->last_draw=draw;r->report.observed++;
 if(!thread||(role!=1&&role!=2)||mode!=4||count<3||count>1000000||count%3||(indexed!=0&&indexed!=1)){r->report.ignored++;return;}
 if(!vertex||!fragment||!valid(s,now,r->report.started)){r->report.missing++;return;}
 if(r->report.queued==CV_SUBMITTED_QUEUE||r->report.recorded>=CV_SUBMITTED_TOTAL){r->report.dropped++;r->report.status=CV_SUBMITTED_CAPACITY;return;}
 unsigned at=(r->head+r->report.queued)%CV_SUBMITTED_QUEUE;CvSubmittedRecord *out=&r->records[at];memset(out,0,sizeof(*out));
 out->request=r->report.request;out->ordinal=++r->report.recorded;out->draw=draw;out->tick=now;
 out->thread=thread;out->role=role;out->mode=mode;out->count=(uint32_t)count;out->indexed=(uint32_t)indexed;
 memcpy(out->vertex,vertex,32);memcpy(out->fragment,fragment,32);
 /* No padding from a caller-owned struct crosses the eventual wire boundary. */
 out->snapshot.key.context_generation=s->key.context_generation;out->snapshot.key.share_group=s->key.share_group;
 out->snapshot.key.program_generation=s->key.program_generation;out->snapshot.key.link_generation=s->key.link_generation;
 out->snapshot.key.program=s->key.program;out->snapshot.sequence=s->sequence;out->snapshot.last_submit=s->last_submit;
 memcpy(out->snapshot.matrix,s->matrix,64);r->report.queued++;
}
void CvSubmittedRecordCancel(CvSubmittedRecorder *r){if(r){clear_queue(r);r->report.status=CV_SUBMITTED_CANCELLED;}}
void CvSubmittedRecordStop(CvSubmittedRecorder *r){if(r&&r->report.status==CV_SUBMITTED_ACTIVE)r->report.status=CV_SUBMITTED_STOPPED;}
unsigned CvSubmittedRecordDrain(CvSubmittedRecorder *r,uint32_t owner,uint64_t request,CvSubmittedRecord *out,unsigned capacity){
 if(!r||!out||!owner||owner!=r->report.owner||!request||request!=r->report.request||!capacity||capacity>CV_SUBMITTED_DRAIN||r->report.status==CV_SUBMITTED_LOST||r->report.status==CV_SUBMITTED_CANCELLED)return 0;
 unsigned n=r->report.queued<capacity?r->report.queued:capacity;
 for(unsigned i=0;i<n;i++){out[i]=r->records[r->head];memset(&r->records[r->head],0,sizeof(r->records[r->head]));r->head=(r->head+1)%CV_SUBMITTED_QUEUE;}
 r->report.queued-=n;r->report.drained+=n;return n;
}
