#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "foreground_channel.h"
int main(int argc,char **argv){
 if(argc!=3)return 2;wchar_t name[144];if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,argv[1],-1,name,144))return 2;
 uint32_t owner=(uint32_t)strtoul(argv[2],NULL,10);CvForegroundChannelInitialize(name,owner);
 CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,5,0};memset(e.vertex,1,32);memset(e.fragment,2,32);
 CvFacts f={0};f.context_generation=2;f.program_generation=3;f.link_generation=4;f.role=CV_WEAPON;f.verified_flags=CV_REQUIRED_FLAGS;for(unsigned i=0;i<16;i++)f.candidate_vp[i]=(i%5)==0;
 for(unsigned i=0;i<5;i++){if(i)Sleep(55);f.scene_sequence=1+i*10;f.reset_sequence=2+i*10;f.draw_sequence=3+i*10;SetLastError(0x12345);CvForegroundChannelDraw(&e,&f,4,3,1,1);if(GetLastError()!=0x12345)return 3;}
 puts("{\"ownedForegroundWriter\":true,\"gameRuntimeChanged\":false}");return 0;
}
