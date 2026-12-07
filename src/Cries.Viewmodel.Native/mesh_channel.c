#include "mesh_channel.h"
#include <stdio.h>
#include <string.h>
static HANDLE mapping;static unsigned char *view;static uint32_t actor,sequence;
static uint32_t u32(unsigned n){uint32_t x;memcpy(&x,view+n,4);return x;}
static uint64_t u64(unsigned n){uint64_t x;memcpy(&x,view+n,8);return x;}
static void put32(unsigned at,uint32_t n){memcpy(view+at,&n,4);}
static void put64(unsigned at,uint64_t n){memcpy(view+at,&n,8);}
void CvMeshChannelInitialize(const wchar_t *channel,uint32_t owner){
 if(mapping||!channel||!owner)return;wchar_t name[160];if(swprintf(name,160,L"%ls-mesh",channel)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);if(!mapping)return;view=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,CV_MESH_HEADER+CV_MESH_CAPACITY);
 if(!view)return;if(u32(0)!=0x434d4553u||u32(4)!=2||u32(8)!=owner||u32(12)!=CV_MESH_CAPACITY){UnmapViewOfFile(view);view=NULL;return;}actor=owner;sequence=u32(32);
}
int CvMeshChannelRequest(uint64_t *deadline,uint64_t *request){
 if(!view||u32(0)!=0x434d4553u||u32(4)!=2||u32(8)!=actor||u32(12)!=CV_MESH_CAPACITY)return 0;
 uint64_t d=*(const volatile uint64_t*)(view+16);if(!d)return 0;MemoryBarrier();uint64_t r=u64(24);MemoryBarrier();if(!r||d!=*(const volatile uint64_t*)(view+16))return 0;
 *deadline=d;*request=r;return 1;
}
int CvMeshChannelReady(void){return view&&u32(400)==CV_MESH_PARTS&&u32(396)==0&&u32(404)==0&&u32(392)==u32(32)&&(u32(32)&1)==0;}
int CvMeshChannelPublish(uint64_t deadline,uint64_t request,const CvExecutableIdentity *identity,uint32_t texture,const unsigned char digest[32],const float texture_transform[4],const CvMeshRequest *draw,const CvMeshSnapshot *s,const CvMeshPart *part){
 DWORD saved=GetLastError();int okay=0;uint64_t d=0,r=0,now=GetTickCount64();
 if(!identity||!draw||!s||!part||part->ordinal<1||part->ordinal>CV_MESH_PARTS||!CvMeshChannelReady()||!digest||!texture_transform||!CvMeshChannelRequest(&d,&r)||d!=deadline||r!=request||now>=d||d-now>15000||sequence>UINT32_MAX-2)goto done;
 uint32_t bytes=s->reason==CV_MESH_OK?s->vertex_bytes+s->index_bytes:0;if(bytes>CV_MESH_CAPACITY||(!s->reason&&(!s->payload||!bytes)))goto done;
 unsigned char hash[32]={0};if(bytes&&!CvObserverHash(s->payload,bytes,hash))goto done;
 if(!CvMeshChannelRequest(&d,&r)||d!=deadline||r!=request||!CvMeshChannelReady()||GetTickCount64()>=deadline)goto done;
 InterlockedExchange((volatile LONG*)(view+32),(LONG)++sequence);memset(view+36,0,392-36);memset(view+408,0,CV_MESH_HEADER-408);
 put32(36,s->reason);put64(40,request);put64(48,now);put32(56,bytes);put32(60,draw->mode);memcpy(view+64,hash,32);memcpy(view+96,identity->vertex,32);memcpy(view+128,identity->fragment,32);
 put64(160,draw->context);put64(168,identity->identity.share_group);put64(176,identity->identity.context_generation);put32(184,draw->program);put32(188,s->vao);put32(192,s->ebo);put32(196,texture);
 put32(200,s->vertex_count);put32(204,s->index_count);put32(208,s->source_first);put32(212,draw->type);put32(216,s->vertex_bytes);put32(220,s->index_bytes);put64(232,identity->identity.program_generation);put64(240,identity->identity.link_generation);memcpy(view+256,&s->position,sizeof(s->position));memcpy(view+288,&s->uv,sizeof(s->uv));memcpy(view+320,digest,32);
 put32(408,part->ordinal);memcpy(view+416,part->object_to_world,64);put64(480,part->scene);put64(488,part->reset);put64(496,part->draw);memcpy(view+352,texture_transform,16);memcpy(view+368,s->state,24);if(bytes)memcpy(view+CV_MESH_HEADER,s->payload,bytes);MemoryBarrier();InterlockedExchange((volatile LONG*)(view+32),(LONG)++sequence);okay=1;
done:SetLastError(saved);return okay;
}
