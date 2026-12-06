#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "reset_packet.h"
_Static_assert(CR_STATE_COUNT==64,"fixed reset state packet layout");
_Static_assert(sizeof(CvResetPacket)==600,"reset packet has no indeterminate padding");
static const unsigned char vertex_hash[32]={0x7d,0xb9,0x27,0x4c,0x08,0x11,0xa2,0x23,0x1c,0xd7,0x4c,0x12,0xdb,0x2c,0xc5,0xad,0xf7,0x43,0x0d,0xa6,0xcf,0xe8,0x3f,0xfc,0x7c,0x58,0x12,0xbb,0x2d,0x78,0x79,0x7b};
static const unsigned char fragment_hash[32]={0x92,0x72,0xd7,0x53,0xd1,0x1a,0xdb,0x72,0xcb,0xe6,0x75,0xc5,0x50,0x33,0xfd,0xcd,0x61,0x40,0x48,0x53,0xf2,0x9d,0x64,0x40,0x59,0x55,0xdf,0x88,0x92,0x5e,0x1b,0x76};
int CvResetSourceSupported(const CvExecutableIdentity *e){return e&&!memcmp(e->vertex,vertex_hash,32)&&!memcmp(e->fragment,fragment_hash,32);}
static int eligible(const CvResetPacket *p,uint32_t *reason){
 *reason=CR_BAD_ARGUMENT;if(!p||p->abi!=1||p->bytes!=sizeof(*p)||p->reserved)return 0;
 for(unsigned i=0;i<=CR_LINK_GENERATION;i++)if(!p->id[i])return 0;
 if(!p->id[CR_DRAWABLE]||!p->id[CR_BINDING_GENERATION])return 0;
 *reason=CR_BAD_SOURCE;if(memcmp(p->vertex,vertex_hash,32)||memcmp(p->fragment,fragment_hash,32))return 0;
 const int32_t *s=p->state;*reason=CR_BAD_RASTER;
 if(s[CR_PROGRAM]<=0||s[CR_VBO]<=0||s[CR_EBO]<=0||s[CR_VAO]<0||s[CR_VW]<1||s[CR_VH]<1||s[CR_DRAW_FBO]||s[CR_READ_FBO]||
    s[CR_DEPTH_TEST]!=1||s[CR_DEPTH_FUNC]!=0x207||s[CR_DEPTH_WRITE]!=1||s[CR_DEPTH_BITS]<16||s[CR_DEPTH_BITS]>32||
    s[CR_CONDITIONAL_INACTIVE]!=1||s[CR_POLYGON_FRONT]!=0x1b02||s[CR_POLYGON_BACK]!=0x1b02||
    s[CR_CLIP_ORIGIN]!=0x8ca1||s[CR_CLIP_DEPTH]!=0x935e||(s[CR_PROFILE]!=1&&s[CR_PROFILE]!=2)||s[CR_MAJOR]<4||(s[CR_MAJOR]==4&&s[CR_MINOR]<5))return 0;
 const unsigned zeros[]={CR_COLOR_R,CR_COLOR_G,CR_COLOR_B,CR_COLOR_A,CR_CULL,CR_DISCARD,CR_DEPTH_CLAMP,CR_DEPTH_BOUNDS,CR_ALPHA_TEST,CR_STIPPLE,CR_RESTART,CR_FIXED_RESTART,CR_SAMPLE_BUFFERS,CR_ALPHA_COVERAGE,CR_SAMPLE_COVERAGE,CR_SAMPLE_MASK,CR_SAMPLE_SHADING,CR_POLYGON_OFFSET,CR_CLIP_MASK,CR_VERTEX_MAPPED,CR_INDEX_MAPPED};
 for(unsigned i=0;i<sizeof(zeros)/sizeof(*zeros);i++)if(s[zeros[i]])return 0;
 if(s[CR_STENCIL]!=0&&s[CR_STENCIL]!=1)return 0;
 if(s[CR_STENCIL]&&(s[CR_STENCIL_FRONT]!=0x207||s[CR_STENCIL_BACK]!=0x207))return 0;
 if(s[CR_SCISSOR]!=0&&s[CR_SCISSOR]!=1)return 0;
 if(s[CR_SCISSOR]&&(s[CR_SW]<0||s[CR_SH]<0||s[CR_SX]>s[CR_VX]||s[CR_SY]>s[CR_VY]||
    (int64_t)s[CR_SX]+s[CR_SW]<(int64_t)s[CR_VX]+s[CR_VW]||(int64_t)s[CR_SY]+s[CR_SH]<(int64_t)s[CR_VY]+s[CR_VH]))return 0;
 *reason=CR_BAD_GEOMETRY;
 if(s[CR_MODE]!=4||s[CR_COUNT]!=6||s[CR_TYPE]!=0x1403||s[CR_ATTRIBUTE]<0||s[CR_ATTRIBUTE_ENABLED]!=1||
    s[CR_ATTRIBUTE_SIZE]!=3||s[CR_ATTRIBUTE_TYPE]!=0x1406||s[CR_ATTRIBUTE_NORMALIZED]||s[CR_ATTRIBUTE_INTEGER]||
    s[CR_ATTRIBUTE_DIVISOR]||s[CR_RELATIVE_OFFSET]||s[CR_BINDING]!=s[CR_ATTRIBUTE]||s[CR_STRIDE]<12||s[CR_STRIDE]>1024||
    p->id[CR_INDEX_OFFSET]||p->id[CR_POSITION_OFFSET])return 0;
 static const uint16_t indices[]={0,1,2,0,2,3};static const float positions[]={0,0,-100,0,1,-100,1,1,-100,1,0,-100};
 if(memcmp(p->indices,indices,sizeof(indices))||memcmp(p->positions,positions,sizeof(positions)))return 0;
 *reason=CR_BAD_MATRIX;
 for(unsigned i=0;i<34;i++)if(!isfinite(p->matrices[i]))return 0;
 for(unsigned i=0;i<16;i++)if(p->matrices[i]!=(i%5==0?1.f:0.f))return 0;
 const float *v=p->matrices+16;
 for(unsigned i=0;i<16;i++)if(i!=10&&i!=14&&v[i]!=(i==0||i==5?2.f:i==12||i==13?-1.f:i==15?1.f:0.f))return 0;
 if(p->matrices[32]!=0||p->matrices[33]!=1)return 0;
 volatile float product=v[10]*-100.f;float separate=product+v[14];float fused=(float)((double)v[10]*-100.+v[14]);
 /* Merely a candidate; hardware contraction/depth quantization still needs an
    actual per-packet/context calibration. Never assert exact GPU depth here. */
 if(separate!=1.f||fused<nextafterf(1.f,0.f)||fused>1.f)return 0;
 *reason=0;return 1;
}
int CvResetPacketEligible(const CvResetPacket *p,uint32_t *reason){uint32_t ignored;return eligible(p,reason?reason:&ignored);}
typedef struct {int active;CvResetPacket packet;volatile LONG64 used;} CacheEntry;
struct CvResetCache {SRWLOCK gate;CacheEntry entries[CR_CACHE_CAPACITY];uint64_t blocked[16][2],last_replacement,evictions;volatile LONG64 throttled,touches;int lost;};
#ifdef CV_RESET_CACHE_TEST_CLOCK
extern uint64_t CvResetCacheTestNow(void);
#define cache_now() CvResetCacheTestNow()
#else
#define cache_now() GetTickCount64()
#endif
static int replacement_ready(CvResetCache *c,uint64_t now){return !c->last_replacement||(now>=c->last_replacement&&now-c->last_replacement>=CR_CACHE_REPLACEMENT_MS);}
/* Every caller first validates and freshly reads the full scoped packet.
   Buffer/VAO names do not change these exact validated vertex/index bytes;
   disabled scissor/stencil functions cannot affect coverage. Keep all actual
   shader/link/context/binding identities, active state, matrices and geometry. */
static int same_proof(const CvResetPacket *a,const CvResetPacket *b){
 CvResetPacket x=*a,y=*b;
 const unsigned names[]={CR_VBO,CR_EBO,CR_VAO};for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++)x.state[names[i]]=y.state[names[i]]=0;
 if(!x.state[CR_SCISSOR]&&!y.state[CR_SCISSOR])for(unsigned i=CR_SX;i<=CR_SH;i++)x.state[i]=y.state[i]=0;
 if(!x.state[CR_STENCIL]&&!y.state[CR_STENCIL])x.state[CR_STENCIL_FRONT]=x.state[CR_STENCIL_BACK]=y.state[CR_STENCIL_FRONT]=y.state[CR_STENCIL_BACK]=0;
 return !memcmp(&x,&y,sizeof(x));
}
static int blocked(CvResetCache *c,const CvResetPacket *p){if(c->lost)return 1;for(unsigned i=0;i<16;i++)if(c->blocked[i][0]==p->id[CR_CONTEXT]&&c->blocked[i][1]==p->id[CR_CONTEXT_GENERATION])return 1;return 0;}
static void block(CvResetCache *c,const CvResetPacket *p){
 AcquireSRWLockExclusive(&c->gate);unsigned empty=16;
 for(unsigned i=0;i<16;i++){
  if(c->blocked[i][0]==p->id[CR_CONTEXT]&&c->blocked[i][1]==p->id[CR_CONTEXT_GENERATION])goto done;
  if(!c->blocked[i][0]&&empty==16)empty=i;
 }
 if(empty<16){c->blocked[empty][0]=p->id[CR_CONTEXT];c->blocked[empty][1]=p->id[CR_CONTEXT_GENERATION];}else c->lost=1;
done:
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++)if(c->entries[i].active&&c->entries[i].packet.id[CR_CONTEXT]==p->id[CR_CONTEXT]&&c->entries[i].packet.id[CR_CONTEXT_GENERATION]==p->id[CR_CONTEXT_GENERATION])memset(&c->entries[i],0,sizeof(CacheEntry));
 ReleaseSRWLockExclusive(&c->gate);
}
CvResetCache *CvResetCacheCreate(void){CvResetCache *c=calloc(1,sizeof(*c));if(c)InitializeSRWLock(&c->gate);return c;}
void CvResetCacheDestroy(CvResetCache *c){free(c);}
int CvResetCacheHit(CvResetCache *c,const CvResetPacket *p){
 uint32_t why;if(!c||!eligible(p,&why))return 0;int hit=0;AcquireSRWLockShared(&c->gate);
 if(blocked(c,p))goto done;
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++)if(c->entries[i].active&&same_proof(&c->entries[i].packet,p)){InterlockedExchange64(&c->entries[i].used,InterlockedIncrement64(&c->touches));hit=1;break;}
done:
 ReleaseSRWLockShared(&c->gate);return hit;
}
int CvResetCacheCanLearn(CvResetCache *c,const CvResetPacket *p){
 uint32_t why;if(!c||!eligible(p,&why))return 0;int okay=0;AcquireSRWLockShared(&c->gate);
 if(blocked(c,p))goto done;
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++){if(c->entries[i].active&&same_proof(&c->entries[i].packet,p)){okay=0;goto done;}if(!c->entries[i].active)okay=1;}
 if(!okay){okay=replacement_ready(c,cache_now());if(!okay)InterlockedIncrement64(&c->throttled);}
done:ReleaseSRWLockShared(&c->gate);return okay;
}
int CvResetCacheLearn(CvResetCache *c,const CvResetPacket *p,const float *depth,size_t count){
 uint32_t why;if(!c||!eligible(p,&why))return 0;
 uint64_t pixels=(uint64_t)p->state[CR_VW]*(uint64_t)p->state[CR_VH];if(!depth||pixels!=count||count>16u*1024u*1024u){block(c,p);return 0;}
 for(size_t i=0;i<count;i++)if(depth[i]!=1.f){block(c,p);return 0;}
 AcquireSRWLockExclusive(&c->gate);CacheEntry *empty=NULL,*oldest=NULL;int okay=0;uint64_t now=cache_now(),oldest_tick=UINT64_MAX;
 if(blocked(c,p))goto done;
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++){CacheEntry *e=&c->entries[i];if(e->active&&same_proof(&e->packet,p)){okay=1;goto done;}if(!e->active&&!empty)empty=e;if(e->active){uint64_t used=(uint64_t)InterlockedCompareExchange64(&e->used,0,0);if(used<oldest_tick){oldest_tick=used;oldest=e;}}}
 if(!empty&&oldest&&replacement_ready(c,now)){empty=oldest;c->last_replacement=now?now:1;c->evictions++;}
 if(empty){empty->packet=*p;InterlockedExchange64(&empty->used,InterlockedIncrement64(&c->touches));empty->active=1;okay=1;}
done:ReleaseSRWLockExclusive(&c->gate);return okay;
}
unsigned CvResetCacheRetireContext(CvResetCache *c,uint64_t context,uint64_t generation){
 if(!c||!context||!generation)return 0;unsigned removed=0;AcquireSRWLockExclusive(&c->gate);
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++)if(c->entries[i].active&&c->entries[i].packet.id[CR_CONTEXT]==context&&c->entries[i].packet.id[CR_CONTEXT_GENERATION]==generation){memset(&c->entries[i],0,sizeof(CacheEntry));removed++;}
 for(unsigned i=0;i<16;i++)if(c->blocked[i][0]==context&&c->blocked[i][1]==generation)memset(c->blocked[i],0,sizeof(c->blocked[i]));
 ReleaseSRWLockExclusive(&c->gate);return removed;
}
unsigned CvResetCacheRetireBinding(CvResetCache *c,uint64_t context,uint64_t generation,uint64_t keep){
 if(!c||!context||!generation||!keep)return 0;unsigned removed=0;AcquireSRWLockExclusive(&c->gate);
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++){CacheEntry *e=&c->entries[i];if(e->active&&e->packet.id[CR_CONTEXT]==context&&e->packet.id[CR_CONTEXT_GENERATION]==generation&&e->packet.id[CR_BINDING_GENERATION]!=keep){memset(e,0,sizeof(*e));removed++;}}
 ReleaseSRWLockExclusive(&c->gate);return removed;
}
int CvResetCacheGetStats(CvResetCache *c,CvResetCacheStats *s,size_t bytes){
 if(!c||!s||bytes!=sizeof(*s))return 0;memset(s,0,sizeof(*s));AcquireSRWLockShared(&c->gate);s->capacity=CR_CACHE_CAPACITY;
 for(unsigned i=0;i<CR_CACHE_CAPACITY;i++)if(c->entries[i].active)s->active++;for(unsigned i=0;i<16;i++)if(c->blocked[i][0])s->blocked++;if(c->lost)s->blocked=UINT32_MAX;
 s->evictions=c->evictions;s->throttled=(uint64_t)InterlockedCompareExchange64(&c->throttled,0,0);ReleaseSRWLockShared(&c->gate);return 1;
}
