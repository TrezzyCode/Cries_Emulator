#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "program_router.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
static CvProgramIdentity identity(uint64_t group,uint64_t generation,uint64_t link,uint32_t name){return (CvProgramIdentity){group,11,generation,link,name,0};}
static DWORD WINAPI foreign_release(LPVOID p){return CvProgramRouterRelease(p)?1:0;}
typedef struct {CvProgramRouter *router;CvProgramIdentity id;HANDLE retained,entered,release;int okay;} Job;
static DWORD WINAPI waiter(LPVOID p){Job *j=p;CvRouteReference ref={0};CvProgramPermit permit={0};CHECK(CvProgramRouterReference(j->router,&j->id,&ref));SetEvent(j->retained);CHECK(CvProgramGateEnter(ref.gate,CV_GATE_READ,0,&permit));SetEvent(j->entered);CHECK(WaitForSingleObject(j->release,5000)==WAIT_OBJECT_0);j->okay=CvProgramGateLeave(&permit)&&CvProgramRouterRelease(&ref);return 0;}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 CvProgramRouter *r=CvProgramRouterCreate();CHECK(r);CvProgramIdentity a=identity(1,100,200,51),b=identity(1,101,201,52),other=identity(2,100,200,51),bad=a;CvRouteReference x={0},y={0},z={0};
 bad.program_generation=0;CHECK(!CvProgramRouterRegister(r,&bad)&&!CvProgramRouterReference(r,&a,&x));PASS("unknown generations and unregistered objects cannot provide a gate");
 CHECK(CvProgramRouterRegister(r,&a)&&CvProgramRouterRegister(r,&a)&&CvProgramRouterRegister(r,&b)&&CvProgramRouterRegister(r,&other));PASS("registration is idempotent while distinct objects and groups remain separate");
 CHECK(CvProgramRouterReference(r,&a,&x));bad=a;bad.context_generation++;CHECK(CvProgramRouterReference(r,&bad,&y)&&x.gate==y.gate);CHECK(CvProgramRouterReference(r,&other,&z)&&x.gate!=z.gate&&CvProgramRouterRelease(&z));PASS("shared contexts resolve one stable gate, independent groups get another");
 bad=a;bad.program_generation++;CHECK(!CvProgramRouterRegister(r,&bad));bad=a;bad.program++;CHECK(!CvProgramRouterRegister(r,&bad));PASS("live numeric-handle and generation collisions are not guessed equivalent");
 CHECK(!CvProgramRouterReference(r,&b,&x)&&x.gate==y.gate);PASS("acquiring into retained token storage cannot leak or replace its reference");
 CvRouteReference copy=x;CHECK(!CvProgramRouterRelease(&copy));CHECK(!CvProgramRouterDestroy(r));PASS("copied reference and premature router destruction are refused");
 HANDLE thread=CreateThread(NULL,0,foreign_release,&x,0,NULL);CHECK(thread&&WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);DWORD result=1;CHECK(GetExitCodeThread(thread,&result)&&!result);CloseHandle(thread);PASS("foreign thread cannot drop an owner's retained reference");
 CvProgramPermit write={0},read={0};CHECK(CvProgramGateEnter(x.gate,CV_GATE_READ,0,&read)&&!CvProgramRouterRelink(&x,&read,202)&&!CvProgramRouterRetire(&x,&read)&&CvProgramGateLeave(&read));PASS("read access cannot perform relink or retirement");
 CHECK(CvProgramGateEnter(x.gate,CV_GATE_WRITE,0,&write));CvProgramGate *saved=x.gate;
 CHECK(CvProgramRouterRelink(&x,&write,202)&&!CvProgramRouterRelink(&x,&write,200)&&!CvProgramRouterRelink(&x,&write,202));CHECK(!CvProgramGateMatches(&write,1,100,200)&&CvProgramGateMatches(&write,1,100,202));
 bad=a;bad.link_generation=202;CHECK(!CvProgramRouterReference(r,&a,&z)&&CvProgramRouterReference(r,&bad,&z)&&z.gate==saved);CHECK(CvProgramRouterRelease(&z)&&CvProgramGateLeave(&write));a=bad;PASS("relink keeps one gate, rejects stale lookup and never rewinds generations");
 CHECK(CvProgramRouterRelease(&y));Job j={r,a,CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),CreateEventW(NULL,TRUE,FALSE,NULL),0};CHECK(j.retained&&j.entered&&j.release);
 CHECK(CvProgramGateEnter(x.gate,CV_GATE_APPLY,0,&write));thread=CreateThread(NULL,0,waiter,&j,0,NULL);CHECK(thread&&WaitForSingleObject(j.retained,5000)==WAIT_OBJECT_0&&WaitForSingleObject(j.entered,60)==WAIT_TIMEOUT&&!CvProgramRouterDestroy(r));CHECK(CvProgramGateLeave(&write));CHECK(WaitForSingleObject(j.entered,5000)==WAIT_OBJECT_0);SetEvent(j.release);CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0&&j.okay);CloseHandle(thread);CloseHandle(j.retained);CloseHandle(j.entered);CloseHandle(j.release);PASS("waiting shared-context reader retains gate lifetime until restoration completes");
 CHECK(CvProgramRouterReference(r,&a,&y));CHECK(CvProgramGateEnter(x.gate,CV_GATE_WRITE,0,&write)&&!CvProgramRouterRetire(&x,&write));CHECK(CvProgramRouterRelease(&y)&&CvProgramRouterRetire(&x,&write)&&!CvProgramRouterReference(r,&a,&z));bad=a;bad.program_generation=999;CHECK(!CvProgramRouterRegister(r,&bad));CHECK(CvProgramGateLeave(&write)&&CvProgramRouterRelease(&x));CHECK(CvProgramRouterRegister(r,&bad)&&CvProgramRouterReference(r,&bad,&x)&&CvProgramRouterRelease(&x));PASS("actual retirement waits for references, then numeric reuse requires a new object generation");
 CHECK(CvProgramRouterDestroy(r));PASS("drained registry destroys without leaking live program resources");
 r=CvProgramRouterCreate();CHECK(r);for(unsigned i=0;i<64;i++){bad=identity(1,1000+i,2000+i,400+i);CHECK(CvProgramRouterRegister(r,&bad));}bad=identity(1,9999,9999,9999);CHECK(!CvProgramRouterRegister(r,&bad));a=identity(1,1000,2000,400);CHECK(CvProgramRouterReference(r,&a,&x)&&CvProgramRouterRelease(&x));PASS("bounded registry capacity refuses additions without evicting an existing gate");
 CvRouteReference refs[128]={0};for(unsigned i=0;i<128;i++)CHECK(CvProgramRouterReference(r,&a,&refs[i]));CHECK(!CvProgramRouterReference(r,&a,&x));for(unsigned i=0;i<128;i++)CHECK(CvProgramRouterRelease(&refs[i]));CHECK(CvProgramRouterDestroy(r));PASS("bounded reference capacity rejects overflow and drains exactly once");
 printf("{\"passed\":%u,\"scope\":\"Owned identity-keyed gate routing and lifetime; not host admission\",\"runtimeIntegrated\":false}\n",passed);return 0;
}
