#define WIN32_LEAN_AND_MEAN
#include "knife_signature.h"
#include <windows.h>
#include <string.h>
/* Layout (little endian):
   0 magic 4 version 8 owner 12 bytes 16 sequence 20 stage
   24 vertex_count 28 index_count 32 vertex_bytes 36 index_bytes
   40..55 payload prefix 64..79 vertex shader prefix 80..95 fragment shader prefix
   56 record count 60 reserved
   The producer only ever writes; the controller owns the mapping and decides
   whether any of it is persisted. */
static HANDLE mapping;
static unsigned char *view;
static uint32_t actor,records;static unsigned char last_vertex[16],last_fragment[16];static uint32_t last_stage,last_fields[4];
static uint32_t u32(unsigned at){uint32_t n;memcpy(&n,view+at,4);return n;}
static void p32(unsigned at,uint32_t n){memcpy(view+at,&n,4);}
void CvKnifeSignatureInitialize(const wchar_t *channel,uint32_t owner){
 if(mapping||!channel||!owner)return;wchar_t full[160];if(swprintf(full,160,L"%ls-signature",channel)<=0)return;
 mapping=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,full);if(!mapping)return;
 view=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,CV_KNIFE_SIGNATURE_BYTES);if(!view){CloseHandle(mapping);mapping=NULL;return;}
 if(u32(0)!=CV_KNIFE_SIGNATURE_MAGIC||u32(4)!=1||u32(8)!=owner||u32(12)!=CV_KNIFE_SIGNATURE_BYTES){UnmapViewOfFile(view);view=NULL;CloseHandle(mapping);mapping=NULL;return;}
 actor=owner;
}
void CvKnifeSignatureRecord(unsigned stage,unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes,const void *payload,const void *vertex_shader,const void *fragment_shader){
 if(!view||!stage)return;
 if(!payload&&!vertex_shader&&!fragment_shader)return;
 if(records==UINT32_MAX)return;
 if(stage==last_stage&&last_fields[0]==vertex_count&&last_fields[1]==index_count&&last_fields[2]==vertex_bytes&&last_fields[3]==index_bytes
   &&(!vertex_shader||!memcmp(vertex_shader,last_vertex,16))&&(!fragment_shader||!memcmp(fragment_shader,last_fragment,16)))return;
 last_fields[0]=vertex_count;last_fields[1]=index_count;last_fields[2]=vertex_bytes;last_fields[3]=index_bytes;
 uint32_t sequence=u32(16);if(sequence>UINT32_MAX-2)return;
 if(vertex_shader)memcpy(last_vertex,vertex_shader,16);else memset(last_vertex,0,16);
 if(fragment_shader)memcpy(last_fragment,fragment_shader,16);else memset(last_fragment,0,16);
 last_stage=stage;
 p32(16,sequence+1);MemoryBarrier();
 p32(24,vertex_count);p32(28,index_count);p32(32,vertex_bytes);p32(36,index_bytes);
 if(payload)memcpy(view+40,payload,16);else memset(view+40,0,16);
 if(vertex_shader)memcpy(view+64,vertex_shader,16);else memset(view+64,0,16);
 if(fragment_shader)memcpy(view+80,fragment_shader,16);else memset(view+80,0,16);
 p32(20,stage);p32(56,++records);MemoryBarrier();
 p32(16,sequence+2);
}
void CvKnifeSignatureShape(unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes,const void *payload){
 if(!view||!payload||!vertex_count||!index_count)return;
 if(records==UINT32_MAX)return;
 uint32_t sequence=u32(16);if(sequence>UINT32_MAX-2)return;
 p32(16,sequence+1);MemoryBarrier();
 p32(20,21);p32(24,vertex_count);p32(28,index_count);p32(32,vertex_bytes);p32(36,index_bytes);
 memcpy(view+40,payload,32);memset(view+72,0,24);
 p32(56,++records);MemoryBarrier();p32(16,sequence+2);
}