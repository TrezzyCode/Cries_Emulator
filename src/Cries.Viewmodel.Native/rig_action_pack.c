#include "rig_action_pack.h"
#include <bcrypt.h>
/* Resource-domain hashing has its own explicit 64 MiB bound. The observer's
   1 MiB shader/diagnostic bound is deliberately unchanged. Decode once before
   creating GPU resources; this function is never part of a per-frame path. */
static int resource_hash(const void *data,size_t bytes,unsigned char digest[32]){
 if(!data||!bytes||bytes>CV_RIG_BYTES||!digest)return 0;
 BCRYPT_ALG_HANDLE algorithm=NULL;if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return 0;
 NTSTATUS status=BCryptHash(algorithm,NULL,0,(PUCHAR)data,(ULONG)bytes,digest,32);
 BCryptCloseAlgorithmProvider(algorithm,0);return status>=0;
}
#include <string.h>
static uint32_t u32(const unsigned char *p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t u64(const unsigned char *p){uint64_t v;memcpy(&v,p,8);return v;}
static int same_mesh(const CvRigScene *a,const CvRigScene *b){
 if(a->count!=b->count||a->width!=b->width||a->height!=b->height)return 0;
 for(unsigned i=0;i<a->count;i++){
  const CvRigPart *x=a->parts+i,*y=b->parts+i;
  if(x->vertex_count!=y->vertex_count||x->index_count!=y->index_count||x->bones!=y->bones||memcmp(x->color,y->color,sizeof(x->color))||memcmp(x->vertices,y->vertices,(size_t)x->vertex_count*sizeof(CvSkinVertex))||memcmp(x->indices,y->indices,(size_t)x->index_count*4))return 0;
 }return 1;
}
int CvRigActionPackDecode(const void *value,size_t bytes,CvRigActionPack *output){
 if(!value||!output||((uintptr_t)value&3)||bytes<96||bytes>CV_RIG_BYTES)return 0;
 const unsigned char *data=value;uint32_t count=u32(data+8);
 if(u32(data)!=0x31504b43u||u32(data+4)!=1||!count||count>6||u32(data+12)!=64||u64(data+16)!=bytes||u64(data+24))return 0;
 size_t expected=32+(size_t)count*64;if(expected>bytes)return 0;CvRigActionPack pack={0};pack.count=count;unsigned previous=0;
 for(unsigned i=0;i<count;i++){
  const unsigned char *r=data+32+i*64;uint32_t id=u32(r),duration=u32(r+4),size=u32(r+16),loop=u32(r+20);uint64_t offset=u64(r+8);
  if(id<=previous||id>6||(!i&&id!=CV_RIG_IDLE)||!duration||duration>60000||loop!=(id==CV_RIG_IDLE)||u64(r+56))return 0;
  size_t padding=(16-expected%16)%16;if(padding>bytes-expected)return 0;
  for(size_t j=0;j<padding;j++)if(data[expected+j])return 0;expected+=padding;
  if(offset!=expected||size<96||size>bytes-expected)return 0;
  unsigned char digest[32];if(!resource_hash(data+expected,size,digest)||memcmp(digest,r+24,32))return 0;
  CvRigAction *a=pack.actions+i;a->id=id;a->duration_ms=duration;a->loop=loop;
  if(!CvRigSceneDecode(data+expected,size,&a->scene)||!CvRigSceneVisibility(&a->scene,0)||(i&&!same_mesh(&pack.actions[0].scene,&a->scene)))return 0;
  expected+=size;previous=id;
 }
 if(expected!=bytes)return 0;*output=pack;return 1;
}
const CvRigAction *CvRigActionFind(const CvRigActionPack *p,uint32_t id){if(!p||!p->count||p->count>6||id<1||id>6)return NULL;for(unsigned i=0;i<p->count;i++)if(p->actions[i].id==id)return p->actions+i;return NULL;}
int CvRigActionSample(const CvRigAction *a,uint64_t elapsed,uint32_t *frame,uint32_t *visibility,unsigned *finished){
 if(!a||!frame||!visibility||!finished||a->id<1||a->id>6||a->loop!=(a->id==CV_RIG_IDLE))return 0;
 uint32_t f;unsigned end;if(!CvRigSceneFrame(a->scene.frames,a->duration_ms,elapsed,a->loop,&f,&end))return 0;
 *frame=f;*finished=end;*visibility=CvRigSceneVisibility(&a->scene,f);return 1;
}

