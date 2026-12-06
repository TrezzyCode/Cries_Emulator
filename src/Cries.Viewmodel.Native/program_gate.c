#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "draw_apply.h"

#define GATE_THREADS 64
typedef struct {DWORD thread;uint64_t serial;unsigned mode,active;} Holder;
struct CvProgramGate {
 SRWLOCK metadata,resource;
 uint64_t group,program,link,serial;
 unsigned references,poisoned;
 Holder holders[GATE_THREADS];
};
CvProgramGate *CvProgramGateCreate(uint64_t group,uint64_t program,uint64_t link){
 if(!group||!program||!link)return NULL;
 CvProgramGate *g=calloc(1,sizeof(*g));if(!g)return NULL;
 InitializeSRWLock(&g->metadata);InitializeSRWLock(&g->resource);
 g->group=group;g->program=program;g->link=link;return g;
}
static Holder *holder(CvProgramGate *g,CvProgramPermit *p){
 if(!p||p->gate!=g||p->thread!=GetCurrentThreadId()||!p->serial)return NULL;
 for(unsigned i=0;i<GATE_THREADS;i++){Holder *h=&g->holders[i];
  if(h->thread==p->thread&&h->serial==p->serial&&h->mode==p->mode&&h->active)return h;
 }return NULL;
}
int CvProgramGateEnter(CvProgramGate *g,unsigned mode,int try_only,CvProgramPermit *out){
 if(!g||!out||(mode!=CV_GATE_READ&&mode!=CV_GATE_WRITE&&mode!=CV_GATE_APPLY))return 0;
 DWORD thread=GetCurrentThreadId();AcquireSRWLockExclusive(&g->metadata);
 Holder *empty=NULL;
 for(unsigned i=0;i<GATE_THREADS;i++){
  if(g->holders[i].thread==thread){ReleaseSRWLockExclusive(&g->metadata);return 0;}
  if(!g->holders[i].thread&&!empty)empty=&g->holders[i];
 }
 if(!empty||(mode==CV_GATE_APPLY&&g->poisoned)||g->serial==UINT64_MAX){ReleaseSRWLockExclusive(&g->metadata);return 0;}
 *empty=(Holder){thread,++g->serial,mode,0};g->references++;
 CvProgramPermit permit={g,empty->serial,thread,mode};ReleaseSRWLockExclusive(&g->metadata);
 int acquired=1;
 if(mode==CV_GATE_READ){if(try_only)acquired=TryAcquireSRWLockShared(&g->resource)!=0;else AcquireSRWLockShared(&g->resource);}
 else{if(try_only)acquired=TryAcquireSRWLockExclusive(&g->resource)!=0;else AcquireSRWLockExclusive(&g->resource);}
 AcquireSRWLockExclusive(&g->metadata);
 /* A waiting apply request must recheck a poison raised by the prior owner. */
 if(acquired&&mode==CV_GATE_APPLY&&g->poisoned){ReleaseSRWLockExclusive(&g->resource);acquired=0;}
 if(acquired){empty->active=1;*out=permit;}
 else{memset(empty,0,sizeof(*empty));g->references--;}
 ReleaseSRWLockExclusive(&g->metadata);return acquired;
}
int CvProgramGateLeave(CvProgramPermit *p){
 if(!p||!p->gate)return 0;CvProgramGate *g=p->gate;
 AcquireSRWLockExclusive(&g->metadata);Holder *h=holder(g,p);
 if(!h){ReleaseSRWLockExclusive(&g->metadata);return 0;}
 if(h->mode==CV_GATE_READ)ReleaseSRWLockShared(&g->resource);else ReleaseSRWLockExclusive(&g->resource);
 memset(h,0,sizeof(*h));g->references--;memset(p,0,sizeof(*p));ReleaseSRWLockExclusive(&g->metadata);return 1;
}
int CvProgramGateSetLink(CvProgramPermit *p,uint64_t link){
 if(!p||!p->gate||!link)return 0;CvProgramGate *g=p->gate;
 AcquireSRWLockExclusive(&g->metadata);Holder *h=holder(g,p);
 int okay=h&&h->mode==CV_GATE_WRITE;if(okay)g->link=link;
 ReleaseSRWLockExclusive(&g->metadata);return okay;
}
int CvProgramGateMatches(CvProgramPermit *p,uint64_t group,uint64_t program,uint64_t link){
 if(!p||!p->gate)return 0;CvProgramGate *g=p->gate;AcquireSRWLockExclusive(&g->metadata);
 int okay=holder(g,p)&&g->group==group&&g->program==program&&g->link==link;
 ReleaseSRWLockExclusive(&g->metadata);return okay;
}
void CvProgramGatePoison(CvProgramGate *g){if(g){AcquireSRWLockExclusive(&g->metadata);g->poisoned=1;ReleaseSRWLockExclusive(&g->metadata);}}
int CvProgramGatePoisoned(CvProgramGate *g){if(!g)return 1;AcquireSRWLockShared(&g->metadata);int value=g->poisoned!=0;ReleaseSRWLockShared(&g->metadata);return value;}
int CvProgramGateDestroy(CvProgramGate *g){
 if(!g)return 0;AcquireSRWLockExclusive(&g->metadata);int busy=g->references!=0;
 ReleaseSRWLockExclusive(&g->metadata);if(busy)return 0;free(g);return 1;
}
