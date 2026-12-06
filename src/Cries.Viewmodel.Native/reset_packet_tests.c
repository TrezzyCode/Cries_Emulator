#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reset_packet.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
#ifdef CV_RESET_CACHE_TEST_CLOCK
static uint64_t test_now=10000;uint64_t CvResetCacheTestNow(void){return test_now;}
static void advance(unsigned ms){test_now+=ms;}
#define CHURN_CYCLES 1000u
#else
static void advance(unsigned ms){Sleep(ms);}
#define CHURN_CYCLES 2u
#endif
static void digest(unsigned char out[32],const char *s){for(unsigned i=0;i<32;i++){unsigned byte=0;CHECK(sscanf(s+i*2,"%2x",&byte)==1);out[i]=(unsigned char)byte;}}
static CvResetPacket fixture(void){
 CvResetPacket p={0};p.abi=1;p.bytes=sizeof(p);for(unsigned i=0;i<CR_ID_COUNT;i++)p.id[i]=i+1;p.id[CR_INDEX_OFFSET]=p.id[CR_POSITION_OFFSET]=0;
 digest(p.vertex,"7db9274c0811a2231cd74c12db2cc5adf7430da6cfe83ffc7c5812bb2d78797b");digest(p.fragment,"9272d753d11adb72cbe675c55033fdcd61404853f29d64405955df88925e1b76");
 int32_t *s=p.state;s[CR_PROGRAM]=51;s[CR_VBO]=2;s[CR_EBO]=3;s[CR_VW]=16;s[CR_VH]=8;s[CR_SCISSOR]=1;s[CR_SW]=16;s[CR_SH]=8;s[CR_DEPTH_TEST]=1;s[CR_DEPTH_FUNC]=0x207;s[CR_DEPTH_WRITE]=1;s[CR_DEPTH_BITS]=24;s[CR_STENCIL]=1;s[CR_STENCIL_FRONT]=s[CR_STENCIL_BACK]=0x207;s[CR_POLYGON_FRONT]=s[CR_POLYGON_BACK]=0x1b02;s[CR_CLIP_ORIGIN]=0x8ca1;s[CR_CLIP_DEPTH]=0x935e;s[CR_ATTRIBUTE_ENABLED]=1;s[CR_ATTRIBUTE_SIZE]=3;s[CR_ATTRIBUTE_TYPE]=0x1406;s[CR_STRIDE]=88;s[CR_CONDITIONAL_INACTIVE]=1;s[CR_MODE]=4;s[CR_COUNT]=6;s[CR_TYPE]=0x1403;s[CR_PROFILE]=2;s[CR_MAJOR]=4;s[CR_MINOR]=6;
 for(unsigned i=0;i<16;i++)p.matrices[i]=i%5==0?1:0;
 p.matrices[16]=p.matrices[21]=2;p.matrices[26]=-.01980198f;p.matrices[28]=p.matrices[29]=-1;p.matrices[30]=-.980198f;p.matrices[31]=1;p.matrices[33]=1;
 const float positions[]={0,0,-100,0,1,-100,1,1,-100,1,0,-100};const uint16_t indices[]={0,1,2,0,2,3};memcpy(p.positions,positions,sizeof(positions));memcpy(p.indices,indices,sizeof(indices));return p;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);CvResetPacket p=fixture(),bad;uint32_t why;float depth[128];for(unsigned i=0;i<128;i++)depth[i]=1;
 CHECK(CvResetPacketEligible(&p,&why)&&!why);PASS("reviewed reset shape and complete raster packet is only a calibration candidate");
 bad=p;bad.state[CR_PROFILE]=1;CHECK(CvResetPacketEligible(&bad,&why)&&!why);bad.state[CR_PROFILE]=0;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_RASTER);bad.state[CR_PROFILE]=3;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_RASTER);PASS("only explicit core or compatibility profiles qualify; unknown and combined masks refuse");
 CvResetCache *c=CvResetCacheCreate();CHECK(c&&!CvResetCacheHit(c,&p)&&CvResetCacheCanLearn(c,&p));PASS("source and geometry never authorize an uncalibrated packet");
 CHECK(CvResetCacheLearn(c,&p,depth,128)&&CvResetCacheHit(c,&p)&&!CvResetCacheCanLearn(c,&p));PASS("complete actual-depth contract learns exact packet and avoids another full read");
 {CvResetPacket renamed=p;renamed.state[CR_VBO]+=100;renamed.state[CR_EBO]+=100;renamed.state[CR_VAO]+=100;CHECK(CvResetCacheHit(c,&renamed)&&!CvResetCacheCanLearn(c,&renamed));renamed.positions[3]=.01f;CHECK(!CvResetCacheHit(c,&renamed));renamed=p;renamed.state[CR_VBO]=0;CHECK(!CvResetCacheHit(c,&renamed));PASS("different buffer/VAO names reuse proof only after fresh exact geometry and positive binding validation");}
 {CvResetCache *inactive=CvResetCacheCreate();CvResetPacket base=p;base.state[CR_SCISSOR]=base.state[CR_STENCIL]=0;CHECK(CvResetCacheLearn(inactive,&base,depth,128));for(unsigned i=0;i<200;i++){CvResetPacket same=base;same.state[CR_VBO]+=i;same.state[CR_EBO]+=i;same.state[CR_VAO]+=i;same.state[CR_SX]=(int)i;same.state[CR_SY]=-(int)i;same.state[CR_SW]=(int)i;same.state[CR_SH]=-(int)i;same.state[CR_STENCIL_FRONT]=0x200+(int)(i%8);same.state[CR_STENCIL_BACK]=0x200+(int)((i+1)%8);CHECK(CvResetCacheHit(inactive,&same)&&!CvResetCacheCanLearn(inactive,&same));}CvResetPacket active=base;active.state[CR_SCISSOR]=1;CHECK(!CvResetCacheHit(inactive,&active));active=base;active.state[CR_STENCIL]=1;CHECK(!CvResetCacheHit(inactive,&active));CvResetCacheStats stat;CHECK(CvResetCacheGetStats(inactive,&stat,sizeof(stat))&&stat.active==1&&!stat.evictions);CvResetCacheDestroy(inactive);PASS("two hundred weapon-like binding and inactive-state changes stay one proof; enabling actual tests requires new calibration");}
 const unsigned ids[]={CR_CONTEXT,CR_CONTEXT_GENERATION,CR_PROGRAM_GENERATION,CR_LINK_GENERATION,CR_DRAWABLE,CR_BINDING_GENERATION};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){bad=p;bad.id[ids[i]]++;CHECK(CvResetPacketEligible(&bad,NULL)&&!CvResetCacheHit(c,&bad));}PASS("context binding drawable object and link reuse cannot inherit calibration");
 bad=p;bad.vertex[0]^=1;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_SOURCE&&!CvResetCacheHit(c,&bad));bad=p;bad.fragment[0]^=1;CHECK(!CvResetPacketEligible(&bad,&why));PASS("either changed source refuses reset semantics, not just a different program number");
 const unsigned raster[]={CR_DEPTH_TEST,CR_DEPTH_WRITE,CR_STENCIL_FRONT,CR_CULL,CR_ALPHA_TEST,CR_STIPPLE,CR_DISCARD,CR_SAMPLE_BUFFERS,CR_SAMPLE_MASK,CR_CLIP_MASK,CR_CONDITIONAL_INACTIVE,CR_POLYGON_OFFSET,CR_COLOR_A,CR_DRAW_FBO};
 for(unsigned i=0;i<sizeof(raster)/sizeof(*raster);i++){bad=p;bad.state[raster[i]]=p.state[raster[i]]?0:1;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_RASTER);}PASS("fragment suppression depth/stencil masks and alternate targets refuse the candidate");
 bad=p;bad.state[CR_SW]--;CHECK(!CvResetPacketEligible(&bad,NULL));bad=p;bad.state[CR_SX]=-2;bad.state[CR_SW]=20;CHECK(CvResetPacketEligible(&bad,NULL)&&!CvResetCacheHit(c,&bad));PASS("partial scissor rejects while a larger complete box needs its own calibration");
 bad=p;bad.indices[5]=0;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_GEOMETRY);bad=p;bad.positions[3]=.01f;CHECK(!CvResetPacketEligible(&bad,NULL));bad=p;bad.state[CR_ATTRIBUTE_DIVISOR]=1;CHECK(!CvResetPacketEligible(&bad,NULL));PASS("index hole changed geometry and instanced input cannot reuse full-quad proof");
 bad=p;bad.matrices[0]=2;CHECK(!CvResetPacketEligible(&bad,&why)&&why==CR_BAD_MATRIX);bad=p;bad.matrices[26]=-.01f;CHECK(!CvResetPacketEligible(&bad,NULL));bad=p;bad.matrices[32]=NAN;CHECK(!CvResetPacketEligible(&bad,NULL));PASS("object projection far-plane and nonfinite matrix changes are rejected");
 bad=p;bad.reserved=1;CHECK(!CvResetPacketEligible(&bad,NULL));bad=p;bad.bytes--;CHECK(!CvResetPacketEligible(&bad,NULL));CHECK(!CvResetPacketEligible(NULL,NULL));PASS("ABI bounds and reserved bytes cannot alter exact-key comparison");
 depth[5]=.99f;CHECK(!CvResetCacheLearn(c,&p,depth,128)&&!CvResetCacheHit(c,&p)&&!CvResetCacheCanLearn(c,&p));depth[5]=1;CHECK(!CvResetCacheLearn(c,&p,depth,128));PASS("contradictory calibration revokes old proofs and blocks retry loops for the context");
 CHECK(!CvResetCacheRetireContext(c,p.id[CR_CONTEXT],p.id[CR_CONTEXT_GENERATION]+1));CHECK(!CvResetCacheCanLearn(c,&p));CvResetCacheRetireContext(c,p.id[CR_CONTEXT],p.id[CR_CONTEXT_GENERATION]);p.id[CR_CONTEXT_GENERATION]++;CHECK(CvResetCacheCanLearn(c,&p)&&CvResetCacheLearn(c,&p,depth,128));PASS("only correct actual context retirement releases its blocked calibration state");
 CvResetCacheDestroy(c);c=CvResetCacheCreate();CHECK(c);for(unsigned i=0;i<CR_CACHE_CAPACITY;i++){bad=p;bad.id[CR_CONTEXT_GENERATION]+=i;CHECK(CvResetCacheCanLearn(c,&bad)&&CvResetCacheLearn(c,&bad,depth,128));}advance(2);CHECK(CvResetCacheHit(c,&p));bad=p;bad.id[CR_CONTEXT_GENERATION]+=1000;CHECK(!CvResetCacheHit(c,&bad)&&CvResetCacheCanLearn(c,&bad)&&CvResetCacheLearn(c,&bad,depth,128)&&CvResetCacheHit(c,&p)&&CvResetCacheHit(c,&bad));PASS("cache crosses old16 boundary and full capacity replaces only a freshly calibrated cold proof while retaining hot proof");
 CvResetCacheStats stats;CHECK(CvResetCacheGetStats(c,&stats,sizeof(stats))&&stats.capacity==128&&stats.active==128&&stats.evictions==1&&!stats.blocked);CvResetPacket next=bad;next.id[CR_CONTEXT_GENERATION]++;CHECK(!CvResetCacheCanLearn(c,&next)&&!CvResetCacheLearn(c,&next,depth,128)&&CvResetCacheHit(c,&p));
#ifdef CV_RESET_CACHE_TEST_CLOCK
 advance(CR_CACHE_REPLACEMENT_MS-1);CHECK(!CvResetCacheCanLearn(c,&next));advance(1);
#else
 advance(CR_CACHE_REPLACEMENT_MS);
#endif
 CHECK(CvResetCacheCanLearn(c,&next)&&CvResetCacheLearn(c,&next,depth,128)&&CvResetCacheHit(c,&next));CHECK(CvResetCacheGetStats(c,&stats,sizeof(stats))&&stats.evictions==2&&stats.throttled>=1);PASS("full-cache replacement is rate bounded and capacity deferral never blocks valid prior calibration");
 for(unsigned i=0;i<CHURN_CYCLES;i++){advance(CR_CACHE_REPLACEMENT_MS);CHECK(CvResetCacheHit(c,&p));next.id[CR_CONTEXT_GENERATION]++;CHECK(CvResetCacheCanLearn(c,&next)&&CvResetCacheLearn(c,&next,depth,128)&&CvResetCacheHit(c,&next)&&CvResetCacheHit(c,&p));}CHECK(CvResetCacheGetStats(c,&stats,sizeof(stats))&&stats.active==128&&stats.evictions==2+CHURN_CYCLES);PASS("repeated cold transitions preserve hot weapon proof without lifetime capacity lockout");
 CvResetCacheDestroy(c);c=CvResetCacheCreate();CHECK(c&&CvResetCacheLearn(c,&p,depth,128));next=p;next.id[CR_BINDING_GENERATION]++;CHECK(!CvResetCacheRetireBinding(c,p.id[CR_CONTEXT],p.id[CR_CONTEXT_GENERATION]+1,next.id[CR_BINDING_GENERATION])&&CvResetCacheHit(c,&p));CHECK(CvResetCacheRetireBinding(c,p.id[CR_CONTEXT],p.id[CR_CONTEXT_GENERATION],next.id[CR_BINDING_GENERATION])==1&&!CvResetCacheHit(c,&p)&&CvResetCacheCanLearn(c,&next)&&CvResetCacheLearn(c,&next,depth,128));depth[1]=.9f;CHECK(!CvResetCacheLearn(c,&next,depth,128));depth[1]=1;CvResetCacheRetireBinding(c,p.id[CR_CONTEXT],p.id[CR_CONTEXT_GENERATION],next.id[CR_BINDING_GENERATION]+1);CHECK(!CvResetCacheCanLearn(c,&next));PASS("binding retirement discards obsolete exact proofs and cannot clear a real contradictory-depth block");
 CvResetCacheDestroy(c);c=CvResetCacheCreate();CHECK(c);depth[3]=NAN;CHECK(!CvResetCacheLearn(c,&p,depth,128)&&!CvResetCacheCanLearn(c,&p));CvResetCacheDestroy(c);PASS("unwritten NaN diagnostic data cannot become a persistent calibration");
 printf("{\"passed\":%u,\"runtimeIntegrated\":false,\"scope\":\"Owned reset packet/cache contracts, not game acceptance\"}\n",passed);return 0;
}
