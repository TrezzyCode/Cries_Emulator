#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "local_skin_channel.h"
#include "observer.h"
static HANDLE mapping;static const unsigned char *buffer;static uint32_t actor;
static uint32_t sequence(void){return buffer?*(const volatile uint32_t*)(buffer+16):0;}
static uint32_t u32(unsigned at){uint32_t n;memcpy(&n,buffer+at,4);return n;}
static uint64_t u64(unsigned at){uint64_t n;memcpy(&n,buffer+at,8);return n;}
void CvLocalSkinInitialize(const wchar_t *channel,uint32_t owner){
 if(mapping||!channel||!owner)return;wchar_t name[160];if(swprintf(name,160,L"%ls-local-skin",channel)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_READ,FALSE,name);if(!mapping)return;buffer=MapViewOfFile(mapping,FILE_MAP_READ,0,0,CV_SKIN_HEADER+CV_SKIN_PIXELS);if(!buffer)return;
 if(u32(0)!=0x43534b50u||u32(4)!=1||u32(8)!=owner||u32(12)!=CV_SKIN_PIXELS){UnmapViewOfFile(buffer);buffer=NULL;return;}actor=owner;
}
static int header(uint64_t deadline,uint64_t now){return buffer&&deadline&&now<deadline&&deadline-now<=15000&&u32(0)==0x43534b50u&&u32(4)==1&&u32(8)==actor&&u32(12)==CV_SKIN_PIXELS&&u32(20)==1&&u64(24)==deadline&&u64(32)>0&&u32(40)==256&&u32(44)==256&&u32(48)==1024&&u32(52)==CV_SKIN_PIXELS&&u32(56)==1&&u32(60)==0;}
int CvLocalSkinReady(uint64_t revision,uint64_t deadline,uint64_t now){
 if(!buffer||!revision)return 0;uint32_t before=sequence();if(!before||(before&1))return 0;MemoryBarrier();int okay=header(deadline,now)&&u64(32)==revision;MemoryBarrier();return okay&&before==sequence();
}
void CvLocalSkinFree(CvLocalSkinPixels *p){if(!p)return;if(p->pixels)HeapFree(GetProcessHeap(),0,p->pixels);memset(p,0,sizeof(*p));}
int CvLocalSkinCopy(uint64_t deadline,uint64_t now,CvLocalSkinPixels *out){
 DWORD saved=GetLastError();int okay=0;if(!out||out->pixels)goto done;memset(out,0,sizeof(*out));if(!buffer)goto done;
 uint32_t before=sequence();if(!before||(before&1))goto done;MemoryBarrier();if(!header(deadline,now))goto done;
 out->revision=u64(32);out->deadline=deadline;out->width=u32(40);out->height=u32(44);out->bytes=u32(52);out->target=u32(56);memcpy(out->digest,buffer+64,32);memcpy(out->pack,buffer+96,32);
 out->pixels=HeapAlloc(GetProcessHeap(),0,CV_SKIN_PIXELS);if(!out->pixels)goto failed;memcpy(out->pixels,buffer+CV_SKIN_HEADER,CV_SKIN_PIXELS);MemoryBarrier();if(before!=sequence())goto failed;
 unsigned char hash[32];if(!CvObserverHash(out->pixels,CV_SKIN_PIXELS,hash)||memcmp(hash,out->digest,32)||!CvLocalSkinReady(out->revision,deadline,GetTickCount64()))goto failed;
 okay=1;goto done;
failed:CvLocalSkinFree(out);
done:SetLastError(saved);return okay;
}
