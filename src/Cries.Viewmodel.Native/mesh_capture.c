#include "mesh_capture.h"
#include <math.h>
#include <string.h>
static unsigned component_bytes(uint32_t format){switch(format&0xffffu){case GL_FLOAT:case GL_INT:case GL_UNSIGNED_INT:return 4;case GL_HALF_FLOAT:case GL_SHORT:case GL_UNSIGNED_SHORT:return 2;case GL_BYTE:case GL_UNSIGNED_BYTE:return 1;default:return 0;}}
static float component(const unsigned char *p,uint32_t format){
 uint32_t type=format&0xffffu;int normalized=(format&0x10000u)!=0;
 if(type==GL_FLOAT){float f;memcpy(&f,p,4);return f;}
 if(type==GL_HALF_FLOAT){uint16_t h;memcpy(&h,p,2);unsigned exponent=(h>>10)&31,mantissa=h&1023;float value=exponent==31?(mantissa?NAN:INFINITY):exponent?ldexpf(1.0f+(float)mantissa/1024.0f,(int)exponent-15):ldexpf((float)mantissa,-24);return h&0x8000?-value:value;}
 if(type==GL_UNSIGNED_BYTE){uint8_t x=*p;return normalized?(float)x/255.0f:(float)x;}
 if(type==GL_BYTE){int8_t x;memcpy(&x,p,1);return normalized?(x==INT8_MIN?-1.0f:(float)x/127.0f):(float)x;}
 if(type==GL_UNSIGNED_SHORT){uint16_t x;memcpy(&x,p,2);return normalized?(float)x/65535.0f:(float)x;}
 if(type==GL_SHORT){int16_t x;memcpy(&x,p,2);return normalized?(x==INT16_MIN?-1.0f:(float)x/32767.0f):(float)x;}
 if(type==GL_UNSIGNED_INT){uint32_t x;memcpy(&x,p,4);return normalized?(float)((double)x/4294967295.0):(float)x;}
 if(type==GL_INT){int32_t x;memcpy(&x,p,4);return normalized?(x==INT32_MIN?-1.0f:(float)((double)x/2147483647.0)):(float)x;}return NAN;
}
static int attr(const CvMeshGl *g,GLuint index,CvMeshAttribute *a,int uv){
 GLint enabled=-1,integer=-1,wide=-1,size=-1,type=-1,binding=-1,relative=-1,buffer=-1,stride=-1,divisor=-1,normalized=-1;GLint64 offset=-1;
 g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&enabled);g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_INTEGER,&integer);g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_LONG,&wide);
 g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_SIZE,&size);g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_TYPE,&type);g->attribute(index,GL_VERTEX_ATTRIB_BINDING,&binding);g->attribute(index,GL_VERTEX_ATTRIB_RELATIVE_OFFSET,&relative);
 g->attribute(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,&normalized);a->type=(uint32_t)type;a->size=(uint32_t)size;a->binding=(uint32_t)binding;a->relative=(uint32_t)relative;
 if(enabled!=1||integer!=0||wide!=0||(!uv&&type!=GL_FLOAT)||!component_bytes((uint32_t)type)||normalized<0||normalized>1||size<(uv?2:3)||size>4||binding<0||binding>=32||relative<0)return 0;
 g->indexed(GL_VERTEX_BINDING_BUFFER,(GLuint)binding,&buffer);g->indexed(GL_VERTEX_BINDING_STRIDE,(GLuint)binding,&stride);g->indexed(GL_VERTEX_BINDING_DIVISOR,(GLuint)binding,&divisor);g->indexed64(GL_VERTEX_BINDING_OFFSET,(GLuint)binding,&offset);
 if(buffer<1||stride<1||stride>256||divisor!=0||offset<0)return 0;
 *a=(CvMeshAttribute){(uint32_t)buffer,(uint32_t)type|((uint32_t)normalized<<16),(uint32_t)size,(uint32_t)stride,(uint32_t)relative,(uint32_t)binding,(uint64_t)offset};return 1;
}
static int buffer_range(const CvMeshGl *g,GLuint buffer,uint64_t start,uint64_t bytes){
 GLint mapped=-1;GLint64 size=-1;g->buffer_i(buffer,GL_BUFFER_MAPPED,&mapped);g->buffer_i64(buffer,GL_BUFFER_SIZE,&size);
 return mapped==0&&size>0&&start<=(uint64_t)size&&bytes<=(uint64_t)size-start&&start<=INT64_MAX&&bytes<=INT64_MAX;
}
static int attribute_range(const CvMeshAttribute *a,uint32_t first,uint32_t count,uint64_t *start,uint64_t *bytes){
 uint64_t relative=(uint64_t)a->relative+(uint64_t)first*a->stride;
 if(a->offset>UINT64_MAX-relative)return 0;
 *start=a->offset+relative;*bytes=(uint64_t)(count-1)*a->stride+(uint64_t)a->size*component_bytes(a->type);return *bytes<=16u*1024u*1024u;
}
static int verified_read(const CvMeshGl *g,GLuint buffer,uint64_t start,uint64_t bytes,unsigned char *out){
 unsigned char *check=HeapAlloc(GetProcessHeap(),0,(SIZE_T)bytes);if(!check)return 0;
 memset(out,0xa5,(SIZE_T)bytes);memset(check,0x5a,(SIZE_T)bytes);g->read(buffer,(GLintptr)start,(GLsizeiptr)bytes,out);g->read(buffer,(GLintptr)start,(GLsizeiptr)bytes,check);
 int okay=!memcmp(out,check,(SIZE_T)bytes);HeapFree(GetProcessHeap(),0,check);return okay;
}
void CvMeshFree(CvMeshSnapshot *s){if(s&&s->payload){HeapFree(GetProcessHeap(),0,s->payload);s->payload=NULL;}}
int CvMeshDescribe(const CvMeshGl *g,const CvMeshRequest *r,CvMeshSnapshot *s){
 DWORD saved=GetLastError();int okay=0;if(!s||s->payload)goto done;memset(s,0,sizeof(*s));s->reason=CV_MESH_REQUEST;
 if(!g||!r||!g->current||!g->integer||!g->enabled||!g->attribute||!g->indexed||!g->indexed64||!g->buffer_i||!g->buffer_i64||!g->read||!r->validate||!r->context||!r->program||r->mode!=GL_TRIANGLES||!r->count||r->count>196608||r->count%3||r->position<0||r->position>=32||r->uv<0||r->uv>=32||r->position==r->uv)goto done;
 s->reason=CV_MESH_OWNER;if(!r->validate(r->owner)||(uint64_t)(uintptr_t)g->current()!=r->context)goto done;
 s->reason=CV_MESH_STATE;GLint program=-1,vao=-1,feedback=-1,max_attribs=-1,profile=-1;
 g->integer(GL_CURRENT_PROGRAM,&program);g->integer(GL_VERTEX_ARRAY_BINDING,&vao);g->integer(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);g->integer(GL_MAX_VERTEX_ATTRIBS,&max_attribs);
 g->integer(GL_CONTEXT_PROFILE_MASK,&profile);s->state[0]=program;s->state[1]=vao;s->state[2]=feedback;s->state[3]=max_attribs;s->state[4]=profile;s->state[5]=(int32_t)r->legacy_creation;
 /* Compatibility profile's default VAO is valid for current-state getters;
    a core profile's unbound VAO is not. Never create or bind a replacement. */
 int compatible=profile==GL_CONTEXT_COMPATIBILITY_PROFILE_BIT;if(profile==0&&r->legacy_creation==1){GLint flags=-1;g->integer(GL_CONTEXT_FLAGS,&flags);compatible=flags>=0&&(flags&GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT)==0;}
 if(r->legacy_creation>1||program!=(GLint)r->program||vao<0||(vao==0&&!compatible)||feedback!=0||max_attribs<1||r->position>=max_attribs||r->uv>=max_attribs||g->enabled(GL_PRIMITIVE_RESTART)||g->enabled(GL_PRIMITIVE_RESTART_FIXED_INDEX))goto done;
 s->vao=(uint32_t)vao;s->reason=CV_MESH_LAYOUT;
 if(!attr(g,(GLuint)r->position,&s->position,0)||!attr(g,(GLuint)r->uv,&s->uv,1))goto done;
 if(r->type){GLint ebo=-1;g->integer(GL_ELEMENT_ARRAY_BUFFER_BINDING,&ebo);unsigned width=r->type==GL_UNSIGNED_BYTE?1:r->type==GL_UNSIGNED_SHORT?2:r->type==GL_UNSIGNED_INT?4:0;s->reason=CV_MESH_BUFFER;if(!width||ebo<1||r->offset%width)goto done;s->ebo=(uint32_t)ebo;}
 s->reason=CV_MESH_OK;okay=1;
done:SetLastError(saved);return okay;
}
int CvMeshSetContains(const CvMeshSet *set,const CvMeshKey *key){if(!set||!key||set->count>CV_MESH_PARTS)return 1;for(unsigned i=0;i<set->count;i++)if(!memcmp(set->keys+i,key,sizeof(*key)))return 1;return 0;}
int CvMeshSetAdd(CvMeshSet *set,const CvMeshKey *key,uint32_t bytes){if(!set||!key||set->count>=CV_MESH_PARTS||bytes>CV_MESH_CAPACITY||set->bytes>(uint64_t)CV_MESH_PARTS*CV_MESH_CAPACITY-bytes||CvMeshSetContains(set,key))return 0;set->keys[set->count++]=*key;set->bytes+=bytes;return 1;}
int CvMeshRead(const CvMeshGl *g,const CvMeshRequest *r,CvMeshSnapshot *s){
 DWORD saved=GetLastError();int okay=0;unsigned char *indices=NULL,*position=NULL,*uv=NULL;uint32_t lo=UINT32_MAX,hi=0;
 if(!CvMeshDescribe(g,r,s))goto done;
 if(r->type){
  unsigned width=r->type==GL_UNSIGNED_BYTE?1:r->type==GL_UNSIGNED_SHORT?2:r->type==GL_UNSIGNED_INT?4:0;GLint ebo=-1;g->integer(GL_ELEMENT_ARRAY_BUFFER_BINDING,&ebo);
  s->reason=CV_MESH_BUFFER;if(!width||ebo<1||r->offset%width)goto done;s->ebo=(uint32_t)ebo;
  uint64_t bytes=(uint64_t)r->count*width;if(!buffer_range(g,s->ebo,r->offset,bytes))goto done;
  indices=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)bytes);if(!indices)goto done;
  if(!verified_read(g,s->ebo,r->offset,bytes,indices))goto done;
  for(uint32_t i=0;i<r->count;i++){uint32_t n=0;memcpy(&n,indices+(size_t)i*width,width);if(n<lo)lo=n;if(n>hi)hi=n;}
 }else{
  s->reason=CV_MESH_BOUNDS;if(r->first<0||(uint64_t)(uint32_t)r->first+r->count>UINT32_MAX)goto done;lo=(uint32_t)r->first;hi=lo+r->count-1;
 }
 s->reason=CV_MESH_BOUNDS;if(hi<lo||(uint64_t)hi-lo+1>65536)goto done;
 s->source_first=lo;s->vertex_count=hi-lo+1;s->index_count=r->count;s->vertex_bytes=s->vertex_count*20;s->index_bytes=s->index_count*4;
 if((uint64_t)s->vertex_bytes+s->index_bytes>CV_MESH_CAPACITY)goto done;
 uint64_t start[2],bytes[2];CvMeshAttribute *a[2]={&s->position,&s->uv};
 for(unsigned i=0;i<2;i++)if(!attribute_range(a[i],lo,s->vertex_count,&start[i],&bytes[i])||!buffer_range(g,a[i]->buffer,start[i],bytes[i]))goto done;
 position=HeapAlloc(GetProcessHeap(),0,(SIZE_T)bytes[0]);uv=HeapAlloc(GetProcessHeap(),0,(SIZE_T)bytes[1]);s->payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,s->vertex_bytes+s->index_bytes);
 if(!position||!uv||!s->payload)goto done;
 memset(position,0xff,(SIZE_T)bytes[0]);memset(uv,0xff,(SIZE_T)bytes[1]);
 s->reason=CV_MESH_BUFFER;if(!verified_read(g,s->position.buffer,start[0],bytes[0],position)||!verified_read(g,s->uv.buffer,start[1],bytes[1],uv))goto done;
 s->reason=CV_MESH_VALUES;
 for(uint32_t i=0;i<s->vertex_count;i++){
  float vertex[5];memcpy(vertex,position+(size_t)i*s->position.stride,12);for(unsigned j=0;j<2;j++)vertex[3+j]=component(uv+(size_t)i*s->uv.stride+j*component_bytes(s->uv.type),s->uv.type);
  for(unsigned j=0;j<5;j++)if(!isfinite(vertex[j])||fabsf(vertex[j])>(j<3?1000000.0f:16.0f))goto done;
  memcpy(s->payload+(size_t)i*20,vertex,20);
 }
 for(uint32_t i=0;i<s->index_count;i++){uint32_t n=i;if(indices){unsigned width=r->type==GL_UNSIGNED_BYTE?1:r->type==GL_UNSIGNED_SHORT?2:4;n=0;memcpy(&n,indices+(size_t)i*width,width);n-=lo;}memcpy(s->payload+s->vertex_bytes+(size_t)i*4,&n,4);}
 s->reason=CV_MESH_OWNER;GLint program=-1,vao=-1;g->integer(GL_CURRENT_PROGRAM,&program);g->integer(GL_VERTEX_ARRAY_BINDING,&vao);
 CvMeshAttribute after[2];
 if(!r->validate(r->owner)||(uint64_t)(uintptr_t)g->current()!=r->context||program!=(GLint)r->program||vao!=(GLint)s->vao||!attr(g,(GLuint)r->position,&after[0],0)||!attr(g,(GLuint)r->uv,&after[1],1)||memcmp(after,&s->position,sizeof(CvMeshAttribute))||memcmp(after+1,&s->uv,sizeof(CvMeshAttribute)))goto done;
 if(r->type){GLint ebo=-1;g->integer(GL_ELEMENT_ARRAY_BUFFER_BINDING,&ebo);if(ebo!=(GLint)s->ebo)goto done;}
 s->reason=CV_MESH_OK;okay=1;
done:if(indices)HeapFree(GetProcessHeap(),0,indices);if(position)HeapFree(GetProcessHeap(),0,position);if(uv)HeapFree(GetProcessHeap(),0,uv);if(!okay)CvMeshFree(s);SetLastError(saved);return okay;
}
