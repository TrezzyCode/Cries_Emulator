#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "foreground_channel.h"
enum {FG_HEADER=256,FG_CAPACITY=CV_FOREGROUND_DRAWS*192};
typedef struct {
 uint32_t magic,schema,owner,capacity;volatile LONG64 deadline,request;volatile LONG sequence;uint32_t reason;
 uint64_t response_request,response_deadline;uint32_t bytes,pid;uint64_t ordinal,context,group,scene,reset,first,last,started,ended;
 uint32_t count,dropped,record_size,subset;volatile LONG ack;unsigned char padding[100];unsigned char payload[FG_CAPACITY];
} ForegroundWire;
_Static_assert(offsetof(ForegroundWire,payload)==FG_HEADER,"foreground header ABI");
_Static_assert(offsetof(ForegroundWire,ack)==152,"foreground ACK ABI");
static HANDLE mapping;static ForegroundWire *wire;static CvForegroundCollector collector;
static uint64_t request_seen,deadline_seen,ordinal;static uint32_t dropped;static LONG committed;
void CvForegroundChannelInitialize(const wchar_t *channel,uint32_t owner){
 wchar_t name[160];if(wire||!channel||!owner||swprintf(name,160,L"%ls-foreground",channel)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name);if(!mapping)return;
 ForegroundWire *p=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(*p));
 if(!p){CloseHandle(mapping);mapping=NULL;return;}
 if(p->magic!=0x43464742u||p->schema!=1||p->owner!=owner||p->capacity!=FG_CAPACITY||p->sequence!=0||p->ack!=0||p->pid!=0){UnmapViewOfFile(p);CloseHandle(mapping);mapping=NULL;return;}
 wire=p;
}
static uint64_t read64(volatile LONG64 *p){return (uint64_t)InterlockedCompareExchange64(p,0,0);}
static void emit(void *unused,const CvForegroundBatch *batch){
 (void)unused;ordinal++;
 if(!wire||!batch||!batch->count||batch->count>CV_FOREGROUND_DRAWS||committed>INT32_MAX-2||
    InterlockedCompareExchange(&wire->ack,0,0)!=committed||read64(&wire->request)!=request_seen||
    read64(&wire->deadline)!=deadline_seen||GetTickCount64()>=deadline_seen){if(dropped<UINT32_MAX)dropped++;return;}
 InterlockedExchange(&wire->sequence,committed+1);
 wire->reason=batch->reason;wire->response_request=request_seen;wire->response_deadline=deadline_seen;
 wire->bytes=batch->count*192;wire->pid=GetCurrentProcessId();wire->ordinal=ordinal;
 wire->context=batch->key.context;wire->group=batch->key.group;wire->scene=batch->key.scene;wire->reset=batch->key.reset;
 wire->first=batch->draws[0].draw;wire->last=batch->draws[batch->count-1].draw;wire->started=batch->started;wire->ended=batch->ended;
 wire->count=batch->count;wire->dropped=dropped;wire->record_size=192;wire->subset=1;
 memcpy(wire->payload,batch->draws,wire->bytes);MemoryBarrier();
 if(read64(&wire->request)!=request_seen||read64(&wire->deadline)!=deadline_seen||GetTickCount64()>=deadline_seen){InterlockedExchange(&wire->sequence,committed);return;}
 committed+=2;InterlockedExchange(&wire->sequence,committed);
}
void CvForegroundChannelDraw(const CvExecutableIdentity *e,const CvFacts *f,unsigned mode,int count,int indexed,int qualified){
 DWORD error=GetLastError();if(!wire)goto done;
 uint64_t until=read64(&wire->deadline);
 if(!until){if(collector.armed)CvForegroundCancel(&collector);goto done;}
 uint64_t request=read64(&wire->request),now=GetTickCount64();
 if(until<=now||until-now>12500||!request){CvForegroundCancel(&collector);goto done;}
 if(request!=request_seen){request_seen=request;deadline_seen=until;ordinal=0;dropped=0;CvForegroundArm(&collector,request,now,until);}
 if(until!=deadline_seen)goto done;
 CvForegroundObserve(&collector,now,e,f,mode,count,indexed,qualified,emit,NULL);
done:SetLastError(error);
}
