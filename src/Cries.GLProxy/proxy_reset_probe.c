#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "owned_reset_shaders.h"
#include "producer.h"
#define W 160
#define H 120
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s error=%lu\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
#ifdef CV_CORE_PROFILE_FIXTURE_PROBE
#define CV_FIXTURE_WGL_PROFILE WGL_CONTEXT_CORE_PROFILE_BIT_ARB
#else
#define CV_FIXTURE_WGL_PROFILE WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB
#endif
static unsigned passed;static HMODULE proxy;static PROC(WINAPI *extension)(LPCSTR);
static const char scene_vertex[]="#version 330\nin vec3 position;uniform vec4 hlslcc_mtx4x4unity_MatrixVP[4];void main(){gl_Position=hlslcc_mtx4x4unity_MatrixVP[0]*position.x+hlslcc_mtx4x4unity_MatrixVP[1]*position.y+hlslcc_mtx4x4unity_MatrixVP[2]*position.z+hlslcc_mtx4x4unity_MatrixVP[3];}";
#ifdef CV_APPLICATION_FIXTURE_PROBE
static const char scene_fragment[]="#version 330\nuniform vec4 tint;out vec4 color;void main(){color=tint;}";
#else
static const char scene_fragment[]="#version 330\nout vec4 color;void main(){color=vec4(.2,.4,.8,1);}";
#endif
static LONG WINAPI fixture_fault(EXCEPTION_POINTERS *info){
 EXCEPTION_RECORD *e=info->ExceptionRecord;HMODULE module=NULL;
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)e->ExceptionAddress,&module);
 fprintf(stderr,"OWNED_RESET_FAULT code=%lx module=%p rva=%llx access=%llu address=%p rsp=%llx rcx=%llx rdx=%llx r8=%llx r9=%llx\n",(unsigned long)e->ExceptionCode,(void*)module,(unsigned long long)((uintptr_t)e->ExceptionAddress-(uintptr_t)module),(unsigned long long)(e->NumberParameters?e->ExceptionInformation[0]:0),(void*)(e->NumberParameters>1?e->ExceptionInformation[1]:0),(unsigned long long)info->ContextRecord->Rsp,(unsigned long long)info->ContextRecord->Rcx,(unsigned long long)info->ContextRecord->Rdx,(unsigned long long)info->ContextRecord->R8,(unsigned long long)info->ContextRecord->R9);
 MEMORY_BASIC_INFORMATION memory;uintptr_t stack=(uintptr_t)info->ContextRecord->Rsp;if(VirtualQuery((void*)stack,&memory,sizeof(memory))==sizeof(memory)){for(unsigned i=0;i<40&&stack+(i+1)*8<=(uintptr_t)memory.BaseAddress+memory.RegionSize;i++){
  uintptr_t address=((uintptr_t*)stack)[i];HMODULE parent=NULL;wchar_t path[MAX_PATH]={0};if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)address,&parent)){GetModuleFileNameW(parent,path,MAX_PATH);fprintf(stderr,"STACK %u %ls +%llx\n",i,path,(unsigned long long)(address-(uintptr_t)parent));}
 }}
 return EXCEPTION_EXECUTE_HANDLER;
}
static void *base(const char *name){FARPROC p=GetProcAddress(proxy,name);CHECK(p);return (void*)p;}
static void *glproc(const char *name){PROC p=extension(name);CHECK(p&&p!=(PROC)1&&p!=(PROC)2&&p!=(PROC)3&&p!=(PROC)-1);return (void*)p;}
static HGLRC fixture_context(HDC dc,HGLRC(WINAPI *legacy)(HDC),PFNWGLCREATECONTEXTATTRIBSARBPROC modern,const int *attributes){
#ifdef CV_LEGACY_PROFILE_FIXTURE_PROBE
 (void)modern;(void)attributes;return legacy(dc);
#else
 (void)legacy;return modern(dc,NULL,attributes);
#endif
}
#define GLBASE(result,name,args) static result(APIENTRY *name)args
GLBASE(void,Viewport,(GLint,GLint,GLsizei,GLsizei));GLBASE(void,Scissor,(GLint,GLint,GLsizei,GLsizei));GLBASE(void,Enable,(GLenum));GLBASE(void,Disable,(GLenum));GLBASE(void,DepthMask,(GLboolean));GLBASE(void,DepthFunc,(GLenum));GLBASE(void,ColorMask,(GLboolean,GLboolean,GLboolean,GLboolean));GLBASE(void,ClearDepth,(GLdouble));GLBASE(void,Clear,(GLbitfield));GLBASE(void,EnableClientState,(GLenum));GLBASE(void,VertexPointer,(GLint,GLenum,GLsizei,const void*));GLBASE(void,DrawArrays,(GLenum,GLint,GLsizei));GLBASE(void,DrawElements,(GLenum,GLsizei,GLenum,const void*));GLBASE(GLenum,GetError,(void));
static PFNGLCREATESHADERPROC CreateShader;static PFNGLSHADERSOURCEPROC ShaderSource;static PFNGLCOMPILESHADERPROC CompileShader;static PFNGLGETSHADERIVPROC GetShaderiv;static PFNGLCREATEPROGRAMPROC CreateProgram;static PFNGLATTACHSHADERPROC AttachShader;static PFNGLLINKPROGRAMPROC LinkProgram;static PFNGLGETPROGRAMIVPROC GetProgramiv;static PFNGLUSEPROGRAMPROC UseProgram;static PFNGLGETACTIVEUNIFORMPROC GetActiveUniform;static PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;static PFNGLUNIFORM4FVPROC Uniform4fv;static PFNGLGETATTRIBLOCATIONPROC GetAttribLocation;static PFNGLGENBUFFERSPROC GenBuffers;static PFNGLBINDBUFFERPROC BindBuffer;static PFNGLBUFFERDATAPROC BufferData;static PFNGLBUFFERSUBDATAPROC BufferSubData;static PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer;static PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray;static PFNGLGENVERTEXARRAYSPROC GenVertexArrays;static PFNGLBINDVERTEXARRAYPROC BindVertexArray;static PFNGLBINDFRAMEBUFFERPROC BindFramebuffer;
typedef struct {uint32_t abi,enabled,read_only,blocked;uint64_t source_draws,packet_reads,rejected,calibrations,cache_hits,coverage_events,refused_contexts;} ResetReport;
static int(*get_report)(void*,size_t);static GLuint scene,reset,buffers[3],vaos[2];static HDC dc;
static ResetReport status(void){ResetReport r;CHECK(get_report(&r,sizeof(r)));return r;}
static void health(const char *stage){
 int(*get)(CvProducerReport*,size_t)=(int(*)(CvProducerReport*,size_t))base("CvProducerReportGet");CvProducerReport p;CHECK(get(&p,sizeof(p)));
 fprintf(stderr,"HEALTH %s lost=%u coverage=%u calls=%llu draws=%llu contexts=%llu mismatch=%llu conflict=%llu unwrapped=%llu overlap=%llu\n",stage,p.history_lost,p.coverage_incomplete,(unsigned long long)p.calls,(unsigned long long)p.draw_calls,(unsigned long long)p.created_contexts,(unsigned long long)p.context_mismatches,(unsigned long long)p.pointer_conflicts,(unsigned long long)p.unwrapped_symbols,(unsigned long long)p.overlapping_calls);
 if(p.unwrapped_symbols){unsigned(*count)(void)=(unsigned(*)(void))base("CvProducerSymbolCount");int(*symbol)(unsigned,CvResolvedSymbol*,size_t)=(int(*)(unsigned,CvResolvedSymbol*,size_t))base("CvProducerSymbolGet");for(unsigned i=0;i<count();i++){CvResolvedSymbol s;CHECK(symbol(i,&s,sizeof(s)));fprintf(stderr,"SYMBOL %s\n",s.name);}}
}
static GLuint program(const char *vertex,const char *fragment){
 GLuint vs=CreateShader(GL_VERTEX_SHADER),fs=CreateShader(GL_FRAGMENT_SHADER);ShaderSource(vs,1,&vertex,NULL);ShaderSource(fs,1,&fragment,NULL);CompileShader(vs);CompileShader(fs);GLint ok=0;GetShaderiv(vs,GL_COMPILE_STATUS,&ok);CHECK(ok);GetShaderiv(fs,GL_COMPILE_STATUS,&ok);CHECK(ok);GLuint p=CreateProgram();AttachShader(p,vs);AttachShader(p,fs);LinkProgram(p);GetProgramiv(p,GL_LINK_STATUS,&ok);CHECK(ok);
 GLint count=0;GetProgramiv(p,GL_ACTIVE_UNIFORMS,&count);for(GLint i=0;i<count;i++){char name[128]={0};GLsizei n=0;GLint size=0;GLenum type=0;GetActiveUniform(p,i,sizeof(name),&n,&size,&type,name);}return p;
}
static void matrix(GLuint p,const char *name,const float *values){
 for(unsigned i=0;i<4;i++){char element[128];snprintf(element,sizeof(element),"%s[%u]",name,i);GLint location=GetUniformLocation(p,element);CHECK(location>=0);Uniform4fv(location,1,values+i*4);}
}
static void frame(unsigned variation){
 float world[16]={0},vp[16]={0};for(unsigned i=0;i<16;i++)world[i]=i%5==0?1:0;
 BindFramebuffer(GL_FRAMEBUFFER,0);Viewport(0,0,variation==3?W+1:W,H);Disable(GL_SCISSOR_TEST);Enable(GL_DEPTH_TEST);DepthMask(GL_TRUE);DepthFunc(GL_LEQUAL);ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);ClearDepth(.2);Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
#ifndef CV_APPLICATION_FIXTURE_PROBE
 Scissor(0,0,W,H);
#endif
 UseProgram(scene);BindVertexArray(vaos[0]);BindBuffer(GL_ARRAY_BUFFER,buffers[2]);
 vp[0]=1.2990381f;vp[5]=1.7320508f;vp[10]=-1.002002f;vp[11]=-1;vp[14]=-.2002002f;matrix(scene,"hlslcc_mtx4x4unity_MatrixVP",vp);DrawArrays(GL_TRIANGLES,0,3);
 UseProgram(reset);BindVertexArray(vaos[1]);BindBuffer(GL_ARRAY_BUFFER,buffers[0]);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);
 matrix(reset,"hlslcc_mtx4x4unity_ObjectToWorld",world);memset(vp,0,sizeof(vp));vp[0]=vp[5]=2;vp[10]=-.01980198f;vp[12]=vp[13]=-1;vp[14]=-.980198f;vp[15]=1;matrix(reset,"hlslcc_mtx4x4unity_MatrixVP",vp);
 DepthFunc(GL_ALWAYS);ColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
 if(variation==1){Scissor(0,0,W-1,H);Enable(GL_SCISSOR_TEST);}
 float x=variation==2?.1f:0.f;BufferSubData(GL_ARRAY_BUFFER,0,sizeof(x),&x);
 SetLastError(623);DrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,NULL);CHECK(GetLastError()==623&&GetError()==GL_NO_ERROR);CHECK(SwapBuffers(dc));
}
#ifdef CV_APPLICATION_FIXTURE_PROBE
#include "application-fixture-tests.c.inc"
#endif
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);SetUnhandledExceptionFilter(fixture_fault);fprintf(stderr,"OWNED_RESET_PHASE module load\n");
 proxy=LoadLibraryW(L"opengl32.dll");CHECK(proxy);get_report=(int(*)(void*,size_t))base("CvProducerResetReportGet");ResetReport invalid;CHECK(!get_report(NULL,sizeof(invalid))&&!get_report(&invalid,sizeof(invalid)-1));
#ifdef CV_APPLICATION_FIXTURE_PROBE
 application_fixture_configure();
#endif
 typedef HGLRC(WINAPI *Create)(HDC);typedef BOOL(WINAPI *Make)(HDC,HGLRC);typedef BOOL(WINAPI *Delete)(HGLRC);
 Create create=(Create)base("wglCreateContext");Make make=(Make)base("wglMakeCurrent");Delete destroy=(Delete)base("wglDeleteContext");extension=(PROC(WINAPI*)(LPCSTR))base("wglGetProcAddress");
 fprintf(stderr,"OWNED_RESET_PHASE window setup\n");HWND window=CreateWindowExA(0,"STATIC","Cries owned proxy reset route",WS_POPUP,-32000,-32000,W,H,NULL,NULL,GetModuleHandleW(NULL),NULL);CHECK(window);dc=GetDC(window);CHECK(dc);PIXELFORMATDESCRIPTOR f={0};f.nSize=sizeof(f);f.nVersion=1;f.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;f.iPixelType=PFD_TYPE_RGBA;f.cColorBits=24;f.cDepthBits=24;fprintf(stderr,"OWNED_RESET_PHASE choose pixel\n");int pixel=ChoosePixelFormat(dc,&f);CHECK(pixel&&SetPixelFormat(dc,pixel,&f));fprintf(stderr,"OWNED_RESET_PHASE create bootstrap\n");HGLRC bootstrap=create(dc);CHECK(bootstrap&&make(dc,bootstrap));
 fprintf(stderr,"OWNED_RESET_PHASE before context create\n");PFNWGLCREATECONTEXTATTRIBSARBPROC compatible=(PFNWGLCREATECONTEXTATTRIBSARBPROC)glproc("wglCreateContextAttribsARB");const int attrs[]={WGL_CONTEXT_MAJOR_VERSION_ARB,4,WGL_CONTEXT_MINOR_VERSION_ARB,5,WGL_CONTEXT_PROFILE_MASK_ARB,CV_FIXTURE_WGL_PROFILE,0};HGLRC context=fixture_context(dc,create,compatible,attrs);CHECK(context);CHECK(make(dc,context)&&destroy(bootstrap));
#ifdef CV_PBUFFER_FIXTURE_PROBE
 HDC window_dc=dc;PFNWGLCHOOSEPIXELFORMATARBPROC choose_pb=(PFNWGLCHOOSEPIXELFORMATARBPROC)glproc("wglChoosePixelFormatARB");PFNWGLCREATEPBUFFERARBPROC create_pb=(PFNWGLCREATEPBUFFERARBPROC)glproc("wglCreatePbufferARB");PFNWGLGETPBUFFERDCARBPROC get_pb=(PFNWGLGETPBUFFERDCARBPROC)glproc("wglGetPbufferDCARB");PFNWGLRELEASEPBUFFERDCARBPROC release_pb=(PFNWGLRELEASEPBUFFERDCARBPROC)glproc("wglReleasePbufferDCARB");PFNWGLDESTROYPBUFFERARBPROC destroy_pb=(PFNWGLDESTROYPBUFFERARBPROC)glproc("wglDestroyPbufferARB");
 const int pb_format[]={WGL_DRAW_TO_PBUFFER_ARB,1,WGL_SUPPORT_OPENGL_ARB,1,WGL_PIXEL_TYPE_ARB,WGL_TYPE_RGBA_ARB,WGL_COLOR_BITS_ARB,24,WGL_DEPTH_BITS_ARB,24,0};int selected=0;UINT formats=0;CHECK(choose_pb(window_dc,pb_format,NULL,1,&selected,&formats)&&formats&&selected);int pb_attributes[]={0};HPBUFFERARB pb=create_pb(window_dc,selected,W,H,pb_attributes);CHECK(pb);dc=get_pb(pb);CHECK(dc);RECT pb_client={0};HWND pb_window=WindowFromDC(dc);if(pb_window)GetClientRect(pb_window,&pb_client);fprintf(stderr,"PBUFFER nativeWindow=%p client=%ld,%ld actual=%d,%d\n",(void*)pb_window,pb_client.right,pb_client.bottom,W,H);HGLRC pb_context=fixture_context(dc,create,compatible,attrs);CHECK(pb_context&&make(dc,pb_context)&&destroy(context));context=pb_context;PASS("real WGL pbuffer lifecycle and current drawable are observed");
#endif
#define LOAD_BASE(name) name=(__typeof__(name))base("gl" #name)
 LOAD_BASE(Viewport);LOAD_BASE(Scissor);LOAD_BASE(Enable);LOAD_BASE(Disable);LOAD_BASE(DepthMask);LOAD_BASE(DepthFunc);LOAD_BASE(ColorMask);LOAD_BASE(ClearDepth);LOAD_BASE(Clear);LOAD_BASE(EnableClientState);LOAD_BASE(VertexPointer);LOAD_BASE(DrawArrays);LOAD_BASE(DrawElements);LOAD_BASE(GetError);
#undef LOAD_BASE
#define LOAD(name) name=(__typeof__(name))glproc("gl" #name)
 LOAD(CreateShader);LOAD(ShaderSource);LOAD(CompileShader);LOAD(GetShaderiv);LOAD(CreateProgram);LOAD(AttachShader);LOAD(LinkProgram);LOAD(GetProgramiv);LOAD(UseProgram);LOAD(GetActiveUniform);LOAD(GetUniformLocation);LOAD(Uniform4fv);LOAD(GetAttribLocation);LOAD(GenBuffers);LOAD(BindBuffer);LOAD(BufferData);LOAD(BufferSubData);LOAD(VertexAttribPointer);LOAD(EnableVertexAttribArray);LOAD(GenVertexArrays);LOAD(BindVertexArray);LOAD(BindFramebuffer);
#undef LOAD
#ifdef CV_LEGACY_PROFILE_FIXTURE_PROBE
 /* Match the actual BS4 resolver trace: no core framebuffer bind is invoked. */
 BindFramebuffer=(__typeof__(BindFramebuffer))glproc("glBindFramebufferEXT");
#endif
 fprintf(stderr,"OWNED_RESET_PHASE functions loaded\n");CHECK(status().abi==1&&status().enabled&&status().read_only&&!status().blocked);PASS("proxy lazy initialization enables read-only reset route without application flags");
 scene=program(scene_vertex,scene_fragment);reset=program(owned_reset_vertex,owned_reset_fragment);PASS("actual linked scene and exact reviewed reset sources flow through proxy compile/link observation");
 GenVertexArrays(2,vaos);GenBuffers(3,buffers);BindVertexArray(vaos[0]);BindBuffer(GL_ARRAY_BUFFER,buffers[2]);const float triangle[]={-.5f,-.5f,-1,.5f,-.5f,-1,0,.5f,-1};BufferData(GL_ARRAY_BUFFER,sizeof(triangle),triangle,GL_STATIC_DRAW);GLint scene_position=GetAttribLocation(scene,"position");CHECK(scene_position>=0);VertexAttribPointer(scene_position,3,GL_FLOAT,GL_FALSE,0,NULL);EnableVertexAttribArray(scene_position);
 BindVertexArray(vaos[1]);BindBuffer(GL_ARRAY_BUFFER,buffers[0]);unsigned char vertices[6336]={0};const float positions[]={0,0,-100,0,1,-100,1,1,-100,1,0,-100};for(unsigned i=0;i<4;i++)memcpy(vertices+i*88,positions+i*3,12);BufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_DYNAMIC_DRAW);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);const GLushort indices[]={0,1,2,0,2,3};BufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_DYNAMIC_DRAW);GLint position=GetAttribLocation(reset,"in_POSITION0");CHECK(position>=0);VertexAttribPointer(position,3,GL_FLOAT,GL_FALSE,88,NULL);EnableVertexAttribArray(position);
#ifdef CV_APPLICATION_FIXTURE_PROBE
 health("owned application ready");frame(0);
#ifdef CV_CORE_PROFILE_FIXTURE_PROBE
 CHECK(GetError()==GL_NO_ERROR);PASS("verified core-profile draw and reset introduce no invalid legacy GL queries");
#endif
 application_fixture_cases();CHECK(make(NULL,NULL)&&destroy(context));
#ifdef CV_PBUFFER_FIXTURE_PROBE
 CHECK(release_pb(pb,dc)==1&&destroy_pb(pb));ReleaseDC(window,window_dc);
#else
 ReleaseDC(window,dc);
#endif
 CHECK(DestroyWindow(window));return 0;
#else
 health("before first frame");frame(0);health("after first frame");ResetReport a=status();fprintf(stderr,"RESET_INITIAL source=%llu packets=%llu reject=%llu cal=%llu hits=%llu coverage=%llu refused=%llu\n",(unsigned long long)a.source_draws,(unsigned long long)a.packet_reads,(unsigned long long)a.rejected,(unsigned long long)a.calibrations,(unsigned long long)a.cache_hits,(unsigned long long)a.coverage_events,(unsigned long long)a.refused_contexts);
 CHECK(a.source_draws==1&&a.packet_reads==1&&!a.rejected&&a.calibrations==1&&a.cache_hits==1&&a.coverage_events==1);PASS("actual original reset draw is followed by one GPU calibration and observed coverage event");
#ifdef CV_CORE_PROFILE_FIXTURE_PROBE
 CHECK(GetError()==GL_NO_ERROR);PASS("verified core-profile reset introduces no invalid legacy GL queries");
#endif
 frame(0);a=status();CHECK(a.source_draws==2&&a.calibrations==1&&a.cache_hits==2&&a.coverage_events==2);PASS("next actual frame rechecks current packet and reuses calibration without full depth readback");
 frame(1);a=status();CHECK(a.source_draws==3&&a.calibrations==1&&a.cache_hits==2&&a.coverage_events==2&&a.rejected==1);PASS("partial scissor cannot inherit prior full reset coverage through real draw wrapper");
 frame(2);a=status();CHECK(a.source_draws==4&&a.calibrations==1&&a.cache_hits==2&&a.coverage_events==2&&a.rejected==2);PASS("in-place actual GPU buffer upload is checked and malformed reset geometry refuses");
 frame(0);a=status();CHECK(a.calibrations==1&&a.cache_hits==3&&a.coverage_events==3&&!a.blocked&&!a.refused_contexts);PASS("restored actual geometry can reuse matching packet calibration in later frame");
 frame(3);a=status();CHECK(a.calibrations==1&&a.cache_hits==3&&a.coverage_events==3&&a.rejected==3);PASS("viewport extending outside actual drawable cannot claim a complete reset from undefined readback pixels");
 void(*stop)(void)=(void(*)(void))base("CvProducerStop");stop();ResetReport before=status();CHECK(!before.enabled);frame(0);a=status();CHECK(!a.enabled&&a.source_draws==before.source_draws&&a.calibrations==before.calibrations&&a.cache_hits==before.cache_hits);PASS("normal stop releases reset scopes and cached proxy calls continue original rendering only");
 CHECK(make(NULL,NULL)&&destroy(context));
#ifdef CV_PBUFFER_FIXTURE_PROBE
 CHECK(release_pb(pb,dc)==1&&destroy_pb(pb));ReleaseDC(window,window_dc);
#else
 ReleaseDC(window,dc);
#endif
 CHECK(DestroyWindow(window));
 printf("{\"passed\":%u,\"calibrations\":%llu,\"cacheHits\":%llu,\"coverageEvents\":%llu,\"rejected\":%llu,\"runtimeInstalled\":false,\"gameAccepted\":false,\"fovApplied\":false,\"scope\":\"Owned actual proxy draw to reset packet GPU calibration and cached observer pipeline\"}\n",passed,(unsigned long long)a.calibrations,(unsigned long long)a.cache_hits,(unsigned long long)a.coverage_events,(unsigned long long)a.rejected);return 0;
#endif
}
