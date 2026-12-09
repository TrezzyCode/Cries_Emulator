#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "program_audit.h"
#include "training_policy.h"
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
#include "knife_preview_channel.h"
#include "knife_signature.h"
#endif
#ifdef CV_FOREGROUND_BATCH_TRACE
#include "foreground_channel.h"
#endif
#ifdef CV_WEAPON_MESH_CAPTURE
#include "mesh_channel.h"
#endif
enum {CAPACITY=256,PAYLOAD=65536,STRIDE=128+PAYLOAD};
static HANDLE mapping;static unsigned char *buffer;static uint64_t serial;
static HANDLE catalog_mapping;static const unsigned char *catalog_buffer;static LONG catalog_revision;static uint64_t last_catalog_check;
static struct {uint64_t context,generation,link;unsigned seen;} observed[512];
#ifdef CV_DRAW_CENSUS
#include "draw_census.h"
static CvDrawCensus census;static uint64_t census_published;
#endif
#ifdef CV_OWNED_AUDIT_BENCH
static uint64_t audit_relation_calls;
uint64_t CvAuditOwnedRelationCalls(void){return audit_relation_calls;}
static unsigned audit_relation(const float *a,const float *b,CvCameraRelation *r){audit_relation_calls++;return CriesViewmodelForegroundRelation(a,b,r);}
#else
#define audit_relation CriesViewmodelForegroundRelation
#endif
void CvProgramAuditInitialize(const wchar_t *channel,uint32_t owner){
#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)
 CvKnifePreviewInitialize(channel,owner);CvKnifeSignatureInitialize(channel,owner);
#endif
#ifdef CV_FOREGROUND_BATCH_TRACE
 CvForegroundChannelInitialize(channel,owner);
#endif
#ifdef CV_WEAPON_MESH_CAPTURE
 CvMeshChannelInitialize(channel,owner);
#endif
#ifdef CV_LOCAL_SKIN_PACKS
 CvLocalSkinInitialize(channel,owner);
#endif
 wchar_t name[160];if(!channel||swprintf(name,160,L"%ls-programs",channel)<=0)return;
 wchar_t policy[160];if(swprintf(policy,160,L"%ls-catalog",channel)>0){catalog_mapping=OpenFileMappingW(FILE_MAP_READ,FALSE,policy);if(catalog_mapping){catalog_buffer=MapViewOfFile(catalog_mapping,FILE_MAP_READ,0,0,8192);if(catalog_buffer){const uint32_t *h=(const uint32_t*)catalog_buffer;if(h[0]!=0x43565043u||h[1]!=2||h[2]!=owner){UnmapViewOfFile((void*)catalog_buffer);catalog_buffer=NULL;}}}}
 mapping=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name);if(!mapping)return;buffer=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,64+(size_t)CAPACITY*STRIDE);if(!buffer)return;
 uint32_t *h=(uint32_t*)buffer;if(h[0]!=0x43565041u||h[1]!=1||h[2]!=owner||h[3]!=CAPACITY||h[4]!=STRIDE){UnmapViewOfFile(buffer);buffer=NULL;return;}
 serial=(uint64_t)InterlockedCompareExchange64((volatile LONG64*)(buffer+24),0,0);
}
static unsigned char *begin(unsigned kind,uint32_t id,uint64_t context,uint32_t flags,uint32_t extra,size_t length){
 if(!buffer||serial==INT64_MAX)return NULL;uint64_t next=serial+1;unsigned char *p=buffer+64+(size_t)((next-1)%CAPACITY)*STRIDE;
 InterlockedExchange64((volatile LONG64*)p,0);memset(p+8,0,120);uint64_t tick=GetTickCount64();memcpy(p+8,&tick,8);memcpy(p+16,&kind,4);memcpy(p+20,&id,4);memcpy(p+24,&context,8);uint32_t pid=GetCurrentProcessId(),n=(uint32_t)length;memcpy(p+32,&pid,4);memcpy(p+36,&n,4);memcpy(p+120,&flags,4);memcpy(p+124,&extra,4);return p;
}
static void finish(unsigned char *p){if(!p)return;serial++;MemoryBarrier();InterlockedExchange64((volatile LONG64*)p,(LONG64)serial);InterlockedExchange64((volatile LONG64*)(buffer+24),(LONG64)serial);}
#ifdef CV_DRAW_CENSUS
uint64_t CvProgramAuditCensusDeadline(void){return buffer?(uint64_t)InterlockedCompareExchange64((volatile LONG64*)(buffer+56),0,0):0;}
#ifdef CV_MATERIAL_SAMPLES
void CvProgramAuditMaterialSample(const CvExecutableIdentity *e,const CvMaterialSample *sample){
 if(!sample)return;unsigned char *p=begin(12,sample->texture,e?e->identity.context_generation:0,sample->type,1,sizeof(*sample));if(!p)return;
 if(e){memcpy(p+40,e->vertex,32);memcpy(p+72,e->fragment,32);}memcpy(p+128,sample,sizeof(*sample));finish(p);
}
#endif
int CvProgramAuditCensusRequested(void){return buffer&&(census.status==CV_CENSUS_ACTIVE||InterlockedCompareExchange64((volatile LONG64*)(buffer+56),0,0)!=0);}
static void census_emit(void){
 unsigned char *p=begin(11,census.entries,0,census.status,1,80+(size_t)census.entries*sizeof(CvCensusEntry));if(!p)return;
 uint32_t header[4]={1,census.status,CV_CENSUS_CAPACITY,census.entries};memcpy(p+128,header,16);
 uint64_t values[8]={census.deadline,census.started,census.last,census.ended,census.total,census.unattributed,census.overflow,census.saturated};memcpy(p+144,values,64);
 size_t offset=208;for(unsigned i=0;i<CV_CENSUS_CAPACITY;i++)if(census.table[i].used){memcpy(p+offset,&census.table[i],sizeof(CvCensusEntry));offset+=sizeof(CvCensusEntry);}finish(p);
}
void CvProgramAuditCensusDraw(const CvExecutableIdentity *e,unsigned role,unsigned mode,int count,int indexed){
 /* Disabled: one local shared-memory read, no clock, GL, file or allocation.
    The producer's existing metadata gate owns all state in this module. */
 if(!buffer)return;uint64_t deadline=(uint64_t)InterlockedCompareExchange64((volatile LONG64*)(buffer+56),0,0);
 if(!deadline&&census.status!=CV_CENSUS_ACTIVE)return;
 uint64_t now=GetTickCount64();
 if(deadline!=census.deadline){
  if(census.status==CV_CENSUS_ACTIVE){CvCensusCancel(&census,now);census_emit();}
  if(!deadline||!CvCensusArm(&census,now,deadline))return;census_published=now;
 }
 unsigned previous=census.status;CvCensusKey key={0};
 if(e&&!e->identity.pending_delete){key=(CvCensusKey){e->identity.share_group,e->identity.context_generation,e->identity.program_generation,e->identity.link_generation,e->identity.program,mode,(uint32_t)indexed,role};}
 CvCensusRecord(&census,now,e?&key:NULL,e?e->vertex:NULL,e?e->fragment:NULL,count);
 if(previous!=census.status||now-census_published>=1000){census_emit();census_published=now;}
}
#endif
void CvProgramCatalogRefresh(CvObserver *observer){
 uint64_t now=GetTickCount64();if(!catalog_buffer||now-last_catalog_check<100)return;last_catalog_check=now;LONG before=*(const volatile LONG*)(catalog_buffer+12);if(before<=0||(before&1)||before==catalog_revision)return;
 MemoryBarrier();uint32_t count;memcpy(&count,catalog_buffer+16,4);if(count>62)return;CvObservedCatalog entries[62];memset(entries,0,sizeof(entries));
 for(unsigned i=0;i<count;i++){const unsigned char *p=catalog_buffer+32+i*72;memcpy(entries[i].vertex,p,32);memcpy(entries[i].fragment,p+32,32);memcpy(&entries[i].role,p+64,4);uint32_t reserved;memcpy(&reserved,p+68,4);if(reserved)return;entries[i].matrix_name="hlslcc_mtx4x4unity_MatrixVP";}
 MemoryBarrier();if(before!=*(const volatile LONG*)(catalog_buffer+12))return;
 int okay=CvTrainingReplaceVariants(observer,entries,count);catalog_revision=before;finish(begin(5,count,0,(uint32_t)before,(uint32_t)okay,0));
}
void CvProgramAuditSource(uint32_t shader,uint64_t context,const void *source,size_t length){
 if(!source||!length)return;unsigned char *p=begin(1,shader,context,length>PAYLOAD?1u:0u,0,length>PAYLOAD?0:length);if(!p)return;
 if(!CvObserverHash(source,length,p+40)){InterlockedExchange64((volatile LONG64*)(buffer+32),1);return;}if(length<=PAYLOAD)memcpy(p+128,source,length);finish(p);
}
void CvProgramAuditLink(uint32_t program,const CvExecutableIdentity *identity,int success){unsigned char *p=begin(2,program,identity?identity->identity.context_generation:0,identity?1u:0u,(uint32_t)success,0);if(!p)return;if(identity){memcpy(p+40,identity->vertex,32);memcpy(p+72,identity->fragment,32);}finish(p);}
void CvProgramAuditBinary(uint32_t program){finish(begin(3,program,0,0,0,0));}
uint64_t CvProgramAuditTextureDeadline(void){return buffer?(uint64_t)InterlockedCompareExchange64((volatile LONG64*)(buffer+40),0,0):0;}
uint64_t CvProgramAuditTrimDeadline(void){return buffer?(uint64_t)InterlockedCompareExchange64((volatile LONG64*)(buffer+48),0,0):0;}
void CvProgramAuditTrim(const CvRenderTrim *s){if(!s)return;_Static_assert(sizeof(CvTrimCopyInfo)==40,"Trim destination wire");_Static_assert(sizeof(CvTrimFramebufferInfo)==32,"Trim framebuffer wire");_Static_assert(sizeof(CvTrimAttachmentInfo)==48,"Trim attachment wire");unsigned char *p=begin(9,s->texture,s->executable.identity.context_generation,s->valid,s->unsafe,264);if(!p)return;memcpy(p+40,s->executable.vertex,32);memcpy(p+72,s->executable.fragment,32);memcpy(p+128,s,64);memcpy(p+192,&s->copy,40);memcpy(p+232,&s->parameters,40);memcpy(p+272,&s->framebuffer,32);memcpy(p+304,&s->attachment,48);memcpy(p+352,&s->upload,40);finish(p);}
void CvProgramAuditTrimInvalidated(const char *name){size_t n=name?strnlen(name,96):0;if(!n||n>=96)return;unsigned char *p=begin(10,0,0,0,0,n);if(!p)return;memcpy(p+128,name,n);finish(p);}
#ifdef CV_LOCAL_MATERIAL_PREVIEW
void CvProgramAuditLocalMaterial(const uint64_t counts[6],const uint32_t state[4]){unsigned char *p=begin(13,state[0],0,state[2],1,64);if(p){memcpy(p+128,counts,48);memcpy(p+176,state,16);finish(p);}}
#ifdef CV_LOCAL_SKIN_PACKS
void CvProgramAuditLocalSkin(const CvLocalSkinPixels *s,uint32_t texture,uint32_t reason){CvLocalSkinPixels empty={0};if(!s)s=&empty;unsigned char *p=begin(14,texture,0,reason,1,104);if(!p)return;uint32_t head[4]={1,reason,s->width,s->height};memcpy(p+128,head,16);memcpy(p+144,&s->revision,8);memcpy(p+152,&s->deadline,8);memcpy(p+160,&s->bytes,4);memcpy(p+164,&s->target,4);memcpy(p+168,s->digest,32);memcpy(p+200,s->pack,32);finish(p);}
#endif
#endif
int CvProgramAuditTextureRequested(void){
 uint64_t deadline=CvProgramAuditTextureDeadline();if(!deadline)return 0;uint64_t now=GetTickCount64();return now<deadline&&deadline-now<=15000;
}
void CvProgramAuditTexture(const CvExecutableIdentity *e,const CvTexturePreview *t){
 if(!e||!t||t->schema!=1||t->reason||!t->bytes||t->bytes>CV_TEXTURE_PREVIEW_BYTES||t->bytes!=t->preview_width*t->preview_height*4)return;
 unsigned char *p=begin(8,t->texture,e->identity.context_generation,0,0,96+t->bytes);if(!p)return;
 memcpy(p+40,e->vertex,32);memcpy(p+72,e->fragment,32);memcpy(p+128,t,96+t->bytes);finish(p);
}
void CvProgramAuditCache(CvResetCache *cache){
 static uint64_t last;uint64_t now=GetTickCount64();if(now-last<1000)return;last=now;
 CvResetCacheStats s;if(!CvResetCacheGetStats(cache,&s,sizeof(s)))return;unsigned char *p=begin(6,s.capacity,0,s.active,(uint32_t)(s.evictions>UINT32_MAX?UINT32_MAX:s.evictions),0);if(!p)return;
 double blocked_count=s.blocked,throttled_count=(double)s.throttled;memcpy(p+104,&blocked_count,8);memcpy(p+112,&throttled_count,8);finish(p);
}
void CvProgramAuditResetPacket(const CvResetPacket *packet,int hit,int can_learn){
 static uint64_t last;uint64_t now=GetTickCount64();if(!packet||hit||now-last<500)return;last=now;
 unsigned char *p=begin(7,(uint32_t)packet->state[CR_PROGRAM],packet->id[CR_CONTEXT_GENERATION],(uint32_t)hit,(uint32_t)can_learn,sizeof(*packet));if(!p)return;memcpy(p+128,packet,sizeof(*packet));finish(p);
}
void CvProgramAuditDraw(const CvProgramDiagnostic *d){
 if(!buffer||!d)return;unsigned category=1;
 if(d->flags&8)category|=2;if(d->depth_write==0)category|=8;if(d->depth_function!=0x201&&d->depth_function!=0x203)category|=16;
 unsigned *seen=NULL;for(unsigned i=0;i<512;i++){if(observed[i].context==d->executable.identity.context_generation&&observed[i].generation==d->executable.identity.program_generation){if(observed[i].link!=d->executable.identity.link_generation){observed[i].link=d->executable.identity.link_generation;observed[i].seen=0;}seen=&observed[i].seen;break;}if(!observed[i].generation){observed[i].context=d->executable.identity.context_generation;observed[i].generation=d->executable.identity.program_generation;observed[i].link=d->executable.identity.link_generation;seen=&observed[i].seen;break;}}
 if(!seen)return;
 unsigned normal_flags=4|8|16|32|64;int may_qualify=(d->flags&normal_flags)==normal_flags;
 /* Diagnostic sampling is once per observed category, not once per draw.
    If no new raw category is possible, only an unseen normal-camera category
    can add a record. Identical scene/candidate matrices cannot have either
    required distinct foreground focal ratio (even if both are invalid).
    This skips ONLY redundant diagnostic math, never draw or camera validation. */
 if((*seen&category)==category&&((*seen&4)||!may_qualify||!memcmp(d->facts.scene_vp,d->facts.candidate_vp,64)))return;
 CvCameraRelation relation={NAN,NAN,NAN,NAN};unsigned reason=99;
 if((d->flags&(4|64))==(4|64))reason=audit_relation(d->facts.scene_vp,d->facts.candidate_vp,&relation);
 if(!reason&&may_qualify)category|=4;
 if((*seen&category)==category)return;*seen|=category;
 unsigned char *p=begin(4,d->executable.identity.program,d->executable.identity.context_generation,d->flags,reason,184);if(!p)return;memcpy(p+40,d->executable.vertex,32);memcpy(p+72,d->executable.fragment,32);memcpy(p+104,&relation.ratio_x,8);memcpy(p+112,&relation.ratio_y,8);memcpy(p+128,&d->facts.current_framebuffer,4);memcpy(p+132,d->facts.current_viewport,16);memcpy(p+148,&d->raw_known,4);memcpy(p+152,&d->depth_test,4);memcpy(p+156,&d->depth_function,4);memcpy(p+160,&d->depth_write,4);memcpy(p+164,d->color,16);memcpy(p+180,&d->scissor,4);memcpy(p+184,d->facts.scene_vp,64);memcpy(p+248,d->facts.candidate_vp,64);finish(p);
}
