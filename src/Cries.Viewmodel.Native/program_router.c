#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "program_router.h"
#define ROUTE_PROGRAMS 64
#define ROUTE_REFERENCES 128
typedef struct {uint64_t group,generation,link;uint32_t program,references,retired;CvProgramGate *gate;} Entry;
typedef struct {uint64_t serial;uint32_t thread,entry;CvRouteReference *address;} Reference;
struct CvProgramRouter {SRWLOCK metadata;uint64_t serial;int closing;Entry entries[ROUTE_PROGRAMS];Reference references[ROUTE_REFERENCES];};
static int valid(const CvProgramIdentity *id){return id&&id->share_group&&id->program_generation&&id->link_generation&&id->program;}
static int same(const Entry *e,const CvProgramIdentity *id){return e->gate&&e->group==id->share_group&&e->generation==id->program_generation&&e->program==id->program;}
static Reference *reference(CvRouteReference *r){
 if(!r||!r->router||!r->serial||r->slot>=ROUTE_REFERENCES||r->thread!=GetCurrentThreadId())return NULL;
 Reference *ref=&r->router->references[r->slot];
 return ref->serial==r->serial&&ref->thread==r->thread&&ref->address==r&&r->router->entries[ref->entry].gate==r->gate?ref:NULL;
}
CvProgramRouter *CvProgramRouterCreate(void){CvProgramRouter *r=calloc(1,sizeof(*r));if(r)InitializeSRWLock(&r->metadata);return r;}
int CvProgramRouterRegister(CvProgramRouter *r,const CvProgramIdentity *id){
 if(!r||!valid(id))return 0;AcquireSRWLockExclusive(&r->metadata);
 Entry *empty=NULL;int okay=0;if(r->closing)goto done;
 for(unsigned i=0;i<ROUTE_PROGRAMS;i++){
  Entry *e=&r->entries[i];if(!e->gate){if(!empty)empty=e;continue;}
  if(same(e,id)){okay=!e->retired&&e->link==id->link_generation;goto done;}
  /* A duplicate generation or live numeric name cannot be guessed equivalent. */
  if(e->group==id->share_group&&(e->generation==id->program_generation||e->program==id->program))goto done;
 }
 if(!empty)goto done;
 CvProgramGate *gate=CvProgramGateCreate(id->share_group,id->program_generation,id->link_generation);if(!gate)goto done;
 *empty=(Entry){id->share_group,id->program_generation,id->link_generation,id->program,0,0,gate};okay=1;
done:ReleaseSRWLockExclusive(&r->metadata);return okay;
}
int CvProgramRouterReference(CvProgramRouter *r,const CvProgramIdentity *id,CvRouteReference *out){
 if(!r||!valid(id)||!out)return 0;AcquireSRWLockExclusive(&r->metadata);int okay=0;
 if(r->closing||r->serial==UINT64_MAX)goto done;
 unsigned vacant=ROUTE_REFERENCES,index=ROUTE_PROGRAMS;
 for(unsigned i=0;i<ROUTE_REFERENCES;i++){if(r->references[i].address==out)goto done;if(!r->references[i].serial&&vacant==ROUTE_REFERENCES)vacant=i;}
 for(unsigned i=0;i<ROUTE_PROGRAMS;i++)if(same(&r->entries[i],id)&&!r->entries[i].retired&&r->entries[i].link==id->link_generation){index=i;break;}
 if(vacant==ROUTE_REFERENCES||index==ROUTE_PROGRAMS)goto done;
 Entry *e=&r->entries[index];Reference *ref=&r->references[vacant];
 *ref=(Reference){++r->serial,GetCurrentThreadId(),index,out};e->references++;
 *out=(CvRouteReference){r,e->gate,ref->serial,vacant,ref->thread};okay=1;
done:ReleaseSRWLockExclusive(&r->metadata);return okay;
}
int CvProgramRouterRelease(CvRouteReference *out){
 if(!out||!out->router)return 0;CvProgramRouter *r=out->router;AcquireSRWLockExclusive(&r->metadata);
 Reference *ref=reference(out);if(!ref){ReleaseSRWLockExclusive(&r->metadata);return 0;}
 Entry *e=&r->entries[ref->entry];e->references--;memset(ref,0,sizeof(*ref));memset(out,0,sizeof(*out));
 if(e->retired&&!e->references&&CvProgramGateDestroy(e->gate))memset(e,0,sizeof(*e));
 ReleaseSRWLockExclusive(&r->metadata);return 1;
}
int CvProgramRouterRelink(CvRouteReference *out,CvProgramPermit *write,uint64_t link){
 if(!out||!out->router||!write||!link)return 0;CvProgramRouter *r=out->router;AcquireSRWLockExclusive(&r->metadata);
 Reference *ref=reference(out);int okay=0;
 if(ref){Entry *e=&r->entries[ref->entry];
  if(!e->retired&&link>e->link&&write->gate==e->gate&&write->mode==CV_GATE_WRITE&&CvProgramGateMatches(write,e->group,e->generation,e->link)&&CvProgramGateSetLink(write,link)){e->link=link;okay=1;}
 }
 ReleaseSRWLockExclusive(&r->metadata);return okay;
}
int CvProgramRouterRetire(CvRouteReference *out,CvProgramPermit *write){
 if(!out||!out->router||!write)return 0;CvProgramRouter *r=out->router;AcquireSRWLockExclusive(&r->metadata);
 Reference *ref=reference(out);int okay=0;
 if(ref){Entry *e=&r->entries[ref->entry];
  if(!e->retired&&e->references==1&&write->gate==e->gate&&write->mode==CV_GATE_WRITE&&CvProgramGateMatches(write,e->group,e->generation,e->link)){e->retired=1;CvProgramGatePoison(e->gate);okay=1;}
 }
 ReleaseSRWLockExclusive(&r->metadata);return okay;
}
int CvProgramRouterDestroy(CvProgramRouter *r){
 if(!r)return 0;AcquireSRWLockExclusive(&r->metadata);
 for(unsigned i=0;i<ROUTE_PROGRAMS;i++)if(r->entries[i].references){ReleaseSRWLockExclusive(&r->metadata);return 0;}
 r->closing=1;int okay=1;
 for(unsigned i=0;i<ROUTE_PROGRAMS;i++)if(r->entries[i].gate){if(CvProgramGateDestroy(r->entries[i].gate))memset(&r->entries[i],0,sizeof(Entry));else okay=0;}
 ReleaseSRWLockExclusive(&r->metadata);if(okay)free(r);return okay;
}
int CvApplyRoutedDraw(CvProgramRouter *router,const CvProgramIdentity *id,const CvDrawRequest *request,const CvDrawGl *gl,CvDrawDispatch draw,void *argument,CvApplyReport *out){
 DWORD before=GetLastError();CvApplyReport local={0};CvApplyReport *report=out?out:&local;memset(report,0,sizeof(*report));
 CvRouteReference ref={0};
 if(!valid(id)||!id->context_generation||!request||!request->context||!gl||!gl->current||!draw||request->gate||request->share_group!=id->share_group||request->program!=id->program||!CvProgramRouterReference(router,id,&ref)){
  report->reason=CV_APPLY_GATE;SetLastError(before);return 0;
 }
 CvDrawRequest actual=*request;actual.gate=ref.gate;
 int stale=(request->facts.context_generation&&request->facts.context_generation!=id->context_generation)||
  (request->facts.program_generation&&request->facts.program_generation!=id->program_generation)||
  (request->facts.link_generation&&request->facts.link_generation!=id->link_generation);
 if(stale)actual.settings.enabled=0;
 SetLastError(before);int okay=CvApplyDraw(&actual,gl,draw,argument,report);DWORD after=GetLastError();
 if(stale)report->reason|=CV_APPLY_STALE_TARGET;
 if(!CvProgramRouterRelease(&ref)){report->reason|=CV_APPLY_GATE;okay=0;}
 SetLastError(after);return okay;
}
