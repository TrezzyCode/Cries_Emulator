#include "rig_scene.h"
#include <math.h>
#include <string.h>
static int take(size_t bytes,size_t *offset,uint64_t amount){if(*offset>bytes||amount>bytes-*offset)return 0;*offset+=(size_t)amount;return 1;}
int CvRigSceneDecode(const void *value,size_t bytes,CvRigScene *output){
 if(!value||!output||((uintptr_t)value&3)||bytes<96||bytes>CV_RIG_BYTES)return 0;
 const unsigned char *data=value;uint32_t h[8];memcpy(h,data,32);
 if(h[0]!=0x31534743u||(h[1]!=1&&h[1]!=2)||!h[2]||h[2]>CV_RIG_PARTS||h[3]<2||h[3]>(h[1]==1?120u:CV_RIG_FRAMES)||h[4]<64||h[4]>1920||h[5]<64||h[5]>1080||h[6]!=h[1]-1||h[7])return 0;
 CvRigScene s={0};s.version=h[1];s.count=h[2];s.frames=h[3];s.width=h[4];s.height=h[5];memcpy(s.projection,data+32,64);
 for(unsigned i=0;i<16;i++)if(!isfinite(s.projection[i])||fabsf(s.projection[i])>1000000)return 0;
 size_t at=96;
 if(s.version==2){size_t start=at;if(!take(bytes,&at,(uint64_t)s.frames*4))return 0;s.visibility=(const uint32_t*)(data+start);for(unsigned i=0;i<s.frames;i++)if(s.visibility[i]&~((1u<<s.count)-1))return 0;}
 for(unsigned i=0;i<s.count;i++){
  size_t start=at;if(!take(bytes,&at,16))return 0;uint32_t p[4];memcpy(p,data+start,16);
  if(!p[0]||p[0]>CV_SKIN_VERTICES||p[1]<3||p[1]>CV_SKIN_INDICES||p[1]%3||!p[2]||p[2]>CV_SKIN_BONES||p[3]>0xffffffu)return 0;
  CvRigPart *part=s.parts+i;part->vertex_count=p[0];part->index_count=p[1];part->bones=p[2];part->color[0]=(float)((p[3]>>16)&255)/255;part->color[1]=(float)((p[3]>>8)&255)/255;part->color[2]=(float)(p[3]&255)/255;
  start=at;if(!take(bytes,&at,(uint64_t)p[0]*sizeof(CvSkinVertex)))return 0;part->vertices=(const CvSkinVertex*)(data+start);
  start=at;if(!take(bytes,&at,(uint64_t)p[1]*4))return 0;part->indices=(const uint32_t*)(data+start);
  start=at;if(!take(bytes,&at,(uint64_t)s.frames*p[2]*64))return 0;part->palettes=(const float*)(data+start);
  if(!CvSkinMeshValid(part->vertices,p[0],part->indices,p[1],p[2]))return 0;
  for(unsigned frame=0;frame<s.frames;frame++)if(!CvSkinPoseValid(part->palettes+(size_t)frame*p[2]*16,p[2],s.projection))return 0;
 }
 if(at!=bytes)return 0;*output=s;return 1;
}
uint32_t CvRigSceneVisibility(const CvRigScene *s,uint32_t frame){if(!s||!s->count||s->count>CV_RIG_PARTS||frame>=s->frames||s->frames<2||s->frames>CV_RIG_FRAMES)return 0;uint32_t all=(1u<<s->count)-1;if(s->version==1)return all;if(s->version!=2||!s->visibility)return 0;uint32_t mask=s->visibility[frame];return mask&~all?0:mask;}
const float *CvRigScenePalette(const CvRigScene *s,uint32_t part,uint32_t frame){if(!s||part>=s->count||part>=CV_RIG_PARTS||frame>=s->frames||s->frames<2||s->frames>CV_RIG_FRAMES)return NULL;const CvRigPart *p=s->parts+part;return p->palettes&&p->bones&&p->bones<=CV_SKIN_BONES?p->palettes+(size_t)frame*p->bones*16:NULL;}
int CvRigSceneFrame(uint32_t frames,uint32_t duration,uint64_t elapsed,unsigned loop,uint32_t *frame,unsigned *finished){
 if(!frame||!finished||frames<2||frames>CV_RIG_FRAMES||!duration||duration>60000||loop>1)return 0;
 unsigned end=!loop&&elapsed>=duration;uint64_t time=loop?elapsed%duration:(end?duration:elapsed);
 *frame=(uint32_t)(time*(frames-1)/duration);*finished=end;return 1;
}
int CvRigSceneBlend(uint32_t frames,uint32_t duration,uint64_t elapsed,unsigned loop,uint32_t *frame,uint32_t *next,float *alpha){
 unsigned finished;if(!next||!alpha||!CvRigSceneFrame(frames,duration,elapsed,loop,frame,&finished))return 0;
 uint64_t time=loop?elapsed%duration:(finished?duration:elapsed);
 *next=*frame+1<frames?*frame+1:*frame;*alpha=*next==*frame?0.0f:(float)((time*(frames-1))%duration)/(float)duration;return 1;
}
