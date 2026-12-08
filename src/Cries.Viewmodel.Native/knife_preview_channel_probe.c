#include "knife_preview_channel.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
int wmain(int argc,wchar_t **argv){
 if(argc!=3)return 2;CvKnifePreviewInitialize(argv[1],(uint32_t)wcstoul(argv[2],NULL,10));uint64_t d=0,r=0;uint32_t c=0;
 if(!CvKnifePreviewRequest(&d,&r,&c))return 3;CvKnifePreviewRecord(d,r,0,1);puts("ready");fflush(stdout);
 uint64_t stop=GetTickCount64()+5000;while(GetTickCount64()<stop){if(!CvKnifePreviewLease(d,r)){puts("revoked");return 0;}Sleep(10);}return 4;
}
