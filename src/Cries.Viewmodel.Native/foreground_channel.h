#ifndef CV_FOREGROUND_CHANNEL_H
#define CV_FOREGROUND_CHANNEL_H
#include <wchar.h>
#include "foreground_batch.h"
void CvForegroundChannelInitialize(const wchar_t*,uint32_t owner);
/* Default zero lease: one memory read, no clock/GL/file/allocation. */
void CvForegroundChannelDraw(const CvExecutableIdentity*,const CvFacts*,unsigned,int,int,int);
#ifdef CV_FOREGROUND_POSE_SAMPLES
int CvForegroundChannelPoseRequest(const CvExecutableIdentity*,const CvFacts*,uint64_t*,uint64_t*);
int CvForegroundChannelPoseLease(uint64_t,uint64_t);
void CvForegroundChannelDrawPose(const CvExecutableIdentity*,const CvFacts*,unsigned,int,int,int,const CvPoseSample*);
#endif
#endif
