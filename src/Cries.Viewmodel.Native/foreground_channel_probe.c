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
 for(unsigned i=0;i<5;i++){
#ifdef CV_FOREGROUND_POSE_SAMPLES
  if(i)Sleep(110);
#else
  if(i)Sleep(55);
#endif
  f.scene_sequence=1+i*10;f.reset_sequence=2+i*10;f.draw_sequence=3+i*10;
#ifdef CV_FOREGROUND_POSE_SAMPLES
  CvPoseSample pose={0};uint64_t request=0,deadline=0;
  if(CvForegroundChannelPoseRequest(&e,&f,&request,&deadline)){
   if(!CvForegroundChannelPoseLease(request,deadline)||CvForegroundChannelPoseLease(request+1,deadline))return 4;
   pose.valid=1;pose.samples=8;pose.vao=1;pose.ebo=2;pose.position=(CvMeshAttribute){3,GL_FLOAT,3,20,0,0,0};pose.index_type=GL_UNSIGNED_SHORT;
   for(unsigned j=0;j<16;j++)pose.object_to_world[j]=(j%5)==0;
   for(unsigned j=0;j<8;j++){pose.indices[j]=j;pose.points[j][0]=(float)j;}
  }
  SetLastError(0x12345);CvForegroundChannelDrawPose(&e,&f,4,3,1,1,&pose);
#else
  SetLastError(0x12345);CvForegroundChannelDraw(&e,&f,4,3,1,1);
#endif
  if(GetLastError()!=0x12345)return 3;
 }
 puts("{\"ownedForegroundWriter\":true,\"gameRuntimeChanged\":false}");return 0;
}
