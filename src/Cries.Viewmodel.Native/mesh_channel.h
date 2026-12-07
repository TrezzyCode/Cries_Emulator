#ifndef CV_MESH_CHANNEL_H
#define CV_MESH_CHANNEL_H
#include "mesh_capture.h"
#include "observer.h"
void CvMeshChannelInitialize(const wchar_t*,uint32_t);
int CvMeshChannelRequest(uint64_t *deadline,uint64_t *request);
int CvMeshChannelPublish(uint64_t deadline,uint64_t request,const CvExecutableIdentity*,uint32_t texture,const unsigned char digest[32],const float texture_transform[4],const CvMeshRequest*,const CvMeshSnapshot*);
#endif
