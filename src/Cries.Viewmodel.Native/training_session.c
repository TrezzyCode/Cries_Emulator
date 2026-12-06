#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <bcrypt.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include "training_session.h"
#include "runtime_profile.h"
#include "training_controller_pin.h"
#include "session_contract.h"
#include "session_snapshot.h"
#ifdef CV_RELEASE_VIEWMODEL
#include "program_audit.h"
#endif
_Static_assert(sizeof(CvTrainingChannel)==256,"training channel ABI");
_Static_assert(sizeof(CvSettings)==20,"settings ABI2");
_Static_assert(offsetof(CvTrainingChannel,offset_z)==12,"schema2 Z offset");
_Static_assert(offsetof(CvTrainingChannel,status_sequence)==128,"status cache line");
_Static_assert(offsetof(CvTrainingChannel,applied)==152,"status counters ABI");
static HANDLE mapping,owner;static CvTrainingChannel *channel;static uint64_t deadline,control_revision,last_applied,last_qualified,last_publish;static int trusted,armed;
static CvSessionSnapshot last_control;
static uint64_t details[8],cache_hits;
typedef struct {volatile LONG64 sequence;uint64_t tick,revision,scene,reset,draw;uint32_t kind,program,role,reason,flags,applied,restored,apply_reason;CvTrainingCameraMetrics metrics;uint64_t context,reserved;} TrainingEvent;
typedef struct {uint32_t magic,schema,owner,record_size,capacity;volatile LONG control_sequence;uint64_t reserved,until;volatile LONG64 written;unsigned char padding[16];TrainingEvent records[1024];} TrainingEvents;
_Static_assert(sizeof(TrainingEvent)==128,"training diagnostic event ABI");
_Static_assert(offsetof(TrainingEvents,records)==64,"training diagnostic header ABI");
static HANDLE event_mapping;static TrainingEvents *events;static uint64_t event_sequence;
void CvTrainingRecord(unsigned kind,unsigned program,uint64_t context,unsigned reason,const CvFacts *facts,const CvTrainingCameraMetrics *metrics,unsigned applied,unsigned restored,unsigned apply_reason){
 if(!trusted||!armed||!events)return;uint64_t now=GetTickCount64(),until=0;LONG before=InterlockedCompareExchange(&events->control_sequence,0,0);if(before<=0||(before&1))return;MemoryBarrier();until=events->until;MemoryBarrier();
 if(before!=InterlockedCompareExchange(&events->control_sequence,0,0)||until<=now||until-now>12000||event_sequence==INT64_MAX)return;
#ifndef CV_RELEASE_VIEWMODEL
 if(until>deadline)return;
#endif
 uint64_t serial=++event_sequence;TrainingEvent *slot=&events->records[(serial-1)%1024];InterlockedExchange64(&slot->sequence,0);
 TrainingEvent event={0};event.tick=now;event.revision=control_revision;event.kind=kind;event.program=program;event.context=context;event.reason=reason;event.applied=applied;event.restored=restored;event.apply_reason=apply_reason;
 if(facts){event.scene=facts->scene_sequence;event.reset=facts->reset_sequence;event.draw=facts->draw_sequence;event.role=facts->role;event.flags=facts->verified_flags;}if(metrics)event.metrics=*metrics;
 memcpy((unsigned char*)slot+8,(unsigned char*)&event+8,sizeof(event)-8);MemoryBarrier();InterlockedExchange64(&slot->sequence,(LONG64)serial);InterlockedExchange64(&events->written,(LONG64)serial);
}
void CvTrainingCacheHits(uint64_t hits,uint32_t prefix_failure){cache_hits=(hits&UINT32_MAX)|((uint64_t)prefix_failure<<32);}
void CvTrainingDetails(uint64_t sources,uint64_t packets,uint64_t rejected,uint64_t calibrations,uint64_t refused,uint64_t stage,uint64_t scenes,uint64_t flags){uint64_t v[8]={sources,packets,rejected,calibrations,refused,stage,scenes,flags};memcpy(details,v,sizeof(details));}
static int hash_file(const wchar_t *path,unsigned char digest[32]){
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE a=NULL;BCRYPT_HASH_HANDLE h=NULL;int okay=0;
 if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&BCryptCreateHash(a,&h,NULL,0,NULL,0,0)>=0){unsigned char b[65536];DWORD n=0;BOOL good=TRUE;do{good=ReadFile(f,b,sizeof(b),&n,NULL);if(!good||!n)break;if(BCryptHashData(h,b,n,0)<0){good=FALSE;break;}}while(n);if(good&&BCryptFinishHash(h,digest,32,0)>=0)okay=1;}
 if(h)BCryptDestroyHash(h);if(a)BCryptCloseAlgorithmProvider(a,0);CloseHandle(f);return okay;
}
static int expected_file(const wchar_t *path,const unsigned char expected[32]){unsigned char actual[32];return hash_file(path,actual)&&!memcmp(actual,expected,32);}
#ifdef CV_RELEASE_VIEWMODEL
#define SESSION_PREFIX L"Local\\CriesViewmodel-"
#define SESSION_ENV L"CRIES_VIEWMODEL_CHANNEL"
#define SESSION_ACTOR L"Cries.Viewmodel.Runtime.exe"
#define SESSION_SCHEMA 3
#else
#define SESSION_PREFIX L"Local\\CriesFovTraining-"
#define SESSION_ENV L"CRIES_FOV_TRAINING_CHANNEL"
#define SESSION_ACTOR L"Cries.FovTraining.exe"
#define SESSION_SCHEMA 2
#endif
static int hex_name(const wchar_t *name){const wchar_t prefix[]=SESSION_PREFIX;size_t n=wcslen(prefix);if(wcsncmp(name,prefix,n)||wcslen(name)!=n+32)return 0;for(size_t i=n;i<n+32;i++)if(!((name[i]>=L'0'&&name[i]<=L'9')||(name[i]>=L'a'&&name[i]<=L'f')))return 0;return 1;}
void CvTrainingInitialize(void){
 wchar_t name[128];DWORD n=GetEnvironmentVariableW(SESSION_ENV,name,128);if(!n||n>=128||!hex_name(name))return;
 mapping=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name);if(!mapping)return;channel=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(*channel));if(!channel)return;
 if(channel->magic!=0x43544635||channel->schema!=SESSION_SCHEMA||!channel->owner_pid)return;
 owner=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,channel->owner_pid);wchar_t actor[MAX_PATH];DWORD size=MAX_PATH,exit_code=0;
 if(!owner||!QueryFullProcessImageNameW(owner,0,actor,&size)||!GetExitCodeProcess(owner,&exit_code)||exit_code!=STILL_ACTIVE)return;
 const wchar_t *base=wcsrchr(actor,L'\\');if(!base||_wcsicmp(base+1,SESSION_ACTOR)||!expected_file(actor,training_controller_sha256))return;
 deadline=channel->deadline;
#ifdef CV_RELEASE_VIEWMODEL
 if(!CvSessionHeaderValid(channel->magic,channel->schema,deadline,GetTickCount64(),1))return;
#else
 if(!CvSessionHeaderValid(channel->magic,channel->schema,deadline,GetTickCount64(),0))return;
#endif
#ifdef CV_PINNED_PLAYER
#include "player_identity_pin.h"
 const unsigned char *player=cries_player_sha256;
#else
 static const unsigned char player[32]={0x51,0xb1,0x6e,0x74,0x7c,0xb3,0xed,0x6c,0xf0,0x92,0x78,0xd2,0x61,0x80,0x9c,0x30,0xbd,0x88,0xb1,0xf2,0x95,0xd6,0x11,0xfa,0xc8,0xc2,0xd9,0xcc,0x47,0xe6,0xdb,0xad};
#endif
 static const unsigned char renderer[32]={0xf3,0x85,0x89,0x93,0x19,0x62,0x44,0xa2,0x4f,0x55,0x84,0x5a,0xec,0x1e,0x46,0x77,0xf7,0x48,0x8a,0x41,0xd6,0x8f,0x37,0x80,0x72,0x5b,0xc9,0xc4,0x8d,0x12,0xec,0x97};
 wchar_t path[MAX_PATH];size=GetModuleFileNameW(NULL,path,MAX_PATH);HMODULE module=GetModuleHandleW(L"HD-Opengl-Native.dll");wchar_t native[MAX_PATH];
 if(!size||size>=MAX_PATH||_wcsicmp(path,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Player.exe")||!expected_file(path,player)||!module||!GetModuleFileNameW(module,native,MAX_PATH)||_wcsicmp(native,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Opengl-Native.dll")||!expected_file(native,renderer)){
  CvTrainingPublish(0,0,0x10000,0,0,0,0,0,0,0);return;
 }
 int argc=0;wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&argc);int instance=0;if(args){for(int i=1;i<argc;i++)if(!_wcsicmp(args[i],L"Android_1")||!_wcsicmp(args[i],L"-vmname=Android_1"))instance=1;LocalFree(args);}if(!instance){CvTrainingPublish(0,0,0x10001,0,0,0,0,0,0,0);return;}
 trusted=1;
#ifdef CV_RELEASE_VIEWMODEL
 CvProgramAuditInitialize(name,channel->owner_pid);
#endif
 wchar_t event_name[144];if(swprintf(event_name,144,L"%ls-events",name)>0){event_mapping=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,event_name);if(event_mapping){TrainingEvents *p=MapViewOfFile(event_mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(*p));if(p){if(p->magic==0x43544645&&p->schema==1&&p->owner==channel->owner_pid&&p->record_size==128&&p->capacity==1024)events=p;else UnmapViewOfFile(p);}}}
 CvTrainingPublish(0,0,CV_NOT_GAMEPLAY,0,0,0,0,0,0,0);
}
int CvTrainingRefresh(void){
 armed=0;if(!trusted||!channel||channel->magic!=0x43544635||channel->schema!=SESSION_SCHEMA||channel->deadline!=deadline)return 0;
#ifndef CV_RELEASE_VIEWMODEL
 if(GetTickCount64()>=deadline)return 0;
#endif
 uint32_t flags=0;uint64_t lease=0,revision=0;CvSettings settings={0};int stable=0;
 for(unsigned i=0;i<3;i++){LONG before=InterlockedCompareExchange(&channel->control_sequence,0,0);if(before<=0||(before&1))continue;MemoryBarrier();flags=channel->control_flags;lease=channel->lease;revision=channel->revision;memcpy(&settings,&channel->settings,16);settings.offset_z=channel->offset_z;MemoryBarrier();if(before==InterlockedCompareExchange(&channel->control_sequence,0,0)){stable=1;break;}}
 uint64_t now=GetTickCount64();CvSessionSnapshot observed={flags,1,lease,revision,settings},selected;
 if(!CvSessionSnapshotSelect(stable,&observed,&last_control,now,&selected))return 0;
 flags=selected.flags;revision=selected.revision;settings=selected.settings;
 if(revision!=control_revision){CvProfileSnapshot p;int published=0;for(unsigned i=0;i<3;i++)if(CvProfileRead(&p,sizeof(p))&&CvProfilePublish(&settings,sizeof(settings),p.revision)){published=1;break;}if(!published)return 0;control_revision=revision;}
 armed=(flags&CV_TRAINING_ARMED)!=0;return armed;
}
uint64_t CvTrainingRevision(void){return control_revision;}
void CvTrainingNote(const char *name){if(!channel||!trusted||!name||channel->diagnostic[0])return;size_t n=strnlen(name,31);memset(channel->diagnostic,0,sizeof(channel->diagnostic));memcpy(channel->diagnostic,name,n);}
void CvTrainingPublish(int healthy,int faulted,uint32_t reason,uint64_t applied,uint64_t restored,uint64_t refused,uint64_t matches,uint64_t coverage,int qualified,int changed){
 if(!channel)return;uint64_t now=GetTickCount64();if(qualified)last_qualified=control_revision;changed=changed&&last_applied!=control_revision;if(changed)last_applied=control_revision;
 if(!faulted&&!changed&&now-last_publish<100)return;last_publish=now;
 InterlockedIncrement(&channel->status_sequence);MemoryBarrier();channel->native_pid=GetCurrentProcessId();channel->heartbeat=now;
 memcpy(channel->padding,details,sizeof(details));
 memcpy(channel->tail,&cache_hits,sizeof(cache_hits));
 channel->native_flags=(trusted?CV_TRAINING_HOST:0)|(healthy?CV_TRAINING_HEALTHY:0)|(armed?CV_TRAINING_LEASE:0)|(faulted?CV_TRAINING_FAULT:0)|((faulted&2)?CV_TRAINING_WRITE_FAULT:0);channel->reason=reason;
 channel->applied=applied;channel->restored=restored;channel->refused=refused;channel->requested_revision=control_revision;channel->applied_revision=last_applied;channel->qualified_revision=last_qualified;channel->source_matches=matches;channel->coverage=coverage;
 MemoryBarrier();InterlockedIncrement(&channel->status_sequence);
}
