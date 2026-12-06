#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#include "runtime_profile.h"
#define W 160
#define H 120
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s win32=%lu\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
static HMODULE module;
typedef struct {uint32_t abi,initialized,recording,error,exports,routed;uint64_t original_module;} ProxyStatus;
typedef int(*StatusFn)(ProxyStatus*,size_t);
typedef int(*ReportFn)(CvProducerReport*,size_t);
static StatusFn status;
static ReportFn report;
static void explain_report(const CvProducerReport *r){
 fprintf(stderr,"PROXY_DIAGNOSTIC calls=%llu draws=%llu swaps=%llu contexts=%llu lost=%u mismatch=%llu overlap=%llu unwrapped=%llu conflicts=%llu\n",(unsigned long long)r->calls,(unsigned long long)r->draw_calls,(unsigned long long)r->swap_calls,(unsigned long long)r->created_contexts,r->history_lost,(unsigned long long)r->context_mismatches,(unsigned long long)r->overlapping_calls,(unsigned long long)r->unwrapped_symbols,(unsigned long long)r->pointer_conflicts);
 typedef unsigned(*CountFn)(void);typedef int(*GetFn)(unsigned,CvResolvedSymbol*,size_t);
 CountFn count=(CountFn)(void*)GetProcAddress(module,"CvProducerSymbolCount");GetFn get=(GetFn)(void*)GetProcAddress(module,"CvProducerSymbolGet");
 CHECK(count&&get);for(unsigned i=0;i<count();i++){CvResolvedSymbol symbol;if(get(i,&symbol,sizeof(symbol)))fprintf(stderr,"RESOLVED kind=%u name=%s\n",symbol.kind,symbol.name);}
}
static void *proc(const char *name){FARPROC p=GetProcAddress(module,name);CHECK(p);return (void*)p;}
#define BASE(result,name,args) typedef result(APIENTRY *name##Fn)args;name##Fn name=(name##Fn)proc("gl" #name)
static const char vs_source[]="#version 130\nuniform vec4 vp[4];void main(){gl_Position=vp[0]*gl_Vertex.x+vp[1]*gl_Vertex.y+vp[2]*gl_Vertex.z+vp[3]*gl_Vertex.w;}";
static const char fs_source[]="#version 130\nuniform vec4 color;void main(){gl_FragColor=color;}";
int main(int argc,char **argv){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);CHECK(argc==2&&(!strcmp(argv[1],"baseline")||!strcmp(argv[1],"proxy")));int proxy=!strcmp(argv[1],"proxy");
 wchar_t system[MAX_PATH],loaded[MAX_PATH],application[MAX_PATH];UINT n=GetSystemDirectoryW(system,MAX_PATH);CHECK(n&&n+14<MAX_PATH);wcscat(system,L"\\opengl32.dll");
 DWORD length=GetModuleFileNameW(NULL,application,MAX_PATH);CHECK(length&&length<MAX_PATH);wchar_t *slash=wcsrchr(application,L'\\');CHECK(slash);slash[1]=0;CHECK(wcslen(application)+13<MAX_PATH);wcscat(application,L"opengl32.dll");
 module=proxy?LoadLibraryW(L"opengl32.dll"):LoadLibraryExW(system,NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);CHECK(module&&GetModuleFileNameW(module,loaded,MAX_PATH));CHECK(!_wcsicmp(loaded,proxy?application:system));PASS("actual selected module path matches isolated application proxy or absolute system baseline");
 ProxyStatus before={0};
 if(proxy){status=(StatusFn)proc("CvProxyReportGet");report=(ReportFn)proc("CvProducerReportGet");CHECK(status(&before,sizeof(before))&&before.abi==1&&!before.initialized&&!before.original_module&&!before.routed);CHECK(!status(NULL,sizeof(before))&&!status(&before,sizeof(before)-1));PASS("loading proxy does not initialize original OpenGL or observer in DllMain");
  int(*configure)(const CvObservedCatalog*,size_t)=(int(*)(const CvObservedCatalog*,size_t))(void*)GetProcAddress(module,"CvProxyOwnedFixtureConfigure");if(configure){CvObservedCatalog entry={0};entry.role=CV_WEAPON;entry.transform_accepted=1;entry.matrix_name="hlslcc_mtx4x4unity_MatrixVP";CHECK(!configure(&entry,1));PASS("owned-fixture admission refuses a different actual main executable before GL initialization");}
 }
 typedef HGLRC(WINAPI *CurrentFn)(void);CurrentFn current=(CurrentFn)proc("wglGetCurrentContext");SetLastError(613);CHECK(!current());DWORD first_error=GetLastError();
 CHECK((void*)GetProcAddress(module,(LPCSTR)(uintptr_t)351)==(void*)current);PASS("named and original ordinal exports select the same entry");
 if(proxy){ProxyStatus live;CHECK(status(&live,sizeof(live))&&live.initialized&&live.recording&&!live.error&&live.exports==368&&live.original_module!=(uint64_t)(uintptr_t)module);CHECK(GetModuleFileNameW((HMODULE)(uintptr_t)live.original_module,loaded,MAX_PATH)&&!_wcsicmp(loaded,system));PASS("first exported call lazily loads distinct verified System32 module and starts read-only producer");}
 if(proxy){int(*read)(CvProfileSnapshot*,size_t)=(int(*)(CvProfileSnapshot*,size_t))(void*)GetProcAddress(module,"CvProfileRead");int(*publish)(const CvSettings*,size_t,uint64_t)=(int(*)(const CvSettings*,size_t,uint64_t))(void*)GetProcAddress(module,"CvProfilePublish");if(read&&publish){CvProfileSnapshot snapshot;CvSettings enabled={1,.073f,-.073f,44,0};CHECK(read(&snapshot,sizeof(snapshot))&&publish(&enabled,sizeof(enabled),snapshot.revision));PASS("foreign process can publish requested settings without receiving source or mode admission");}}
 HWND window=CreateWindowExA(0,"STATIC","Cries owned OpenGL proxy fixture",WS_POPUP,-32000,-32000,W,H,NULL,NULL,GetModuleHandleW(NULL),NULL);CHECK(window);HDC dc=GetDC(window);CHECK(dc);
 PIXELFORMATDESCRIPTOR format={0};format.nSize=sizeof(format);format.nVersion=1;format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=24;format.cDepthBits=24;
 fprintf(stderr,"OWNED_PHASE before GDI ChoosePixelFormat\n");int pixel=ChoosePixelFormat(dc,&format);CHECK(pixel);fprintf(stderr,"OWNED_PHASE before GDI SetPixelFormat\n");CHECK(SetPixelFormat(dc,pixel,&format));fprintf(stderr,"OWNED_PHASE pixel format ready\n");
 typedef HGLRC(WINAPI *CreateFn)(HDC);typedef BOOL(WINAPI *MakeFn)(HDC,HGLRC);typedef BOOL(WINAPI *DeleteFn)(HGLRC);typedef PROC(WINAPI *ResolveFn)(LPCSTR);typedef BOOL(WINAPI *SwapLayerFn)(HDC,UINT);
 CreateFn create=(CreateFn)proc("wglCreateContext");MakeFn make=(MakeFn)proc("wglMakeCurrent");DeleteFn destroy=(DeleteFn)proc("wglDeleteContext");ResolveFn extension=(ResolveFn)proc("wglGetProcAddress");SwapLayerFn swap_layer=(SwapLayerFn)proc("wglSwapLayerBuffers");
 fprintf(stderr,"OWNED_PHASE before WGL create\n");HGLRC context=create(dc);CHECK(context);fprintf(stderr,"OWNED_PHASE before WGL make-current\n");CHECK(make(dc,context)&&current()==context);PASS("real WGL context creation current binding and pointer return cross proxy ABI");
 BASE(const GLubyte*,GetString,(GLenum));BASE(void,GetIntegerv,(GLenum,GLint*));BASE(void,GetDoublev,(GLenum,GLdouble*));BASE(void,GetFloatv,(GLenum,GLfloat*));BASE(GLenum,GetError,(void));
 CHECK(GetString(GL_VERSION)&&GetString(GL_RENDERER));GLint actual_viewport[4]={0};
 BASE(void,DepthRange,(GLclampd,GLclampd));DepthRange(.125,.875);GLdouble range[2]={-1,-1};GetDoublev(GL_DEPTH_RANGE,range);CHECK(range[0]==.125&&range[1]==.875);DepthRange(0,1);PASS("first-call double arguments and getter output retain exact ABI values");
 BASE(void,MatrixMode,(GLenum));BASE(void,LoadIdentity,(void));BASE(void,Frustum,(GLdouble,GLdouble,GLdouble,GLdouble,GLdouble,GLdouble));
 MatrixMode(GL_PROJECTION);LoadIdentity();Frustum(-.5,1.25,-.75,1.5,.25,160);GLfloat matrix[16]={0};GetFloatv(GL_PROJECTION_MATRIX,matrix);
 CHECK(fabsf(matrix[0]-2.f/7)<1e-6f&&fabsf(matrix[5]-2.f/9)<1e-6f&&fabsf(matrix[8]-3.f/7)<1e-6f&&fabsf(matrix[9]-1.f/3)<1e-6f&&matrix[11]==-1);PASS("six double arguments preserve XMM registers and stack parameters through lazy trampoline");
 PFNGLCREATESHADERPROC create_shader=(PFNGLCREATESHADERPROC)(void*)extension("glCreateShader");PFNGLSHADERSOURCEPROC shader_source=(PFNGLSHADERSOURCEPROC)(void*)extension("glShaderSource");PFNGLCOMPILESHADERPROC compile=(PFNGLCOMPILESHADERPROC)(void*)extension("glCompileShader");PFNGLGETSHADERIVPROC shader_info=(PFNGLGETSHADERIVPROC)(void*)extension("glGetShaderiv");PFNGLCREATEPROGRAMPROC create_program=(PFNGLCREATEPROGRAMPROC)(void*)extension("glCreateProgram");PFNGLATTACHSHADERPROC attach=(PFNGLATTACHSHADERPROC)(void*)extension("glAttachShader");PFNGLLINKPROGRAMPROC link=(PFNGLLINKPROGRAMPROC)(void*)extension("glLinkProgram");PFNGLGETPROGRAMIVPROC program_info=(PFNGLGETPROGRAMIVPROC)(void*)extension("glGetProgramiv");PFNGLUSEPROGRAMPROC use=(PFNGLUSEPROGRAMPROC)(void*)extension("glUseProgram");PFNGLGETUNIFORMLOCATIONPROC location=(PFNGLGETUNIFORMLOCATIONPROC)(void*)extension("glGetUniformLocation");PFNGLUNIFORM4FVPROC uniform=(PFNGLUNIFORM4FVPROC)(void*)extension("glUniform4fv");PFNGLUNIFORM4FPROC color=(PFNGLUNIFORM4FPROC)(void*)extension("glUniform4f");PFNGLGETUNIFORMFVPROC uniform_value=(PFNGLGETUNIFORMFVPROC)(void*)extension("glGetUniformfv");
 CHECK(create_shader&&shader_source&&compile&&shader_info&&create_program&&attach&&link&&program_info&&use&&location&&uniform&&color&&uniform_value);
 GLuint vs=create_shader(GL_VERTEX_SHADER),fs=create_shader(GL_FRAGMENT_SHADER);const GLchar *v=vs_source,*f=fs_source;shader_source(vs,1,&v,NULL);shader_source(fs,1,&f,NULL);compile(vs);compile(fs);GLint okay=0;shader_info(vs,GL_COMPILE_STATUS,&okay);CHECK(okay);shader_info(fs,GL_COMPILE_STATUS,&okay);CHECK(okay);
 GLuint program=create_program();attach(program,vs);attach(program,fs);link(program);program_info(program,GL_LINK_STATUS,&okay);CHECK(okay);use(program);PASS("extension pointers obtained through real wglGetProcAddress compile link and bind actual GLSL");
 float identity[16]={0};for(unsigned i=0;i<16;i++)identity[i]=i%5==0?1:0;for(unsigned i=0;i<4;i++){char name[16];snprintf(name,sizeof(name),"vp[%u]",i);GLint pos=location(program,name);CHECK(pos>=0);uniform(pos,1,identity+i*4);float got[4]={-2,-2,-2,-2};uniform_value(program,pos,got);CHECK(!memcmp(got,identity+i*4,sizeof(got)));}
 color(location(program,"color"),.2f,.4f,.8f,1);PASS("actual uniform array payload and mixed integer float registers retain exact values");
 BASE(void,Viewport,(GLint,GLint,GLsizei,GLsizei));BASE(void,ClearColor,(GLfloat,GLfloat,GLfloat,GLfloat));BASE(void,Clear,(GLbitfield));BASE(void,Disable,(GLenum));BASE(void,Enable,(GLenum));BASE(void,EnableClientState,(GLenum));BASE(void,DisableClientState,(GLenum));BASE(void,VertexPointer,(GLint,GLenum,GLsizei,const void*));BASE(void,DrawArrays,(GLenum,GLint,GLsizei));BASE(void,Finish,(void));BASE(void,ReadPixels,(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*));
 Viewport(0,0,W,H);GetIntegerv(GL_VIEWPORT,actual_viewport);CHECK(actual_viewport[2]==W&&actual_viewport[3]==H);Disable(GL_DEPTH_TEST);Disable(GL_BLEND);Disable(GL_DITHER);ClearColor(.06f,.07f,.08f,1);Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 const GLfloat triangle[9]={-.7f,-.6f,0,.7f,-.6f,0,0,.7f,0};EnableClientState(GL_VERTEX_ARRAY);VertexPointer(3,GL_FLOAT,0,triangle);DrawArrays(GL_TRIANGLES,0,3);DisableClientState(GL_VERTEX_ARRAY);Finish();
 unsigned char pixels[W*H*4];memset(pixels,0xcc,sizeof(pixels));ReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);CHECK(GetError()==GL_NO_ERROR&&pixels[(H/2*W+W/2)*4+2]>180);char filename[32];snprintf(filename,sizeof(filename),"%s.rgba",argv[1]);FILE *output=fopen(filename,"wb");CHECK(output&&fwrite(pixels,1,sizeof(pixels),output)==sizeof(pixels)&&!fclose(output));PASS("actual foreground triangle renders and complete raw framebuffer is retained for exact baseline comparison");
 CHECK(swap_layer(dc,WGL_SWAP_MAIN_PLANE));CvProducerReport count={0};if(proxy){CHECK(report(&count,sizeof(count)));if(count.history_lost||count.draw_calls!=1||count.swap_calls!=1||count.created_contexts!=1)explain_report(&count);CHECK(count.abi==1&&count.read_only&&!count.write_plans&&!count.history_lost&&count.draw_calls==1&&count.swap_calls==1&&count.created_contexts==1);PASS("real proxy calls reach producer lifecycle draw and extension observation without a host executable patch");}
 CHECK(SwapBuffers(dc));if(proxy){CvProducerReport second;CHECK(report(&second,sizeof(second)));if(second.history_lost||second.swap_calls!=count.swap_calls+1)explain_report(&second);CHECK(!second.history_lost&&!second.unwrapped_symbols&&second.swap_calls==count.swap_calls+1);PASS("actual GDI SwapBuffers reaches proxy wglSwapBuffers exactly once without patching the GDI import");}
 Enable(0xffffffffu);Viewport(0,0,W,H);CHECK(GetError()==GL_INVALID_ENUM&&GetError()==GL_NO_ERROR);PASS("preexisting driver error survives subsequent proxy calls until caller queries it");
 CHECK(make(NULL,NULL)&&destroy(context));ReleaseDC(window,dc);CHECK(DestroyWindow(window));CHECK(FreeLibrary(module));
 if(proxy){SetLastError(714);CHECK(!current()&&GetLastError()==714);PASS("cached forwarded function remains callable after caller FreeLibrary because proxy is pinned");}
 printf("{\"passed\":%u,\"proxy\":%s,\"firstCallLastError\":%lu,\"gdiReachedProxyWglSwap\":%s,\"runtimeInstalled\":false,\"fovApplied\":false,\"scope\":\"Owned actual OpenGL proxy loading and GPU forwarding; no BS4 game acceptance\"}\n",passed,proxy?"true":"false",(unsigned long)first_error,proxy?"true":"false");return 0;
}
