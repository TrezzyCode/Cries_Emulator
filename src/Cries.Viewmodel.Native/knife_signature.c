#define WIN32_LEAN_AND_MEAN
#include "knife_signature.h"
#include "knife_preview_channel.h"
#include <windows.h>
#include <string.h>
/* Layout (little endian):
   0 magic 4 version 8 owner 12 bytes 16 sequence 20 stage
   24 vertex_count 28 index_count 32 vertex_bytes 36 index_bytes
   40..55 payload prefix 56 record count 60 reserved
   64..79 vertex shader prefix 80..95 fragment shader prefix
   Stage 21 uses 40..71 for the full 32-byte payload digest.
   The producer only ever writes; the controller owns the mapping and decides
   whether any of it is persisted. */
static HANDLE mapping;
static unsigned char *view;
static uint32_t actor,records;
static unsigned char last_vertex[16],last_fragment[16];
static uint32_t last_stage,last_fields[4];
static unsigned char last_shape[32];
static uint64_t last_attempt;static uint32_t failures;
static wchar_t channel_copy[160];
static uint32_t owner_copy;
static uint32_t u32(unsigned at){uint32_t n;memcpy(&n,view+at,4);return n;}
static void p32(unsigned at,uint32_t n){memcpy(view+at,&n,4);}
static int connect_mapping(void){
 if(view)return 1;
 /* The preview channel connects with the same name and is known good; prefer
    it whenever our own copy looks empty or stale. */
 if(!channel_copy[0]){const wchar_t *proven=CvKnifeChannelName();if(proven){size_t i=0;for(;proven[i]&&i<159;i++)channel_copy[i]=proven[i];channel_copy[i]=0;}}
 if(!channel_copy[0]||!owner_copy)return 0;
 uint64_t now=GetTickCount64();if(failures&&now-last_attempt<1000)return 0;last_attempt=now;
 wchar_t full[200];wcscpy(full,channel_copy);wcscat(full,L"-signature");
 HANDLE handle=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,full);if(!handle){failures++;return 0;}
 unsigned char *base=MapViewOfFile(handle,FILE_MAP_READ|FILE_MAP_WRITE,0,0,CV_KNIFE_SIGNATURE_BYTES);
 if(!base){CloseHandle(handle);return 0;}
 mapping=handle;view=base;
 if(u32(0)!=CV_KNIFE_SIGNATURE_MAGIC||u32(4)!=1||u32(8)!=owner_copy||u32(12)!=CV_KNIFE_SIGNATURE_BYTES){
  UnmapViewOfFile(view);view=NULL;CloseHandle(mapping);mapping=NULL;failures++;return 0;
 }
 actor=owner_copy;failures=0;return 1;
}
int CvKnifeSignatureRequested(void){return connect_mapping()?1:0;}
void CvKnifeSignatureInitialize(const wchar_t *channel,uint32_t owner){
 if(!channel||!owner)return;
 /* Always refresh: a new session reuses the "Local\CriesViewmodel-" prefix with
    a different GUID, so comparing only the first character kept a stale name. */
 {size_t i=0;for(;channel[i]&&i<159;i++)channel_copy[i]=channel[i];channel_copy[i]=0;}
 view=NULL;if(mapping){UnmapViewOfFile(mapping);mapping=NULL;}
 owner_copy=owner;connect_mapping();
}
static int begin_write(uint32_t stage){
 if(!connect_mapping())return 0;
 if(records==UINT32_MAX)return 0;
 uint32_t sequence=u32(16);if(sequence>UINT32_MAX-2)return 0;
 p32(16,sequence+1);MemoryBarrier();p32(20,stage);
 return 1;
}
static void end_write(void){uint32_t sequence=u32(16);p32(56,++records);MemoryBarrier();p32(16,sequence+1);}
void CvKnifeSignatureRecord(unsigned stage,unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes,const void *payload,const void *vertex_shader,const void *fragment_shader){
 if(!stage)return;if(!payload&&!vertex_shader&&!fragment_shader)return;
 if(stage==last_stage&&last_fields[0]==vertex_count&&last_fields[1]==index_count&&last_fields[2]==vertex_bytes&&last_fields[3]==index_bytes
   &&(!vertex_shader||!memcmp(vertex_shader,last_vertex,16))&&(!fragment_shader||!memcmp(fragment_shader,last_fragment,16)))return;
 if(!begin_write(stage))return;
 p32(24,vertex_count);p32(28,index_count);p32(32,vertex_bytes);p32(36,index_bytes);
 if(payload)memcpy(view+40,payload,16);else memset(view+40,0,16);
 if(vertex_shader)memcpy(view+64,vertex_shader,16);else memset(view+64,0,16);
 if(fragment_shader)memcpy(view+80,fragment_shader,16);else memset(view+80,0,16);
 end_write();
 last_fields[0]=vertex_count;last_fields[1]=index_count;last_fields[2]=vertex_bytes;last_fields[3]=index_bytes;
 if(vertex_shader)memcpy(last_vertex,vertex_shader,16);else memset(last_vertex,0,16);
 if(fragment_shader)memcpy(last_fragment,fragment_shader,16);else memset(last_fragment,0,16);
 last_stage=stage;
}
void CvKnifeSignatureShape(unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes,const void *payload){
 if(!payload||!vertex_count||!index_count)return;
 /* One record per distinct shape: writing on every refused frame keeps the
    sequence mid-update, so the reader can never take a stable snapshot. */
 if(last_stage==21&&last_fields[0]==vertex_count&&last_fields[1]==index_count&&last_fields[2]==vertex_bytes&&last_fields[3]==index_bytes
   &&!memcmp(payload,last_shape,32))return;
 if(!begin_write(21))return;
 p32(24,vertex_count);p32(28,index_count);p32(32,vertex_bytes);p32(36,index_bytes);
 memcpy(view+40,payload,32);memset(view+72,0,24);
 end_write();
 last_stage=21;last_fields[0]=vertex_count;last_fields[1]=index_count;last_fields[2]=vertex_bytes;last_fields[3]=index_bytes;
 memcpy(last_shape,payload,32);
}





