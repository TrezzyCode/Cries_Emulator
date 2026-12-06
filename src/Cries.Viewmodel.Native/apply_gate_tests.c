#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "draw_apply.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define PASS(x) do{passed++;printf("PASS %s\n",x);}while(0)
static unsigned passed;
typedef struct {CvProgramGate *gate;unsigned mode;int try_only,acquired,leave;HANDLE entered,release;} Job;
static DWORD WINAPI worker(LPVOID argument){
 Job *job=argument;CvProgramPermit permit={0};job->acquired=CvProgramGateEnter(job->gate,job->mode,job->try_only,&permit);SetEvent(job->entered);
 if(job->acquired){CHECK(WaitForSingleObject(job->release,5000)==WAIT_OBJECT_0);job->leave=CvProgramGateLeave(&permit);}return 0;
}
static DWORD WINAPI foreign_release(LPVOID pointer){return CvProgramGateLeave((CvProgramPermit*)pointer)?1:0;}
static HANDLE start(Job *j,CvProgramGate *g,unsigned mode,int try_only){
 *j=(Job){0};j->gate=g;j->mode=mode;j->try_only=try_only;j->entered=CreateEventW(NULL,TRUE,FALSE,NULL);j->release=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(j->entered&&j->release);HANDLE h=CreateThread(NULL,0,worker,j,0,NULL);CHECK(h);return h;
}
static void end(Job *j,HANDLE h){SetEvent(j->release);CHECK(WaitForSingleObject(h,5000)==WAIT_OBJECT_0);CloseHandle(h);CloseHandle(j->entered);CloseHandle(j->release);}
static LONG WINAPI fault(EXCEPTION_POINTERS *p){fprintf(stderr,"OWNED_GATE_EXCEPTION %lx\n",(unsigned long)p->ExceptionRecord->ExceptionCode);return EXCEPTION_EXECUTE_HANDLER;}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);SetUnhandledExceptionFilter(fault);
 CHECK(!CvProgramGateCreate(0,2,3)&&!CvProgramGateCreate(1,0,3)&&!CvProgramGateCreate(1,2,0));PASS("unknown object generations cannot create a gate");
 CvProgramGate *g=CvProgramGateCreate(1,2,3),*other=CvProgramGateCreate(1,4,3);CHECK(g&&other);
 CvProgramPermit read={0},write={0},bad={0};CHECK(!CvProgramGateEnter(g,99,1,&bad));PASS("invalid access mode refused");
 CHECK(CvProgramGateEnter(g,CV_GATE_READ,0,&read));CHECK(CvProgramGateMatches(&read,1,2,3)&&!CvProgramGateMatches(&read,1,2,4));PASS("gate identity includes object generation and current link");
 CHECK(!CvProgramGateEnter(g,CV_GATE_WRITE,1,&write)&&!CvProgramGateEnter(g,CV_GATE_READ,1,&bad));PASS("recursive read or lock upgrade refused without deadlocking");
 CHECK(!CvProgramGateSetLink(&read,4));PASS("read lease cannot update link metadata");
 CHECK(!CvProgramGateDestroy(g));PASS("destroy refuses a live lease");
 Job j;HANDLE h=start(&j,g,CV_GATE_READ,1);CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0&&j.acquired);end(&j,h);CHECK(j.leave);PASS("independent readers of one program run concurrently");
 h=start(&j,g,CV_GATE_APPLY,1);CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0&&!j.acquired);end(&j,h);PASS("temporary uniform edit cannot acquire over an existing draw reader");
 HANDLE foreign=CreateThread(NULL,0,foreign_release,&read,0,NULL);CHECK(foreign&&WaitForSingleObject(foreign,5000)==WAIT_OBJECT_0);DWORD foreign_result=1;CHECK(GetExitCodeThread(foreign,&foreign_result)&&foreign_result==0);CloseHandle(foreign);PASS("another thread cannot release a lease it does not own");
 CvProgramPermit copy=read;CHECK(CvProgramGateLeave(&read)&&!CvProgramGateLeave(&copy));PASS("copied or already released permit cannot unlock twice");
 CHECK(CvProgramGateEnter(g,CV_GATE_APPLY,0,&write));
 h=start(&j,g,CV_GATE_READ,1);CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0&&!j.acquired);end(&j,h);PASS("same-program reader cannot observe an active temporary edit");
 h=start(&j,other,CV_GATE_WRITE,1);CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0&&j.acquired);end(&j,h);PASS("a different program remains writable during a temporary edit");
 h=start(&j,g,CV_GATE_READ,0);CHECK(WaitForSingleObject(j.entered,80)==WAIT_TIMEOUT);CHECK(!CvProgramGateDestroy(g));CHECK(CvProgramGateLeave(&write));CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0&&j.acquired);end(&j,h);PASS("fallback draw waits for restore instead of reading adjusted uniforms");
 CHECK(CvProgramGateEnter(g,CV_GATE_WRITE,0,&write)&&CvProgramGateSetLink(&write,17));CHECK(!CvProgramGateMatches(&write,1,2,3)&&CvProgramGateMatches(&write,1,2,17));CHECK(CvProgramGateLeave(&write));PASS("relink invalidates stale requests while retaining the same resource lock");
 CHECK(CvProgramGateEnter(g,CV_GATE_APPLY,0,&write));CHECK(!CvProgramGateSetLink(&write,18));CHECK(CvProgramGateLeave(&write));PASS("temporary-edit lease cannot masquerade as a relink operation");
 CvProgramGatePoison(g);CHECK(CvProgramGatePoisoned(g)&&!CvProgramGateEnter(g,CV_GATE_APPLY,1,&write));CHECK(CvProgramGateEnter(g,CV_GATE_READ,0,&read)&&CvProgramGateLeave(&read));CHECK(CvProgramGateEnter(g,CV_GATE_WRITE,0,&write)&&CvProgramGateLeave(&write));PASS("poison disables edits while original draw and application writes can continue");
 CHECK(CvProgramGateDestroy(g)&&CvProgramGateDestroy(other));PASS("drained independent gates destroy successfully");
 printf("{\"passed\":%u,\"scope\":\"Owned program-resource coordination; not installed host coverage\",\"runtimeIntegrated\":false}\n",passed);return 0;
}
