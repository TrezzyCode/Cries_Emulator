/* Owned callback mechanism fixture for the actual read-only producer include.
   Optional private normalized knife geometry exercises its real digest branch.
   Metadata/GL callbacks below are fixtures, never game-admission evidence. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "reset_reader.h"
#include "draw_apply.h"
#include "mesh_channel.h"
#include "knife_mesh_policy.h"
#include "render_trim.h"
#include "training_session.h"
static unsigned checks,reads,published,last_ordinal,second_arm,missing_knife_st,arm_st_queries;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned note_count,note_stages,note_details[32],arm_unit,bound_unit=UINT32_MAX,empty_texture;static GLint unit_limit=4;
static void owned_note(unsigned kind,unsigned program,uint64_t generation,unsigned stage,const CvFacts *facts,const CvTrainingCameraMetrics *metrics,unsigned applied,unsigned restored,unsigned detail){
 CHECK(kind==3&&program&&generation&&facts&&stage>0&&stage<=17&&!metrics&&!applied&&!restored);
 note_count++;note_stages|=1u<<stage;note_details[stage]=detail;
}
static unsigned char geometry[33716];static uint64_t tick=1000,request,deadline;static int ready=1;
static uint64_t owned_clock(void){return tick;}
typedef struct {uint64_t handle,generation;CvResetGl gl;CvResetCaps caps;} ResetContext;
typedef struct {int application_candidate,training_qualified;CvExecutableIdentity executable;CvDrawRequest request;} ResetDraw;
static CvExecutableIdentity current;static ResetContext context;
static SRWLOCK gate=SRWLOCK_INIT;static CvObserver *observer=(CvObserver*)(uintptr_t)1;static unsigned submission_depth=1;static volatile LONG active_calls=1,application_faulted;static volatile LONG64 submission_recursive;
static struct {unsigned unwrapped_symbols,pointer_conflicts,context_mismatches;} report;
static HGLRC WINAPI actual_current(void){return (HGLRC)(uintptr_t)0x1234;}
static uint64_t thread_id(void){return 1;}
static ResetContext *reset_context(const CvExecutableIdentity *e){(void)e;return &context;}
static int owned_healthy(CvObserver *o){return o!=NULL;}
static int owned_identity(CvObserver *o,uint64_t thread,uint32_t p,void *out,size_t bytes){(void)o;(void)thread;(void)p;if(bytes!=sizeof(current))return 0;memcpy(out,&current,bytes);return 1;}
static int owned_legacy(CvObserver *o,uint64_t thread,uint64_t gen){(void)o;(void)thread;(void)gen;return 1;}
static uint64_t no_deadline(void){return 0;}
static int owned_request(uint64_t *d,uint64_t *r){if(!deadline)return 0;*d=deadline;*r=request;return 1;}
static int owned_ready(void){return ready;}
static int owned_publish(uint64_t d,uint64_t r,const CvExecutableIdentity *e,uint32_t texture,const unsigned char *digest,const float *st,const CvMeshRequest *input,const CvMeshSnapshot *s,const CvMeshPart *part){(void)digest;(void)input;if(e->identity.program==8)CHECK(st[0]==1&&st[1]==1&&st[2]==0&&st[3]==0);CHECK(ready&&d==deadline&&r==request&&texture==(e->identity.program==8&&arm_unit==1?9u:8u)&&s->reason==0&&s->payload&&part->ordinal==last_ordinal+1);last_ordinal=part->ordinal;published++;ready=0;return 1;}
static int owned_describe(const CvMeshGl *g,const CvMeshRequest *r,CvMeshSnapshot *s){(void)g;(void)r;memset(s,0,sizeof(*s));s->vao=1;s->ebo=2+second_arm;s->position.buffer=11+second_arm;s->uv.buffer=11+second_arm;return 1;}
static int owned_read(const CvMeshGl *g,const CvMeshRequest *r,CvMeshSnapshot *s){(void)g;CHECK(r->validate(r->owner));memset(s,0,sizeof(*s));int knife=r->count==3939;s->vertex_count=knife?898:3;s->index_count=r->count;s->vertex_bytes=s->vertex_count*20;s->index_bytes=s->index_count*4;s->payload=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,s->vertex_bytes+s->index_bytes);CHECK(s->payload);if(knife)memcpy(s->payload,geometry,33716);else{float v[15]={0,0,0,0,0,.1f,0,0,1,0,0,.1f,0,0,1};uint32_t index[6]={0,1,2,0,2,1};memcpy(s->payload,v,60);memcpy(s->payload+60,index,s->index_bytes);}reads++;return 1;}
static void unhex(const char *h,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned v=0;sscanf(h+i*2,"%2x",&v);out[i]=(unsigned char)v;}}
static int owned_texture(const CvTextureReadGl *g,GLuint texture,CvTexturePreview *p){(void)g;memset(p,0,sizeof(*p));p->schema=1;p->texture=texture;p->base_width=p->base_height=p->width=p->height=256;p->format=GL_RGBA8;p->preview_width=p->preview_height=120;p->bytes=57600;unhex("a1517ca715e32dcb988663d97773b7cd894fee2547f3833d550e838ae9122cd7",p->digest);return 1;}
static GLint APIENTRY location(GLuint program,const char *name){(void)program;if(!strcmp(name,"_MainTex"))return 1;if(!strcmp(name,"_MainTex_ST")){if(program==8){arm_st_queries++;return -1;}return missing_knife_st?-1:2;}unsigned i=0;if(sscanf(name,"hlslcc_mtx4x4unity_ObjectToWorld[%u]",&i)==1&&i<4)return 10+(GLint)i;return -1;}
static void APIENTRY uniform(GLuint program,GLint at,GLfloat *out){(void)program;for(unsigned i=0;i<4;i++)out[i]=0;if(at==2){out[0]=out[1]=1;}else if(at>=10&&at<14)out[at-10]=1;}
static GLboolean APIENTRY enabled(GLenum cap){(void)cap;return GL_FALSE;}
static void APIENTRY integer(GLenum pname,GLint *out){CHECK(pname==GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);*out=unit_limit;}
static void APIENTRY indexed(GLenum pname,GLuint index,GLint *out){CHECK(pname==GL_TEXTURE_BINDING_2D);bound_unit=index;*out=empty_texture?0:index==1?9:8;}
static void APIENTRY sampler(GLuint program,GLint at,GLint *out){(void)program;(void)at;*out=program==8?(GLint)arm_unit:0;}
static GLint APIENTRY attribute(GLuint program,const char *name){(void)program;return !strcmp(name,"in_POSITION0")?0:2;}
static void placeholder(void){}
static void *reset_proc(const char *name){if(!strcmp(name,"glGetUniformiv"))return (void*)sampler;if(!strcmp(name,"glGetAttribLocation"))return (void*)attribute;return (void*)placeholder;}
#define GetTickCount64 owned_clock
#define CvObserverHealthy owned_healthy
#define CvObserverExecutableIdentity owned_identity
#define CvObserverLegacyContext owned_legacy
#define CvProgramAuditTextureDeadline no_deadline
#define CvProgramAuditTrimDeadline no_deadline
#define CvProgramAuditCensusDeadline no_deadline
#define CvTrainingRecord owned_note
#define CvMeshChannelRequest owned_request
#define CvMeshChannelReady owned_ready
#define CvMeshChannelPublish owned_publish
#define CvMeshDescribe owned_describe
#define CvMeshRead owned_read
#define CvRenderTextureRead owned_texture
#include "producer-mesh-capture.c.inc"
static void facts(ResetDraw *d,unsigned role,uint64_t scene,uint64_t reset,uint64_t draw){d->request.facts.role=role;d->request.facts.scene_sequence=scene;d->request.facts.reset_sequence=reset;d->request.facts.draw_sequence=draw;d->request.facts.context_generation=d->executable.identity.context_generation;d->request.facts.program_generation=d->executable.identity.program_generation;d->request.facts.link_generation=d->executable.identity.link_generation;d->request.facts.verified_flags=CV_CONTEXT|CV_FULL_DEPTH_RESET;}
static void submit(ResetDraw *d,unsigned count){current=d->executable;weapon_mesh_inspect(d,GL_TRIANGLES,(GLsizei)count,GL_UNSIGNED_SHORT,NULL,0);}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);if(argc>2)return 2;if(argc==2){FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(geometry,1,sizeof(geometry),f)==sizeof(geometry)&&fgetc(f)==EOF);CHECK(!fclose(f));}
 context.handle=0x1234;context.generation=1;context.caps.major=4;context.caps.minor=5;context.gl.integer=integer;context.gl.enabled=enabled;context.gl.integer_i=indexed;context.gl.uniform_location=location;context.gl.uniform_f=uniform;
 ResetDraw knife={0},arm={0};knife.application_candidate=arm.application_candidate=knife.training_qualified=arm.training_qualified=1;knife.executable.identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=2,.link_generation=3,.program=5};arm.executable.identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=6,.link_generation=7,.program=8};unhex("e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",knife.executable.vertex);unhex("0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",knife.executable.fragment);unhex("cf5d0ef13298b75573fac7c28ffe6631a2f98c6230de5978d4239ae6d6ac54a1",arm.executable.vertex);unhex("494ee46daee15de17844db1aee425bb371bd6e6e438005477b47b19014097596",arm.executable.fragment);facts(&knife,CV_WEAPON,10,20,25);facts(&arm,CV_ARMS,10,20,30);
 submit(&knife,3939);CHECK(!reads&&!published&&!note_count);request=1;deadline=2000;missing_knife_st=1;submit(&knife,3939);CHECK(!reads&&!published);missing_knife_st=0;submit(&arm,3);CHECK(!reads&&!published);submit(&knife,3939);CHECK(reads==1&&published==1&&!ready);submit(&arm,3);CHECK(reads==1&&published==1);
 facts(&knife,CV_WEAPON,100,110,115);submit(&knife,3939);CHECK(reads==1&&published==1);facts(&arm,CV_ARMS,100,110,120);ready=1;arm_unit=1;submit(&arm,3);if(argc==2)CHECK(note_details[7]==1&&bound_unit==1);
 if(argc==2){CHECK(reads==2&&published==2);ready=1;second_arm=1;arm.request.facts.draw_sequence=123;
 arm_unit=UINT32_MAX;submit(&arm,6);CHECK(reads==2&&published==2);
 arm_unit=4;submit(&arm,6);CHECK(reads==2&&published==2);
 arm_unit=1;unit_limit=0;submit(&arm,6);CHECK(reads==2&&published==2);
 unit_limit=4097;submit(&arm,6);CHECK(reads==2&&published==2);
 unit_limit=4;empty_texture=1;submit(&arm,6);CHECK(reads==2&&published==2);empty_texture=0;
 arm_unit=0;submit(&arm,6);CHECK(bound_unit==0);CHECK(reads==3&&published==3);ready=1;arm.request.facts.scene_sequence=101;submit(&arm,6);CHECK(reads==3&&published==3);arm.request.facts.scene_sequence=100;arm.executable.identity.pending_delete=1;submit(&arm,6);CHECK(reads==3&&published==3);arm.executable.identity.pending_delete=0;}else CHECK(reads==1&&published==1);
 CHECK(!arm_st_queries);unsigned saved=reads;request=2;ready=1;last_ordinal=0;submit(&arm,3);CHECK(reads==saved);submit(&knife,3939);CHECK(reads==saved+1&&last_ordinal==1);tick=2000;ready=1;unsigned prior_notes=note_count;submit(&arm,3);CHECK(reads==saved+1&&note_count==prior_notes);CHECK(note_count<35);if(argc==2)CHECK(note_stages&(1u<<17));
 printf("{\"knifeRigProducerMechanismChecks\":%u,\"privatePayloadPositiveBranch\":%s,\"ackBackpressureAndWarmFrameRefresh\":%s,\"captureOnlyNoSuppression\":true,\"scope\":\"Owned GL/metadata callbacks, not game admission\"}\n",checks,argc==2?"true":"false",argc==2?"true":"null");return 0;
}
