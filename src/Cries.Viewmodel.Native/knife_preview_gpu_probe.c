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
static unsigned checks,original_draws;static int healthy=1,break_restore;static GLuint host_vao;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static CvExecutableIdentity identity;
static void APIENTRY checked_bind(GLuint vao){if(break_restore&&vao==host_vao)return;((PFNGLBINDVERTEXARRAYPROC)(void*)wglGetProcAddress("glBindVertexArray"))(vao);}
static void *reset_proc(const char *name){if(!strcmp(name,"glBindVertexArray"))return (void*)checked_bind;PROC p=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);if(!p)p=wglGetProcAddress(name);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
static int owned_healthy(CvObserver *o){return o&&healthy;}
static int owned_identity(CvObserver *o,uint64_t thread,uint32_t program,void *out,size_t bytes){(void)o;(void)thread;(void)program;if(bytes!=sizeof(identity))return 0;memcpy(out,&identity,bytes);return 1;}
static int owned_legacy(CvObserver *o,uint64_t t,uint64_t g){(void)o;(void)t;(void)g;return 1;}
static HWND owned_foreground(void){return (HWND)(uintptr_t)1;}
static DWORD owned_foreground_pid(HWND window,DWORD *pid){(void)window;*pid=GetCurrentProcessId();return GetCurrentThreadId();}
static uint64_t zero_deadline(void){return 0;}
typedef struct {uint64_t handle,generation;CvResetGl gl;CvResetCaps caps;} ResetContext;
typedef struct {int application_ready,application_candidate,training_qualified,source;ResetContext *context;CvExecutableIdentity executable;CvDrawRequest request;} ResetDraw;
static SRWLOCK gate=SRWLOCK_INIT;static CvObserver *observer=(CvObserver*)(uintptr_t)1;static unsigned submission_depth=1;
static volatile LONG active_calls=1,application_faulted,knife_async_unsafe;static volatile LONG64 submission_recursive;
static struct {unsigned active;} context_factory;static struct {unsigned unwrapped_symbols,pointer_conflicts,context_mismatches;} report;
static HGLRC(WINAPI *actual_current)(void)=wglGetCurrentContext;
static uint64_t thread_id(void){return GetCurrentThreadId();}static void lose_history(void){healthy=0;}
static ResetContext *test_context;static ResetContext *reset_context(const CvExecutableIdentity *e){(void)e;return test_context;}
static void application_dispatch_core(ResetDraw *draw,CvDrawDispatch dispatch,void *argument,GLsizei *count){(void)draw;(void)count;dispatch(argument);}
#define CvObserverHealthy owned_healthy
#define CvObserverExecutableIdentity owned_identity
#define CvObserverLegacyContext owned_legacy
#define CvProgramAuditTextureDeadline zero_deadline
#define CvProgramAuditTrimDeadline zero_deadline
#define CvProgramAuditCensusDeadline zero_deadline
#define GetForegroundWindow owned_foreground
#define GetWindowThreadProcessId owned_foreground_pid
#include "producer-knife-preview.c.inc"
#undef GetForegroundWindow
#undef GetWindowThreadProcessId
static void unhex(const char *text,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned v=0;sscanf(text+i*2,"%2x",&v);out[i]=(unsigned char)v;}}
static GLuint shader(GLenum type,const char *text){PFNGLCREATESHADERPROC create=reset_proc("glCreateShader");PFNGLSHADERSOURCEPROC source=reset_proc("glShaderSource");PFNGLCOMPILESHADERPROC compile=reset_proc("glCompileShader");PFNGLGETSHADERIVPROC get=reset_proc("glGetShaderiv");GLuint s=create(type);CHECK(s);source(s,1,&text,NULL);compile(s);GLint okay=0;get(s,GL_COMPILE_STATUS,&okay);CHECK(okay);return s;}
static void original(void *argument){(void)argument;original_draws++;glDrawElements(GL_TRIANGLES,3939,GL_UNSIGNED_SHORT,NULL);}
typedef struct {GLint integer[12];GLint64 range[2];GLboolean cull;float vp[16];} State;
static void state(State *s,ResetDraw *d){memset(s,0,sizeof(*s));const GLenum q[]={GL_CURRENT_PROGRAM,GL_VERTEX_ARRAY_BINDING,GL_UNIFORM_BUFFER_BINDING,GL_ARRAY_BUFFER_BINDING,GL_ELEMENT_ARRAY_BUFFER_BINDING,GL_DRAW_FRAMEBUFFER_BINDING,GL_READ_FRAMEBUFFER_BINDING,GL_DEPTH_FUNC,GL_DEPTH_WRITEMASK,GL_FRONT_FACE};for(unsigned i=0;i<10;i++)glGetIntegerv(q[i],s->integer+i);((PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"))(GL_UNIFORM_BUFFER_BINDING,7,s->integer+10);((PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"))(GL_UNIFORM_BUFFER_START,7,s->range);((PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"))(GL_UNIFORM_BUFFER_SIZE,7,s->range+1);s->cull=glIsEnabled(GL_CULL_FACE);for(unsigned i=0;i<4;i++)test_context->gl.uniform_f(identity.identity.program,d->request.locations[i],s->vp+4*i);}
static void execute(ResetDraw *d,unsigned char *image){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);original_draws=0;knife_preview_prepare(d,GL_TRIANGLES,3939,GL_UNSIGNED_SHORT,NULL,0);GLsizei count=3939;if(!knife_preview_dispatch(d,original,NULL,&count))application_dispatch_core(d,original,NULL,&count);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,image);}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);if(argc>2)return 2;
 CHECK(CvSkinDirectGlInit(reset_proc));WNDCLASSA wc={0};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleA(NULL);wc.lpszClassName="CriesOwnedKnifeHost";CHECK(RegisterClassA(&wc));HWND window=CreateWindowExA(0,wc.lpszClassName,"Owned knife host",WS_POPUP,-32000,-32000,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);HDC dc=GetDC(window);PIXELFORMATDESCRIPTOR pf={0};pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;pf.cDepthBits=24;pf.cStencilBits=8;int pixel=ChoosePixelFormat(dc,&pf);CHECK(pixel&&SetPixelFormat(dc,pixel,&pf));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 GLuint vertex=shader(GL_VERTEX_SHADER,"#version 450\nin vec3 in_POSITION0;in vec2 in_TEXCOORD0;uniform vec4 hlslcc_mtx4x4unity_ObjectToWorld[4];uniform vec4 hlslcc_mtx4x4unity_MatrixVP[4];out vec2 uv;void main(){uv=in_TEXCOORD0;gl_Position=mat4(hlslcc_mtx4x4unity_MatrixVP[0],hlslcc_mtx4x4unity_MatrixVP[1],hlslcc_mtx4x4unity_MatrixVP[2],hlslcc_mtx4x4unity_MatrixVP[3])*mat4(hlslcc_mtx4x4unity_ObjectToWorld[0],hlslcc_mtx4x4unity_ObjectToWorld[1],hlslcc_mtx4x4unity_ObjectToWorld[2],hlslcc_mtx4x4unity_ObjectToWorld[3])*vec4(in_POSITION0,1);}");
 GLuint fragment=shader(GL_FRAGMENT_SHADER,"#version 450\nin vec2 uv;out vec4 pixel;void main(){pixel=vec4(.15+uv.x*.03,.2+uv.y*.03,.3,1);}");
 GLuint program=((PFNGLCREATEPROGRAMPROC)reset_proc("glCreateProgram"))();((PFNGLATTACHSHADERPROC)reset_proc("glAttachShader"))(program,vertex);((PFNGLATTACHSHADERPROC)reset_proc("glAttachShader"))(program,fragment);((PFNGLLINKPROGRAMPROC)reset_proc("glLinkProgram"))(program);GLint linked=0;((PFNGLGETPROGRAMIVPROC)reset_proc("glGetProgramiv"))(program,GL_LINK_STATUS,&linked);CHECK(linked);((PFNGLUSEPROGRAMPROC)reset_proc("glUseProgram"))(program);
 unsigned char geometry[33716]={0};if(argc==2){FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(geometry,1,sizeof(geometry),f)==sizeof(geometry)&&fgetc(f)==EOF);CHECK(!fclose(f));}else{float *v=(float*)geometry;for(unsigned i=0;i<898;i++){v[5*i]=(float)(i%7)/100;v[5*i+1]=(float)(i%11)/100;v[5*i+2]=0;v[5*i+3]=v[5*i+4]=.5f;}uint32_t *index=(uint32_t*)(geometry+17960);for(unsigned i=0;i<3939;i++)index[i]=i%898;}
 uint16_t index[3939];for(unsigned i=0;i<3939;i++){uint32_t n;memcpy(&n,geometry+17960+i*4,4);CHECK(n<898);index[i]=(uint16_t)n;}
 PFNGLGENVERTEXARRAYSPROC gen_vao=reset_proc("glGenVertexArrays");PFNGLBINDVERTEXARRAYPROC bind_vao=reset_proc("glBindVertexArray");gen_vao(1,&host_vao);bind_vao(host_vao);GLuint buffers[2];((PFNGLGENBUFFERSPROC)reset_proc("glGenBuffers"))(2,buffers);PFNGLBINDBUFFERPROC bind=reset_proc("glBindBuffer");PFNGLBUFFERDATAPROC upload=reset_proc("glBufferData");bind(GL_ARRAY_BUFFER,buffers[0]);upload(GL_ARRAY_BUFFER,17960,geometry,GL_STATIC_DRAW);bind(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);upload(GL_ELEMENT_ARRAY_BUFFER,sizeof(index),index,GL_STATIC_DRAW);
 PFNGLGETATTRIBLOCATIONPROC attribute=reset_proc("glGetAttribLocation");PFNGLVERTEXATTRIBPOINTERPROC format=reset_proc("glVertexAttribPointer");PFNGLENABLEVERTEXATTRIBARRAYPROC enable=reset_proc("glEnableVertexAttribArray");GLint position=attribute(program,"in_POSITION0"),uv=attribute(program,"in_TEXCOORD0");CHECK(position>=0&&uv>=0);enable((GLuint)position);format((GLuint)position,3,GL_FLOAT,GL_FALSE,20,NULL);enable((GLuint)uv);format((GLuint)uv,2,GL_FLOAT,GL_FALSE,20,(void*)(uintptr_t)12);
 ResetContext c={0};c.handle=(uint64_t)(uintptr_t)context;c.generation=11;c.caps.major=4;c.caps.minor=5;c.gl.integer=glGetIntegerv;c.gl.enabled=glIsEnabled;c.gl.uniform_location=reset_proc("glGetUniformLocation");c.gl.uniform_f=reset_proc("glGetUniformfv");identity.identity=(CvProgramIdentity){11,4,2,3,program,0};unhex("e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",identity.vertex);unhex("0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",identity.fragment);
 ResetDraw d={0};test_context=&c;d.application_ready=d.application_candidate=d.training_qualified=1;d.source=0;d.context=NULL;d.request.facts.role=CV_WEAPON;d.executable=identity;d.request.program=program;
 const float world[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},vp[16]={4,0,0,0,0,4,0,0,0,0,.1f,0,.1f,.1f,0,1};PFNGLUNIFORM4FVPROC uniform=reset_proc("glUniform4fv");for(unsigned i=0;i<4;i++){char name[80];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_ObjectToWorld[%u]",i);GLint at=c.gl.uniform_location(program,name);CHECK(at>=0);uniform(at,1,world+4*i);snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);d.request.locations[i]=c.gl.uniform_location(program,name);CHECK(d.request.locations[i]>=0);uniform(d.request.locations[i],1,vp+4*i);}
 wchar_t channel[100],name[160];swprintf(channel,100,L"Local\\CriesOwnedKnifeGpu-%lu",GetCurrentProcessId());swprintf(name,160,L"%ls-knife-preview",channel);HANDLE mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,128,name);CHECK(mapping);unsigned char *control=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,128);CHECK(control);uint32_t header[4]={CV_KNIFE_PREVIEW_MAGIC,1,GetCurrentProcessId(),128};memcpy(control,header,16);*(uint32_t*)(control+32)=2;*(uint32_t*)(control+36)=1;*(uint32_t*)(control+40)=GetCurrentProcessId();*(uint64_t*)(control+24)=1;CvKnifePreviewInitialize(channel,GetCurrentProcessId());
 glViewport(0,0,64,64);glDisable(GL_MULTISAMPLE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glClearColor(.03f,.04f,.05f,1);unsigned char baseline[64*64*4],actual[64*64*4];State before,after;
 execute(&d,baseline);CHECK(original_draws==1);*(uint64_t*)(control+16)=GetTickCount64()+12500;
 identity.vertex[0]^=1;d.executable=identity;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));identity.vertex[0]^=1;d.executable=identity;
 identity.identity.pending_delete=1;d.executable=identity;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));identity.identity.pending_delete=0;d.executable=identity;d.source=1;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));d.source=0;d.request.facts.role=CV_ARMS;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));d.request.facts.role=CV_WEAPON;knife_async_unsafe=1;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));knife_async_unsafe=0;
 state(&before,&d);execute(&d,actual);state(&after,&d);CHECK(!memcmp(&before,&after,sizeof(before)));
 if(argc==2){CHECK(original_draws==0&&knife_mesh&&memcmp(baseline,actual,sizeof(actual)));*(uint64_t*)(control+16)=GetTickCount64()-1;execute(&d,actual);CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));*(uint64_t*)(control+16)=GetTickCount64()+12500;break_restore=1;execute(&d,actual);CHECK(original_draws==0&&application_faulted&&!healthy);break_restore=0;bind_vao(host_vao);healthy=1;application_faulted=0;}else CHECK(original_draws==1&&!memcmp(baseline,actual,sizeof(actual)));
 if(knife_mesh){CHECK(CvSkinPreviewDestroy(knife_mesh));knife_mesh=NULL;}CHECK(glGetError()==GL_NO_ERROR);
 printf("{\"knifeProducerGpuChecks\":%u,\"privateGeometryPositiveBranch\":%s,\"originalFallbackPixelsExact\":true,\"partialRestoreNeverRedrawsOriginal\":%s,\"scope\":\"Owned fake-identity host adapter, not game admission\",\"runtimeInstalled\":false}\n",checks,argc==2?"true":"false",argc==2?"true":"null");return 0;
}
