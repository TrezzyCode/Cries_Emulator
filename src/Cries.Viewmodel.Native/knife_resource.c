#include "knife_resource.h"
#include "knife_mount.h"
#include "observer.h"
#include <string.h>
int CvKnifeResourceDecode(const unsigned char *data,size_t bytes,CvKnifeResource *out){
 if(!data||!out||((uintptr_t)data&3)||bytes<128||bytes>1048576)return 0;uint32_t h[8];memcpy(h,data,32);
 if(h[0]!=0x314d4b43||h[1]!=1||!h[2]||h[2]>16384||h[3]<3||h[3]>65536||h[3]%3||h[4]!=bytes-128||h[5]||h[6]||h[7]||(uint64_t)h[2]*sizeof(CvSkinVertex)+(uint64_t)h[3]*4!=bytes-128)return 0;
 CvKnifeResource r={0};r.vertex_count=h[2];r.index_count=h[3];r.vertices=(const CvSkinVertex*)(data+128);r.indices=(const uint32_t*)(data+128+(size_t)h[2]*sizeof(CvSkinVertex));memcpy(r.grip,data+32,64);
 unsigned char digest[32];if(!CvObserverHash(data+128,bytes-128,digest)||memcmp(digest,data+96,32)||!CvSkinMeshValid(r.vertices,r.vertex_count,r.indices,r.index_count,1))return 0;
 const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};float palette[16],projection[16];if(!CvKnifeMountBuild(identity,identity,r.grip,palette,projection))return 0;*out=r;return 1;
}
