/* Owned host adapter for the SAME producer include. It deliberately supplies
   fixture identities/foreground, not real observer or game-admission proof.
   Optional private normalized geometry enables its positive digest branch. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reset_reader.h"
#include "draw_apply.h"
#include "mesh_capture.h"
#include "knife_preview_channel.h"
static unsigned checks,original_draws,color_draws,depth_draws;static int healthy=1,break_restore;static GLuint host_vao;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static CvExecutableIdentity identity,held_knife_identity;
static void APIENTRY checked_bind(GLuint vao){if(break_restore&&vao==host_vao)return;((PFNGLBINDVERTEXARRAYPROC)(void*)wglGetProcAddress("glBindVertexArray"))(vao);}
static void *reset_proc(const char *name){if(!strcmp(name,"glBindVertexArray"))return (void*)checked_bind;PROC p=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);if(!p)p=wglGetProcAddress(name);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
static int owned_healthy(CvObserver *o){return o&&healthy;}
static int owned_identity(CvObserver *o,uint64_t thread,uint32_t program,void *out,size_t bytes){(void)o;(void)thread;if(bytes!=sizeof(identity))return 0;if(program){if(program!=held_knife_identity.identity.program)return 0;memcpy(out,&held_knife_identity,sizeof(identity));}else memcpy(out,&identity,sizeof(identity));return 1;}
static int owned_legacy(CvObserver *o,uint64_t t,uint64_t g){(void)o;(void)t;(void)g;return 1;}
static HWND owned_foreground(void){return (HWND)(uintptr_t)1;}
static DWORD owned_foreground_pid(HWND window,DWORD *pid){(void)window;*pid=GetCurrentProcessId();return GetCurrentThreadId();}
static unsigned intent_cursor_allowed=1,intent_buttons,right_button_reads;
static uint64_t owned_tick_offset;static ULONGLONG WINAPI owned_tick(void){return GetTickCount64()+owned_tick_offset;}
static BOOL WINAPI owned_cursor(PCURSORINFO c){c->flags=intent_cursor_allowed?0:CURSOR_SHOWING;return TRUE;}
static BOOL WINAPI owned_clip(LPRECT r){*r=(RECT){10,10,11,11};return TRUE;}
static BOOL WINAPI owned_client(HWND h,LPRECT r){(void)h;*r=(RECT){0,0,64,64};return TRUE;}
static BOOL WINAPI owned_screen(HWND h,LPPOINT p){(void)h;p->x=p->y=0;return TRUE;}
static SHORT WINAPI owned_key(int key){if(key==VK_RBUTTON)right_button_reads++;return ((key==VK_LBUTTON&&(intent_buttons&1))||(key==VK_RBUTTON&&(intent_buttons&2)))?(SHORT)0x8000:0;}
static uint64_t zero_deadline(void){return 0;}
typedef struct {uint64_t handle,generation;CvResetGl gl;CvResetCaps caps;} ResetContext;
typedef struct {int application_ready,application_candidate,training_qualified,source,draw_restored,training_applied,camera_reason;ResetContext *context;CvExecutableIdentity executable;CvDrawRequest request;} ResetDraw;
static SRWLOCK gate=SRWLOCK_INIT;static CvObserver *observer=(CvObserver*)(uintptr_t)1;static unsigned submission_depth=1;
static volatile LONG active_calls=1,application_faulted,knife_async_unsafe;static volatile LONG64 submission_recursive;
static struct {unsigned active;} context_factory;static struct {unsigned unwrapped_symbols,pointer_conflicts,context_mismatches;} report;
static HGLRC(WINAPI *actual_current)(void)=wglGetCurrentContext;
static uint64_t thread_id(void){return GetCurrentThreadId();}static void lose_history(void){healthy=0;}
static ResetContext *test_context;static ResetContext *reset_context(const CvExecutableIdentity *e){(void)e;return test_context;}
static void application_dispatch_core(ResetDraw *draw,CvDrawDispatch dispatch,void *argument,GLsizei *count){(void)count;dispatch(argument);draw->draw_restored=draw->training_applied=1;}
#define CvObserverHealthy owned_healthy
#define CvObserverExecutableIdentity owned_identity
#define CvObserverLegacyContext owned_legacy
#define CvProgramAuditTextureDeadline zero_deadline
#define CvProgramAuditTrimDeadline zero_deadline
#define CvProgramAuditCensusDeadline zero_deadline
#define GetForegroundWindow owned_foreground
#define GetWindowThreadProcessId owned_foreground_pid
#define GetCursorInfo owned_cursor
#define GetClipCursor owned_clip
#define GetClientRect owned_client
#define ClientToScreen owned_screen
#define GetAsyncKeyState owned_key
#define GetTickCount64 owned_tick
#include "producer-cs-knife-rig.c.inc"
/* GL 2.0 stencil entry points are not exported by opengl32.dll; resolve them
   through the same wglGetProcAddress path the fixture already uses. */
static PFNGLSTENCILFUNCSEPARATEPROC cvStencilFunc;
static PFNGLSTENCILOPSEPARATEPROC cvStencilOp;
static PFNGLSTENCILMASKSEPARATEPROC cvStencilMask;
static void stencil_abi(void){
 cvStencilFunc=(PFNGLSTENCILFUNCSEPARATEPROC)(void*)wglGetProcAddress("glStencilFuncSeparate");
 cvStencilOp=(PFNGLSTENCILOPSEPARATEPROC)(void*)wglGetProcAddress("glStencilOpSeparate");
 cvStencilMask=(PFNGLSTENCILMASKSEPARATEPROC)(void*)wglGetProcAddress("glStencilMaskSeparate");
 if(!cvStencilFunc||!cvStencilOp||!cvStencilMask){fprintf(stderr,"missing stencil entry points\n");exit(1);}
}
#define glStencilFuncSeparate cvStencilFunc
#define glStencilOpSeparate cvStencilOp
#define glStencilMaskSeparate cvStencilMask
#undef GetTickCount64
#undef GetCursorInfo
#undef GetClipCursor
#undef GetClientRect
#undef ClientToScreen
#undef GetAsyncKeyState
#undef GetForegroundWindow
#undef GetWindowThreadProcessId

typedef struct {GLuint vao,vertex,index;GLsizei count;GLenum type;CvExecutableIdentity executable;CvFacts facts;} NativePart;
static NativePart native_parts[3];static ResetContext context_record;
static float active_vp[16];
static void unhex(const char *h,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned v;sscanf(h+i*2,"%2x",&v);out[i]=(unsigned char)v;}}
static void projection(float out[16],double degrees){memset(out,0,64);double f=1/tan(degrees*3.141592653589793/360);out[0]=out[5]=(float)f;out[10]=-1.002002f;out[11]=-1;out[14]=-.2002002f;}
static GLuint compile_shader(GLenum kind,const char *text){PFNGLCREATESHADERPROC create=reset_proc("glCreateShader");PFNGLSHADERSOURCEPROC source=reset_proc("glShaderSource");PFNGLCOMPILESHADERPROC compile=reset_proc("glCompileShader");PFNGLGETSHADERIVPROC get=reset_proc("glGetShaderiv");GLuint shader=create(kind);CHECK(shader);source(shader,1,&text,NULL);compile(shader);GLint good=0;get(shader,GL_COMPILE_STATUS,&good);CHECK(good);return shader;}
static GLuint host_program(void){
 const char *vs="#version 450\nlayout(location=0)in vec3 in_POSITION0;layout(location=1)in vec2 in_TEXCOORD0;uniform vec4 hlslcc_mtx4x4unity_MatrixVP[4];out vec2 uv;void main(){uv=in_TEXCOORD0;vec3 p=in_POSITION0*vec3(.6,.6,.1)+vec3(0,-.6,-1.5);gl_Position=mat4(hlslcc_mtx4x4unity_MatrixVP[0],hlslcc_mtx4x4unity_MatrixVP[1],hlslcc_mtx4x4unity_MatrixVP[2],hlslcc_mtx4x4unity_MatrixVP[3])*vec4(p,1);}";
 const char *fs="#version 450\nin vec2 uv;out vec4 pixel;void main(){pixel=vec4(.8+uv.x*.01,.1+uv.y*.01,.12,1);}";
 GLuint v=compile_shader(GL_VERTEX_SHADER,vs),f=compile_shader(GL_FRAGMENT_SHADER,fs);PFNGLCREATEPROGRAMPROC create=reset_proc("glCreateProgram");PFNGLATTACHSHADERPROC attach=reset_proc("glAttachShader");PFNGLLINKPROGRAMPROC link=reset_proc("glLinkProgram");PFNGLGETPROGRAMIVPROC get=reset_proc("glGetProgramiv");PFNGLDELETESHADERPROC del=reset_proc("glDeleteShader");GLuint p=create();attach(p,v);attach(p,f);link(p);GLint good=0;get(p,GL_LINK_STATUS,&good);CHECK(good);del(v);del(f);return p;
}
static void load_part(unsigned ordinal,const char *path){

 uint32_t vertices=ordinal==0?898:ordinal==1?4572:994,count=ordinal==0?3939:ordinal==1?23946:5250;size_t bytes=(size_t)vertices*20+(size_t)count*4;unsigned char *data=calloc(1,bytes);CHECK(data);
 if(path){FILE *f=fopen(path,"rb");CHECK(f);CHECK(fread(data,1,bytes,f)==bytes&&fgetc(f)==EOF);CHECK(!fclose(f));}
 else{const float positions[3][3]={{-.6f,-.6f,0},{.6f,-.6f,0},{0,.6f,0}};for(uint32_t i=0;i<vertices;i++)memcpy(data+(size_t)i*20,positions[i%3],12);for(uint32_t i=0;i<count;i++){uint32_t index=i%3;memcpy(data+(size_t)vertices*20+i*4,&index,4);}}
 NativePart *p=native_parts+ordinal;p->count=(GLsizei)count;p->type=ordinal==0?GL_UNSIGNED_SHORT:GL_UNSIGNED_INT;
 PFNGLCREATEBUFFERSPROC create=reset_proc("glCreateBuffers");PFNGLCREATEVERTEXARRAYSPROC vaos=reset_proc("glCreateVertexArrays");PFNGLNAMEDBUFFERDATAPROC buffer=reset_proc("glNamedBufferData");PFNGLVERTEXARRAYVERTEXBUFFERPROC vertex=reset_proc("glVertexArrayVertexBuffer");PFNGLVERTEXARRAYELEMENTBUFFERPROC element=reset_proc("glVertexArrayElementBuffer");PFNGLENABLEVERTEXARRAYATTRIBPROC enable=reset_proc("glEnableVertexArrayAttrib");PFNGLVERTEXARRAYATTRIBFORMATPROC format=reset_proc("glVertexArrayAttribFormat");PFNGLVERTEXARRAYATTRIBBINDINGPROC binding=reset_proc("glVertexArrayAttribBinding");GLuint buffers[2]={0};create(2,buffers);p->vertex=buffers[0];p->index=buffers[1];vaos(1,&p->vao);CHECK(p->vertex&&p->index&&p->vao);buffer(p->vertex,(GLsizeiptr)vertices*20,data,GL_STATIC_DRAW);
 if(ordinal==0){uint16_t *ix=malloc(count*2);CHECK(ix);for(uint32_t i=0;i<count;i++){uint32_t n;memcpy(&n,data+vertices*20+i*4,4);CHECK(n<vertices);ix[i]=(uint16_t)n;}buffer(p->index,count*2,ix,GL_STATIC_DRAW);free(ix);}else buffer(p->index,count*4,data+vertices*20,GL_STATIC_DRAW);
 vertex(p->vao,0,p->vertex,0,20);element(p->vao,p->index);enable(p->vao,0);enable(p->vao,1);format(p->vao,0,3,GL_FLOAT,GL_FALSE,0);format(p->vao,1,2,GL_FLOAT,GL_FALSE,12);binding(p->vao,0,0);binding(p->vao,1,0);free(data);
 p->executable.identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=ordinal?6:2,.link_generation=ordinal?7:3,.program=host_program()};
 unhex(ordinal?"cf5d0ef13298b75573fac7c28ffe6631a2f98c6230de5978d4239ae6d6ac54a1":"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",p->executable.vertex);unhex(ordinal?"494ee46daee15de17844db1aee425bb371bd6e6e438005477b47b19014097596":"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",p->executable.fragment);
 if(!ordinal)held_knife_identity=p->executable;
 CvFacts *facts=&p->facts;facts->context_generation=1;facts->program_generation=p->executable.identity.program_generation;facts->link_generation=p->executable.identity.link_generation;facts->role=ordinal?CV_ARMS:CV_WEAPON;facts->verified_flags=127;facts->current_viewport[2]=facts->current_viewport[3]=facts->scene_viewport[2]=facts->scene_viewport[3]=64;projection(facts->scene_vp,60);projection(facts->candidate_vp,40);
}
static void original(void *value){NativePart *p=value;GLboolean mask[4]={0};((PFNGLGETBOOLEANI_VPROC)reset_proc("glGetBooleani_v"))(GL_COLOR_WRITEMASK,0,mask);original_draws++;if(mask[0]||mask[1]||mask[2]||mask[3])color_draws++;else depth_draws++;glDrawElements(GL_TRIANGLES,p->count,p->type,NULL);}
/* Deliberate fault inside a guarded region, isolated in a small frame so builtin setjmp is reliable. */
static __attribute__((noinline)) int guard_probe_fault(volatile int *target){
 if(!cs_guard_enter())return -1;
 if(!__builtin_setjmp(cs_guard_buffer)){*target=1;cs_guard_leave();return 0;}
 return 1;
}
static void execute_part(unsigned ordinal,unsigned frame,int preview){
 NativePart *p=native_parts+ordinal;identity=p->executable;((PFNGLUSEPROGRAMPROC)reset_proc("glUseProgram"))(identity.identity.program);host_vao=p->vao;((PFNGLBINDVERTEXARRAYPROC)(void*)wglGetProcAddress("glBindVertexArray"))(p->vao);
 ResetDraw d={0};d.application_ready=d.application_candidate=d.training_qualified=1;d.executable=identity;d.request.facts=p->facts;d.request.facts.scene_sequence=10+(uint64_t)frame*100;d.request.facts.reset_sequence=20+(uint64_t)frame*100;d.request.facts.draw_sequence=25+(uint64_t)frame*100+ordinal*5;
 PFNGLGETUNIFORMLOCATIONPROC location=reset_proc("glGetUniformLocation");PFNGLUNIFORM4FVPROC upload=reset_proc("glUniform4fv");for(unsigned i=0;i<4;i++){char name[80];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);d.request.locations[i]=location(identity.identity.program,name);CHECK(d.request.locations[i]>=0);upload(d.request.locations[i],1,active_vp+i*4);}
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);glEnable(GL_MULTISAMPLE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,64,64);
 GLint before[8],after[8];const GLenum q[]={GL_CURRENT_PROGRAM,GL_VERTEX_ARRAY_BINDING,GL_UNIFORM_BUFFER_BINDING,GL_ACTIVE_TEXTURE,GL_DEPTH_FUNC,GL_DEPTH_WRITEMASK,GL_CULL_FACE,GL_MULTISAMPLE};for(unsigned i=0;i<8;i++)glGetIntegerv(q[i],before+i);
 if(preview==1){knife_preview_prepare(&d,GL_TRIANGLES,p->count,p->type,NULL,0);if(!ordinal)cs_started=GetTickCount64()-1500;GLsizei count=p->count;if(!knife_preview_dispatch(&d,original,p,&count))application_dispatch_core(&d,original,p,&count);}else if(preview==2){PFNGLCOLORMASKIPROC mask=(PFNGLCOLORMASKIPROC)reset_proc("glColorMaski");mask(0,GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);original(p);mask(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);}else original(p);
 for(unsigned i=0;i<8;i++)glGetIntegerv(q[i],after+i);if(!break_restore)CHECK(!memcmp(before,after,sizeof(before)));else CHECK(application_faulted&&!healthy);GLboolean mask[4]={0};glGetBooleanv(GL_COLOR_WRITEMASK,mask);CHECK(mask[0]&&mask[1]&&mask[2]&&mask[3]);
}
static void frame(unsigned id,int preview,unsigned char *rgba,float *depth){glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glDisable(GL_SCISSOR_TEST);glClearColor(.08f,.12f,.16f,.625f);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);original_draws=color_draws=depth_draws=0;for(unsigned i=0;i<3;i++)execute_part(i,id,preview);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,rgba);glReadPixels(0,0,64,64,GL_DEPTH_COMPONENT,GL_FLOAT,depth);CHECK(original_draws==3);}
static void arms_frame(unsigned id,int preview,unsigned char *rgba,float *depth){glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glDisable(GL_SCISSOR_TEST);glClearColor(.08f,.12f,.16f,.625f);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);original_draws=color_draws=depth_draws=0;for(unsigned i=1;i<3;i++)execute_part(i,id,preview);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,rgba);glReadPixels(0,0,64,64,GL_DEPTH_COMPONENT,GL_FLOAT,depth);CHECK(original_draws==2);}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);if(argc!=1&&argc!=4)return 2;WNDCLASSA wc={0};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleW(NULL);wc.lpszClassName="CriesCsRigJoinOwned";CHECK(RegisterClassA(&wc));HWND window=CreateWindowA(wc.lpszClassName,"",WS_POPUP,0,0,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);HDC dc=GetDC(window);PIXELFORMATDESCRIPTOR pf={0};pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;pf.cDepthBits=24;pf.cStencilBits=8;int format=ChoosePixelFormat(dc,&pf);CHECK(format&&SetPixelFormat(dc,format,&pf));HGLRC ctx=wglCreateContext(dc);CHECK(ctx&&wglMakeCurrent(dc,ctx));stencil_abi();CHECK(CvSkinDirectGlInit(reset_proc));
 context_record.handle=(uint64_t)(uintptr_t)ctx;context_record.generation=1;context_record.caps.major=4;context_record.caps.minor=5;context_record.gl.integer=glGetIntegerv;context_record.gl.enabled=glIsEnabled;context_record.gl.uniform_f=reset_proc("glGetUniformfv");context_record.gl.uniform_location=reset_proc("glGetUniformLocation");test_context=&context_record;
 for(unsigned i=0;i<3;i++)load_part(i,argc==4?argv[i+1]:NULL);projection(active_vp,70);glDisable(GL_DITHER);glDisable(GL_STENCIL_TEST);
 wchar_t channel[100],name[160];swprintf(channel,100,L"Local\\CriesOwnedCsRig-%lu",GetCurrentProcessId());swprintf(name,160,L"%ls-knife-preview",channel);HANDLE mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,128,name);CHECK(mapping);unsigned char *control=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,128);CHECK(control);uint32_t header[4]={CV_KNIFE_PREVIEW_MAGIC,1,GetCurrentProcessId(),128};memcpy(control,header,16);*(uint32_t*)(control+32)=2;*(uint32_t*)(control+36)=1;*(uint32_t*)(control+40)=GetCurrentProcessId();*(uint64_t*)(control+24)=1;CvKnifePreviewInitialize(channel,GetCurrentProcessId());
 unsigned char baseline[64*64*4],actual[64*64*4];float baseline_depth[64*64],actual_depth[64*64];frame(0,0,baseline,baseline_depth);CHECK(color_draws==3&&!depth_draws);size_t covered=0;for(unsigned i=0;i<64*64;i++)if(baseline_depth[i]<1)covered++;CHECK(covered>0);
 unsigned char background[64*64*4];glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glClearColor(.08f,.12f,.16f,.625f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,background);frame(7,2,actual,actual_depth);CHECK(color_draws==0&&depth_draws==3&&!memcmp(actual,background,sizeof(actual))&&!memcmp(actual_depth,baseline_depth,sizeof(actual_depth)));
 frame(1,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!memcmp(baseline,actual,sizeof(actual))&&!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));

 /* Host pass with alpha writes OFF (the real skin-knife pass is RGB-only): the native
    depth pass must run and restore the whole mask exactly; a disabled RGB channel must refuse. */
 {*(uint64_t*)(control+24)=4;*(uint64_t*)(control+16)=GetTickCount64()+12500;
  NativePart *np=native_parts;identity=np->executable;((PFNGLUSEPROGRAMPROC)reset_proc("glUseProgram"))(identity.identity.program);host_vao=np->vao;((PFNGLBINDVERTEXARRAYPROC)(void*)wglGetProcAddress("glBindVertexArray"))(np->vao);
  CsPrepared owner={identity,test_context,*(uint64_t*)(control+16),4,0,GetCurrentProcessId(),0,0,{0}};GLboolean seen[4];
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);original_draws=color_draws=depth_draws=0;CHECK(cs_native_depth(&owner,original,np)==1&&depth_draws==1&&!color_draws&&!cs_native_why);glGetBooleanv(GL_COLOR_WRITEMASK,seen);CHECK(seen[0]&&seen[1]&&seen[2]&&!seen[3]);
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);original_draws=color_draws=depth_draws=0;CHECK(cs_native_depth(&owner,original,np)==1&&depth_draws==1);glGetBooleanv(GL_COLOR_WRITEMASK,seen);CHECK(seen[0]&&seen[1]&&seen[2]&&seen[3]);
  glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);original_draws=0;CHECK(cs_native_depth(&owner,original,np)==0&&!original_draws&&(cs_native_why&4)&&((cs_native_why>>4)&15u)==0);
  glColorMask(GL_TRUE,GL_FALSE,GL_TRUE,GL_TRUE);original_draws=0;CHECK(cs_native_depth(&owner,original,np)==0&&!original_draws&&(cs_native_why&4)&&((cs_native_why>>4)&15u)==13u);glGetBooleanv(GL_COLOR_WRITEMASK,seen);CHECK(seen[0]&&!seen[1]&&seen[2]&&seen[3]);
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);}
 CHECK(!cs_disabled);{int faulted=guard_probe_fault((volatile int*)0);CHECK(faulted==1&&cs_disabled==1);uint32_t published=*(volatile uint32_t*)(control+120);CHECK((published>>24)==0xBBu&&((published>>21)&3u)==1u);
  cs_prepared.kind=1;ResetDraw empty={0};CHECK(knife_preview_dispatch(&empty,original,NULL,NULL)==0&&cs_prepared.kind==0);cs_disabled=0;}
 if(argc==1){*(uint64_t*)(control+16)=GetTickCount64()+12500;frame(2,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!cs_player&&!cs_committed.valid&&!memcmp(baseline,actual,sizeof(actual))&&!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));printf("{\"csRigJoinGpuChecks\":%u,\"realPrivateGeometryInputs\":false,\"authoredWrongGeometryRefused\":true,\"defaultAndArmedOriginalPixelsExact\":true,\"runtimeInstalled\":false,\"gameAdmissionVerified\":false}\n",checks);return 0;}
 *(uint64_t*)(control+16)=GetTickCount64()+12500;frame(2,1,actual,actual_depth);CHECK(!application_faulted&&healthy&&color_draws==0&&depth_draws==3&&cs_committed.valid&&cs_committed.seen==3);CHECK(memcmp(baseline,actual,sizeof(actual)));CHECK(!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));for(unsigned i=3;i<sizeof(actual);i+=4)CHECK(actual[i]==baseline[i]);
 frame(3,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&!application_faulted&&cs_committed.seen==3);*(uint64_t*)(control+16)=0;frame(4,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!memcmp(baseline,actual,sizeof(actual))&&!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));
 *(uint64_t*)(control+24)=2;*(uint64_t*)(control+16)=GetTickCount64()+12500;InterlockedExchange(&knife_async_unsafe,1);frame(5,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!memcmp(baseline,actual,sizeof(actual)));InterlockedExchange(&knife_async_unsafe,0);
 /* New schema is explicit; old schema reserved words remain rejected. */
 *(uint32_t*)(control+4)=2;*(uint32_t*)(control+44)=2;*(uint64_t*)(control+24)=3;
 intent_cursor_allowed=0;frame(8,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&!cs_intent.action); /* released cursor keeps the CS model (idle), it no longer reverts to the original skin */
 intent_cursor_allowed=1;frame(9,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&cs_intent.action==CV_RIG_DRAW);
 cs_intent.action=CV_RIG_IDLE;cs_intent.started=cs_intent.last=GetTickCount64();intent_buttons=1;frame(10,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&(cs_intent.action==CV_RIG_ATTACK||cs_intent.action==CV_RIG_ATTACK2)&&!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));
 intent_buttons=0;frame(11,1,actual,actual_depth);cs_intent.action=CV_RIG_IDLE;cs_intent.started=cs_intent.last=GetTickCount64();intent_buttons=2;frame(12,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&cs_intent.action==CV_RIG_IDLE&&right_button_reads==0);
 intent_cursor_allowed=0;frame(13,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&!cs_intent.action);
 *(uint64_t*)(control+16)=0;frame(14,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!memcmp(baseline,actual,sizeof(actual)));
 /* Regression: absent native Knife submission must not expose original arms
    inside the limited fixed-Knife window; continuations cannot renew it. */
 *(uint64_t*)(control+24)=4;*(uint64_t*)(control+16)=GetTickCount64()+12500;intent_cursor_allowed=1;intent_buttons=0;frame(20,1,actual,actual_depth);CHECK(cs_held.original.valid&&cs_held.original.seen==3&&!cs_held.original.continuation);
 uint64_t verified=cs_held.verified;unsigned char arms_original[sizeof(actual)];float arms_depth[64*64];arms_frame(21,0,arms_original,arms_depth);arms_frame(22,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==2&&cs_committed.continuation&&cs_committed.seen==3&&cs_held.verified==verified);CHECK(memcmp(arms_original,actual,sizeof(actual))&&!memcmp(arms_depth,actual_depth,sizeof(actual_depth)));for(unsigned i=3;i<sizeof(actual);i+=4)CHECK(actual[i]==arms_original[i]);
 arms_frame(23,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==2&&cs_held.verified==verified);
 uint64_t clock_now=owned_tick();cs_intent.action=CV_RIG_ATTACK;cs_intent.started=clock_now-400;cs_intent.last=clock_now;cs_intent.buttons=cs_intent.engaged=1;intent_buttons=1;
 CsPrepared clock_owner={identity,test_context,*(uint64_t*)(control+16),4,0,GetCurrentProcessId(),0,0,{0}};uint32_t clock_action=0;uint64_t clip_time=0;CHECK(cs_intent_action(&clock_owner,clock_now,&clock_action,&clip_time)&&clock_action==CV_RIG_ATTACK&&clip_time==400*CvRigPlayerActionDuration(cs_player,CV_RIG_ATTACK)/800);
 cs_intent.started=owned_tick()-1;cs_intent.last=owned_tick();
 for(unsigned step=0;step<20;step++){owned_tick_offset+=20;arms_frame(30+step,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==2&&cs_held.verified==verified&&cs_intent.action!=CV_RIG_DRAW);}
 cs_held.verified=GetTickCount64()-751;arms_frame(50,1,actual,actual_depth);CHECK(color_draws==2&&!depth_draws&&!memcmp(arms_original,actual,sizeof(actual))&&!memcmp(arms_depth,actual_depth,sizeof(actual_depth)));
 frame(51,1,actual,actual_depth);CHECK(cs_held.original.valid);held_knife_identity.identity.link_generation++;arms_frame(52,1,actual,actual_depth);CHECK(color_draws==2&&!depth_draws&&!memcmp(arms_original,actual,sizeof(actual)));held_knife_identity.identity.link_generation--;
 /* Seeing a different submitted weapon revokes Knife continuity; a fresh
    complete real-Knife group is required to reacquire it. */
 *(uint64_t*)(control+24)=5;frame(60,1,actual,actual_depth);CHECK(cs_held.original.valid);GLsizei saved_count=native_parts[0].count;native_parts[0].count=3936;frame(61,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!cs_held.original.valid);native_parts[0].count=saved_count;arms_frame(62,1,actual,actual_depth);CHECK(color_draws==2&&!depth_draws);frame(63,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&cs_held.original.valid);
 /* Safe pre-draw refusal must leave original pixels and clear on a fresh
    cohort, without ending the remaining long intent lease. No raster gates
    are relaxed: cull face is still refused outright, while stencil is now
    captured and restored (see the dedicated check below). */
 *(uint32_t*)(control+4)=2;*(uint32_t*)(control+44)=2;*(uint64_t*)(control+24)=6;*(uint64_t*)(control+16)=GetTickCount64()+60000;
 glEnable(GL_CULL_FACE);frame(100,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!cs_committed.valid&&!application_faulted&&cs_failed_revision!=6&&CvRigPlayerLastRefusal(cs_player)==0x30);CHECK(!memcmp(baseline,actual,sizeof(actual))&&!memcmp(baseline_depth,actual_depth,sizeof(actual_depth)));glDisable(GL_CULL_FACE);
 frame(101,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==3&&cs_held.original.valid&&cs_failed_revision!=6);glEnable(GL_CULL_FACE);arms_frame(102,1,actual,actual_depth);CHECK(color_draws==2&&!depth_draws&&cs_failed_revision!=6&&!memcmp(arms_original,actual,sizeof(actual)));glDisable(GL_CULL_FACE);arms_frame(103,1,actual,actual_depth);CHECK(!color_draws&&depth_draws==2&&cs_committed.continuation&&cs_failed_revision!=6);
 /* Stencil-enabled game passes: the private target captures and restores the
    complete per-face state instead of refusing, so replacement continues. */
 glEnable(GL_STENCIL_TEST);glStencilFuncSeparate(GL_FRONT,GL_EQUAL,0x2a,0x0f);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_KEEP,GL_INCR);glStencilMaskSeparate(GL_FRONT,0x0f);arms_frame(105,1,actual,actual_depth);CHECK(color_draws==2&&!depth_draws);
 {GLint sf=-1,rf=-1,wf=-1,of=-1;glGetIntegerv(GL_STENCIL_FUNC,&sf);glGetIntegerv(GL_STENCIL_REF,&rf);glGetIntegerv(GL_STENCIL_WRITEMASK,&wf);glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&of);CHECK(glIsEnabled(GL_STENCIL_TEST)&&sf==GL_EQUAL&&rf==0x2a&&wf==0x0f&&of==GL_INCR);}
 glStencilFuncSeparate(GL_FRONT,GL_ALWAYS,0,0xff);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_KEEP,GL_KEEP);glStencilMaskSeparate(GL_FRONT,0xff);glDisable(GL_STENCIL_TEST);
 *(uint64_t*)(control+16)=0;frame(104,1,actual,actual_depth);CHECK(color_draws==3&&!depth_draws&&!memcmp(baseline,actual,sizeof(actual)));
 *(uint32_t*)(control+4)=1;*(uint32_t*)(control+44)=0;*(uint64_t*)(control+24)=7;*(uint64_t*)(control+16)=GetTickCount64()+12500;
 break_restore=1;original_draws=color_draws=depth_draws=0;execute_part(0,6,1);CHECK(application_faulted&&!healthy&&original_draws==0&&!cs_committed.valid);break_restore=0;((PFNGLBINDVERTEXARRAYPROC)(void*)wglGetProcAddress("glBindVertexArray"))(host_vao);
 CHECK(CvRigPlayerDestroy(cs_player)&&CvSkinCompositeDestroy(cs_composite));printf("{\"csRigJoinGpuChecks\":%u,\"realPrivateGeometryInputs\":true,\"metadataCallbacks\":\"owned fixture\",\"nativeDepthExact\":true,\"nativeAlphaExact\":true,\"groupColorsReplaced\":true,\"expiryRestoresOriginalPixels\":true,\"partialRestoreFaultStopsFallback\":true,\"runtimeInstalled\":false,\"gameAdmissionVerified\":false}\n",checks);return 0;
}






