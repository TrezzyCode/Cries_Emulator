#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "knife_preview_channel.h"
static HANDLE mapping;static unsigned char *view;static uint32_t actor,sequence,draw_info;static uint64_t revision_seen,matched,drawn,refused,last_publish;
static uint32_t u32(unsigned at){uint32_t n;memcpy(&n,view+at,4);return n;}
static uint64_t u64(unsigned at){uint64_t n;memcpy(&n,view+at,8);return n;}
static void p32(unsigned at,uint32_t n){memcpy(view+at,&n,4);}static void p64(unsigned at,uint64_t n){memcpy(view+at,&n,8);}
void CvKnifePreviewInitialize(const wchar_t *name,uint32_t owner){
 if(mapping||!name||!owner)return;wchar_t full[160];if(swprintf(full,160,L"%ls-knife-preview",name)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,full);if(!mapping)return;view=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,CV_KNIFE_PREVIEW_BYTES);if(!view)return;
 if(u32(0)!=CV_KNIFE_PREVIEW_MAGIC||(u32(4)!=1&&u32(4)!=2)||u32(8)!=owner||u32(12)!=CV_KNIFE_PREVIEW_BYTES){UnmapViewOfFile(view);view=NULL;return;}actor=owner;
}
int CvKnifePreviewRequest(uint64_t *deadline,uint64_t *revision,uint32_t *client){
 if(!view||!deadline||!revision||!client||!*(const volatile uint64_t*)(view+16))return 0;
 uint32_t before=*(const volatile uint32_t*)(view+32);if(!before||(before&1))return 0;MemoryBarrier();
 uint64_t d=u64(16),r=u64(24);uint32_t pid=u32(40);int okay=u32(0)==CV_KNIFE_PREVIEW_MAGIC&&(u32(4)==1||u32(4)==2)&&u32(8)==actor&&u32(12)==CV_KNIFE_PREVIEW_BYTES&&u32(36)==1&&pid&&r&&d;
 if(u32(4)==1){if(u32(44))okay=0;}else if(u32(44)!=1&&u32(44)!=2)okay=0;
 for(unsigned at=48;at<64;at+=4)if(u32(at))okay=0;MemoryBarrier();if(!okay||before!=*(const volatile uint32_t*)(view+32))return 0;
 uint64_t now=GetTickCount64();uint64_t limit=u32(4)==2&&u32(44)==2?60000:15000;if(now>=d||d-now>limit)return 0;*deadline=d;*revision=r;*client=pid;return 1;
}
int CvKnifePreviewLease(uint64_t d,uint64_t r){uint64_t now_d=0,now_r=0;uint32_t c=0;return CvKnifePreviewRequest(&now_d,&now_r,&c)&&now_d==d&&now_r==r;}
int CvKnifePreviewIntent(uint64_t d,uint64_t r){uint32_t before=view?*(const volatile uint32_t*)(view+32):0;if(!before||(before&1)||!CvKnifePreviewLease(d,r))return 0;MemoryBarrier();int result=u32(4)==2&&u32(44)==2;MemoryBarrier();return before==*(const volatile uint32_t*)(view+32)&&result;}
void CvKnifePreviewDrawInfo(uint32_t mode,uint32_t count,uint32_t type){draw_info=(mode&255)|((type&255)<<8)|((count&65535)<<16);}
void CvKnifePreviewDrawAction(uint32_t action){draw_info=(draw_info&0x0fffffffu)|((action&15u)<<28);}
void CvKnifePreviewRecord(uint64_t d,uint64_t r,uint32_t reason,int replaced){
 DWORD error=GetLastError();if(!view||!r)goto done;if(r!=revision_seen){revision_seen=r;matched=drawn=refused=last_publish=0;}matched++;if(replaced)drawn++;else refused++;
 uint64_t now=GetTickCount64();if(last_publish&&now-last_publish<100&&reason==0)goto done;if(sequence>UINT32_MAX-2)goto done;last_publish=now;
 InterlockedExchange((volatile LONG*)(view+64),(LONG)++sequence);p32(68,GetCurrentProcessId());p64(72,now);p64(80,r);p64(88,d);p64(96,matched);p64(104,drawn);p64(112,refused);p32(120,reason);p32(124,draw_info);MemoryBarrier();InterlockedExchange((volatile LONG*)(view+64),(LONG)++sequence);
done:SetLastError(error);
}
