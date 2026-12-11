#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "knife_preview_channel.h"
static HANDLE mapping;static unsigned char *view;static unsigned char pending_digest[32];static unsigned pending_index;static volatile LONG pending_active;
static uint32_t actor,sequence,draw_info;static uint64_t revision_seen,matched,drawn,refused,last_publish;
static uint32_t u32(unsigned at){uint32_t n;memcpy(&n,view+at,4);return n;}
static uint64_t u64(unsigned at){uint64_t n;memcpy(&n,view+at,8);return n;}
static void p32(unsigned at,uint32_t n){memcpy(view+at,&n,4);}static void p64(unsigned at,uint64_t n){memcpy(view+at,&n,8);}
static wchar_t channel_name[160];
const wchar_t *CvKnifeChannelName(void){return channel_name[0]?channel_name:0;}
void CvKnifePreviewInitialize(const wchar_t *name,uint32_t owner){
 if(mapping||!name||!owner)return;wchar_t full[160];if(swprintf(full,160,L"%ls-knife-preview",name)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,full);if(!mapping)return;view=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,CV_KNIFE_PREVIEW_BYTES);if(!view)return;
 if(u32(0)!=CV_KNIFE_PREVIEW_MAGIC||(u32(4)!=1&&u32(4)!=2)||u32(8)!=owner||u32(12)!=CV_KNIFE_PREVIEW_BYTES){UnmapViewOfFile(view);view=NULL;return;}actor=owner;{size_t i=0;for(;name[i]&&i<159;i++)channel_name[i]=name[i];channel_name[i]=0;}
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
 InterlockedExchange((volatile LONG*)(view+64),(LONG)++sequence);p32(68,GetCurrentProcessId());p64(72,now);p64(80,r);p64(88,d);p64(96,matched);p64(104,drawn);p64(112,refused);if((reason==21||(reason>>24)==0xBDu||(reason>>24)==0xCEu)&&InterlockedCompareExchange(&pending_active,1,1)){unsigned pi=pending_index%11u;uint32_t pc=0;{unsigned at=pi*3;pc=(uint32_t)pending_digest[at]|((uint32_t)pending_digest[at+1]<<8)|((uint32_t)pending_digest[at+2]<<16);}p32(120,0x80000000u|(pi<<24)|(pc&0xFFFFFFu));if(++pending_index>=11)InterlockedExchange(&pending_active,0);}else p32(120,reason);p32(124,draw_info);MemoryBarrier();InterlockedExchange((volatile LONG*)(view+64),(LONG)++sequence);
done:SetLastError(error);
}
/* The dedicated signature mapping proved unreliable inside the game process,
   so the shape digest travels over this channel instead: eight consecutive
   records whose reason field carries 0x80000000|(index<<24)|chunk. Ordinary
   reason codes never set the high bit, so readers can tell them apart. */
void CvKnifePreviewPublishDigest(const void *digest){
 /* The refusal record rewrites the reason field immediately, so a value written
    here would never be observed. Stash the digest and let the next eight
    refusal records carry one chunk each. */
 if(!digest)return;
 /* Re-stash only when the content changes: this is called on every refused
    frame, and resetting the cursor here would pin it at index 0 forever. */
 if(InterlockedCompareExchange(&pending_active,1,1)&&!memcmp(pending_digest,digest,32))return;
 memcpy(pending_digest,digest,32);pending_index=0;InterlockedExchange(&pending_active,1);
}

