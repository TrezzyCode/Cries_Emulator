#include "pose_sample.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
_Static_assert(sizeof(CvPoseSample)==272,"pose sample ABI");
static int range(const CvMeshGl *g,GLuint buffer,uint64_t at,uint64_t bytes){
 GLint mapped=-1;GLint64 length=-1;if(!buffer||at>INT64_MAX||bytes>INT64_MAX)return 0;
 g->buffer_i(buffer,GL_BUFFER_MAPPED,&mapped);g->buffer_i64(buffer,GL_BUFFER_SIZE,&length);
 return mapped==0&&length>0&&at<=(uint64_t)length&&bytes<=(uint64_t)length-at;
}
static int read_twice(const CvMeshGl *g,GLuint buffer,uint64_t at,unsigned size,void *out){
 unsigned char a[16],b[16];if(size>sizeof(a)||!range(g,buffer,at,size))return 0;
 memset(a,0xa5,sizeof(a));memset(b,0x5a,sizeof(b));g->read(buffer,(GLintptr)at,size,a);g->read(buffer,(GLintptr)at,size,b);
 if(memcmp(a,b,size))return 0;memcpy(out,a,size);return 1;
}
static int transform(const CvPoseGl *gl,GLuint program,float out[16]){
 GLint count=-1;gl->program_i(program,GL_ACTIVE_UNIFORMS,&count);if(count<1||count>4096)return 0;unsigned matched=0;
 const char *base="hlslcc_mtx4x4unity_ObjectToWorld";
 for(GLint i=0;i<count;i++){
  char name[128]={0};GLsizei length=-1;GLint size=-1;GLenum type=0;
  gl->active_uniform(program,(GLuint)i,sizeof(name),&length,&size,&type,name);
  if(length<1||length>=(GLsizei)sizeof(name)||name[length])return 0;
  if(!strcmp(name,base)||!strcmp(name,"hlslcc_mtx4x4unity_ObjectToWorld[0]")){
   if(type!=GL_FLOAT_VEC4||size!=4)return 0;matched++;
  }
 }
 if(matched!=1)return 0;GLint locations[4];
 for(unsigned i=0;i<4;i++){
  char name[96];snprintf(name,sizeof(name),"%s[%u]",base,i);locations[i]=gl->uniform_location(program,name);if(locations[i]<0)return 0;
  for(unsigned j=0;j<i;j++)if(locations[j]==locations[i])return 0;
  float value[16];for(unsigned j=0;j<16;j++)value[j]=NAN;
  gl->uniform_f(program,locations[i],value);
  for(unsigned j=0;j<4;j++)if(!isfinite(value[j])||fabsf(value[j])>1000000)return 0;
  for(unsigned j=4;j<16;j++)if(!isnan(value[j]))return 0;
  memcpy(out+i*4,value,16);
 }
 return fabsf(out[3])<1e-5f&&fabsf(out[7])<1e-5f&&fabsf(out[11])<1e-5f&&fabsf(out[15]-1)<1e-5f;
}
int CvPoseRead(const CvPoseGl *gl,const CvMeshRequest *r,CvPoseSample *out){
 DWORD error=GetLastError();CvPoseSample result={0};unsigned reason=CV_MESH_REQUEST;int okay=0;
 if(!out)goto done;memset(out,0,sizeof(*out));
 if(!gl||!r||!gl->program_i||!gl->active_uniform||!gl->uniform_location||!gl->uniform_f)goto done;
 const CvMeshGl *g=&gl->mesh;CvMeshSnapshot before={0},after={0};
 if(!CvMeshDescribe(g,r,&before)){reason=before.reason;goto done;}
 reason=CV_MESH_STATE;if(g->enabled(GL_DEBUG_OUTPUT)||g->enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS))goto done;
 result.vao=before.vao;result.ebo=before.ebo;result.position=before.position;result.index_type=r->type;result.first=r->first;result.offset=r->offset;
 reason=CV_MESH_LAYOUT;if(!transform(gl,r->program,result.object_to_world))goto done;
 unsigned width=r->type==GL_UNSIGNED_BYTE?1:r->type==GL_UNSIGNED_SHORT?2:r->type==GL_UNSIGNED_INT?4:0;
 for(unsigned i=0;i<CV_POSE_POINTS;i++){
  uint64_t ordinal=(uint64_t)(r->count-1)*i/(CV_POSE_POINTS-1),index=0;
  reason=CV_MESH_BOUNDS;
  if(r->type){uint32_t value=0;if(!width||ordinal>(UINT64_MAX-r->offset)/width)goto done;
   reason=CV_MESH_BUFFER;if(!read_twice(g,before.ebo,r->offset+ordinal*width,width,&value))goto done;index=value;
  }else{if(r->first<0)goto done;index=(uint64_t)(uint32_t)r->first+ordinal;if(index>UINT32_MAX)goto done;}
  result.indices[i]=(uint32_t)index;uint64_t relative=index*before.position.stride+before.position.relative;
  reason=CV_MESH_BOUNDS;if(before.position.offset>UINT64_MAX-relative)goto done;
  reason=CV_MESH_BUFFER;if(!read_twice(g,before.position.buffer,before.position.offset+relative,12,result.points[i]))goto done;
  reason=CV_MESH_VALUES;for(unsigned j=0;j<3;j++)if(!isfinite(result.points[i][j])||fabsf(result.points[i][j])>1000000)goto done;
 }
 reason=CV_MESH_OWNER;if(!CvMeshDescribe(g,r,&after)||memcmp(&before.position,&after.position,sizeof(before.position))||before.vao!=after.vao||before.ebo!=after.ebo)goto done;
 float after_transform[16];if(!transform(gl,r->program,after_transform)||memcmp(after_transform,result.object_to_world,64)||!r->validate(r->owner))goto done;
 result.valid=1;result.reason=0;result.samples=CV_POSE_POINTS;*out=result;okay=1;
done:if(out&&!okay){memset(out,0,sizeof(*out));out->reason=reason;}SetLastError(error);return okay;
}
