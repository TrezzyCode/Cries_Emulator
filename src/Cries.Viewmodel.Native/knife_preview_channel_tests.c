#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t owned_tick;static unsigned clock_calls;
static ULONGLONG WINAPI fake_tick(void){clock_calls++;return owned_tick;}
#define GetTickCount64 fake_tick
#include "knife_preview_channel.c"
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;static unsigned char bytes[128] __attribute__((aligned(16)));
static void reset(void){memset(bytes,0,sizeof(bytes));view=bytes;actor=77;sequence=0;revision_seen=matched=drawn=refused=last_publish=0;owned_tick=100000;p32(0,CV_KNIFE_PREVIEW_MAGIC);p32(4,1);p32(8,77);p32(12,128);p64(16,112500);p64(24,1);p32(32,2);p32(36,1);p32(40,42);}
int main(void){
 uint64_t d=0,r=0;uint32_t c=0;CHECK(!CvKnifePreviewRequest(&d,&r,&c)&&!clock_calls);reset();p64(16,0);CHECK(!CvKnifePreviewRequest(&d,&r,&c)&&!clock_calls);reset();CHECK(CvKnifePreviewRequest(&d,&r,&c)&&d==112500&&r==1&&c==42);CHECK(CvKnifePreviewLease(d,r));CHECK(!CvKnifePreviewLease(d+1,r));CHECK(!CvKnifePreviewLease(d,r+1));
 const unsigned words[]={0,4,8,12,32,36,40,44,48,52,56,60};for(unsigned k=0;k<sizeof(words)/sizeof(*words);k++){reset();p32(words[k],words[k]==40?0:u32(words[k])^1);CHECK(!CvKnifePreviewRequest(&d,&r,&c));}
 for(unsigned at=16;at<=24;at+=8){reset();p64(at,0);CHECK(!CvKnifePreviewRequest(&d,&r,&c));}
 reset();owned_tick=112500;CHECK(!CvKnifePreviewRequest(&d,&r,&c));reset();owned_tick=112501;CHECK(!CvKnifePreviewRequest(&d,&r,&c));reset();p64(16,115001);CHECK(!CvKnifePreviewRequest(&d,&r,&c));reset();p32(32,3);CHECK(!CvKnifePreviewRequest(&d,&r,&c));reset();p32(32,0);CHECK(!CvKnifePreviewRequest(&d,&r,&c));
 reset();CHECK(!CvKnifePreviewRequest(NULL,&r,&c));CHECK(!CvKnifePreviewRequest(&d,NULL,&c));CHECK(!CvKnifePreviewRequest(&d,&r,NULL));
 reset();SetLastError(0x4231);CvKnifePreviewRecord(112500,1,0,1);CHECK(GetLastError()==0x4231&&u32(64)==2&&u32(68)==GetCurrentProcessId());CHECK(u64(80)==1&&u64(88)==112500&&u64(96)==1&&u64(104)==1&&u64(112)==0);owned_tick+=101;CvKnifePreviewRecord(112500,1,3,0);CHECK(u64(96)==2&&u64(104)==1&&u64(112)==1&&u32(120)==3);CHECK(u64(16)==112500&&u64(24)==1&&u32(32)==2&&u32(36)==1);
 CvKnifePreviewRecord(112500,2,4,0);CHECK(u64(80)==2&&u64(96)==1&&u64(104)==0&&u64(112)==1);CvKnifePreviewDrawInfo(4,3939,3);CvKnifePreviewDrawAction(6);CvKnifePreviewRecord(112500,7,4,0);CHECK(u32(124)==(4u|(3u<<8)|(3939u<<16)|(6u<<28)));CvKnifePreviewDrawInfo(4,3939,3);CvKnifePreviewRecord(112500,8,4,0);CHECK((u32(124)>>28)==0);sequence=UINT32_MAX-1;uint32_t before=u32(64);CvKnifePreviewRecord(112500,2,4,0);CHECK(u32(64)==before);
 reset();p32(4,2);p32(44,1);CHECK(CvKnifePreviewRequest(&d,&r,&c)&&!CvKnifePreviewIntent(d,r));p32(44,2);CHECK(CvKnifePreviewIntent(d,r));CHECK(!CvKnifePreviewIntent(d+1,r));p32(44,0);CHECK(!CvKnifePreviewRequest(&d,&r,&c));p32(44,3);CHECK(!CvKnifePreviewRequest(&d,&r,&c));p32(44,2);p32(48,1);CHECK(!CvKnifePreviewRequest(&d,&r,&c));
 reset();p32(4,2);p32(44,2);p64(16,160000);CHECK(CvKnifePreviewRequest(&d,&r,&c)&&d==160000);p64(16,160001);CHECK(!CvKnifePreviewRequest(&d,&r,&c));p64(16,160000);owned_tick=159999;CHECK(CvKnifePreviewRequest(&d,&r,&c));owned_tick=160000;CHECK(!CvKnifePreviewRequest(&d,&r,&c));
 reset();p32(4,2);p32(44,1);p64(16,160000);CHECK(!CvKnifePreviewRequest(&d,&r,&c));reset();p64(16,160000);CHECK(!CvKnifePreviewRequest(&d,&r,&c));
 printf("{\"knifePreviewChannelChecks\":%u,\"zeroLeaseNoClock\":true,\"gameAccess\":false}\n",checks);return 0;
}
