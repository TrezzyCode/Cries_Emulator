#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "submitted_transform.h"
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static PFNGLCREATESHADERPROC CreateShader;static PFNGLSHADERSOURCEPROC ShaderSource;
static PFNGLCOMPILESHADERPROC CompileShader;static PFNGLGETSHADERIVPROC GetShaderiv;
static PFNGLCREATEPROGRAMPROC CreateProgram;static PFNGLATTACHSHADERPROC AttachShader;
static PFNGLLINKPROGRAMPROC LinkProgram;static PFNGLGETPROGRAMIVPROC GetProgramiv;
static PFNGLUSEPROGRAMPROC UseProgram;static PFNGLGETACTIVEUNIFORMPROC GetActiveUniform;
static PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;static PFNGLUNIFORM4FVPROC Uniform4fv;
static PFNGLUNIFORM4FPROC Uniform4f;static PFNGLGETUNIFORMFVPROC GetUniformfv;
static PFNGLPROGRAMUNIFORM4FVPROC ProgramUniform4fv;static PFNGLDELETEPROGRAMPROC DeleteProgram;
static PFNGLGENFRAMEBUFFERSPROC GenFramebuffers;static PFNGLBINDFRAMEBUFFERPROC BindFramebuffer;
static PFNGLFRAMEBUFFERTEXTURE2DPROC FramebufferTexture2D;static PFNGLCHECKFRAMEBUFFERSTATUSPROC CheckFramebufferStatus;
static CvSubmittedTransform cache;static CvSubmittedSnapshot snapshot;
static CvSubmittedKey key={1,1,1,1,0};static uint64_t sequence=1;
static GLint loc[4];
static const char *names[4]={"hlslcc_mtx4x4unity_ObjectToWorld[0]","hlslcc_mtx4x4unity_ObjectToWorld[1]","hlslcc_mtx4x4unity_ObjectToWorld[2]","hlslcc_mtx4x4unity_ObjectToWorld[3]"};
static void *extension(const char *name){void *p=(void*)wglGetProcAddress(name);CHECK(p&&(uintptr_t)p>3&&(uintptr_t)p!=UINTPTR_MAX);return p;}
#define LOAD(x) do{*(void**)(&x)=extension("gl" #x);}while(0)
static GLuint shader(GLenum type,const char *source){GLuint s=CreateShader(type);CHECK(s);ShaderSource(s,1,&source,NULL);CompileShader(s);GLint okay=0;GetShaderiv(s,GL_COMPILE_STATUS,&okay);CHECK(okay);return s;}
static void metadata(GLuint program,uint64_t now){
 GLint n=0;GetProgramiv(program,GL_ACTIVE_UNIFORMS,&n);CHECK(n>0);unsigned found=0;
 for(GLint i=0;i<n;i++){char name[128]={0};GLsizei length=0;GLint size=0;GLenum type=0;GetActiveUniform(program,(GLuint)i,128,&length,&size,&type,name);
  CvSubmittedInterface(&cache,&key,++sequence,now,name,type,size);if(!strcmp(name,names[0])){CHECK(type==GL_FLOAT_VEC4&&size==4);found++;}}
 CHECK(found==1);
 for(unsigned i=0;i<4;i++){loc[i]=GetUniformLocation(program,names[i]);CHECK(loc[i]>=0);CvSubmittedLocation(&cache,&key,++sequence,now,names[i],loc[i]);}
}
static void draw(unsigned char pixels[80*60*4]){glClearColor(.05f,.07f,.09f,1);glClear(GL_COLOR_BUFFER_BIT);glBegin(GL_TRIANGLES);glVertex3f(-.5f,-.5f,0);glVertex3f(.5f,-.5f,0);glVertex3f(0,.5f,0);glEnd();glReadPixels(0,0,80,60,GL_RGBA,GL_UNSIGNED_BYTE,pixels);CHECK(glGetError()==GL_NO_ERROR);}
static void driver_equals(GLuint program,const float matrix[16]){for(unsigned i=0;i<4;i++){float values[16];for(unsigned j=0;j<16;j++)values[j]=NAN;GetUniformfv(program,loc[i],values);CHECK(!memcmp(values,matrix+4*i,16));for(unsigned j=4;j<16;j++)CHECK(isnan(values[j]));}}
int main(void){
 WNDCLASSA wc={0};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleA(NULL);wc.lpszClassName="CriesSubmittedTransformOwnedProbe";CHECK(RegisterClassA(&wc));
 HWND window=CreateWindowExA(0,wc.lpszClassName,"Owned transform probe",WS_OVERLAPPED,0,0,80,60,NULL,NULL,wc.hInstance,NULL);CHECK(window);HDC dc=GetDC(window);CHECK(dc);
 PIXELFORMATDESCRIPTOR pixel={0};pixel.nSize=sizeof(pixel);pixel.nVersion=1;pixel.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;pixel.iPixelType=PFD_TYPE_RGBA;pixel.cColorBits=32;
 int format=ChoosePixelFormat(dc,&pixel);CHECK(format&&SetPixelFormat(dc,format,&pixel));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 LOAD(CreateShader);LOAD(ShaderSource);LOAD(CompileShader);LOAD(GetShaderiv);LOAD(CreateProgram);LOAD(AttachShader);LOAD(LinkProgram);LOAD(GetProgramiv);LOAD(UseProgram);LOAD(GetActiveUniform);LOAD(GetUniformLocation);LOAD(Uniform4fv);LOAD(Uniform4f);LOAD(GetUniformfv);LOAD(ProgramUniform4fv);LOAD(DeleteProgram);
 LOAD(GenFramebuffers);LOAD(BindFramebuffer);LOAD(FramebufferTexture2D);LOAD(CheckFramebufferStatus);
 /* The hidden window has no reliable visible default-framebuffer pixels.
    Render into an owned complete texture target with explicit dimensions. */
 GLuint texture=0,framebuffer=0;glGenTextures(1,&texture);CHECK(texture);glBindTexture(GL_TEXTURE_2D,texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,80,60,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 GenFramebuffers(1,&framebuffer);CHECK(framebuffer);BindFramebuffer(GL_FRAMEBUFFER,framebuffer);FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);CHECK(CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 const char *vertex="#version 130\nuniform vec4 hlslcc_mtx4x4unity_ObjectToWorld[4];void main(){gl_Position=mat4(hlslcc_mtx4x4unity_ObjectToWorld[0],hlslcc_mtx4x4unity_ObjectToWorld[1],hlslcc_mtx4x4unity_ObjectToWorld[2],hlslcc_mtx4x4unity_ObjectToWorld[3])*gl_Vertex;}";
 const char *fragment="#version 130\nvoid main(){gl_FragColor=vec4(.2,.8,.4,1);}";
 GLuint program=CreateProgram();CHECK(program);AttachShader(program,shader(GL_VERTEX_SHADER,vertex));AttachShader(program,shader(GL_FRAGMENT_SHADER,fragment));LinkProgram(program);GLint linked=0;GetProgramiv(program,GL_LINK_STATUS,&linked);CHECK(linked);UseProgram(program);key.program=program;
 CHECK(CvSubmittedBind(&cache,&key,sequence,10));metadata(program,10);glViewport(0,0,80,60);
 float matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,.2f,-.1f,0,1};
 Uniform4fv(loc[0],4,matrix);CvSubmittedUniform4(&cache,&key,++sequence,11,loc[0],4,matrix);CHECK(!CvSubmittedRead(&cache,&key,11,&snapshot));
 CHECK(CvSubmittedBegin(&cache,&key,12,112));CHECK(!CvSubmittedRead(&cache,&key,12,&snapshot));
 Uniform4fv(loc[0],4,matrix);glEnable(0xffff);SetLastError(0x4c525943);
 CvSubmittedUniform4(&cache,&key,++sequence,13,loc[0],4,matrix);CHECK(CvSubmittedRead(&cache,&key,13,&snapshot));CHECK(GetLastError()==0x4c525943);CHECK(glGetError()==GL_INVALID_ENUM);CHECK(!memcmp(snapshot.matrix,matrix,64));driver_equals(program,matrix);
 unsigned char a[80*60*4],b[80*60*4];draw(a);CHECK(CvSubmittedRead(&cache,&key,14,&snapshot));draw(b);CHECK(!memcmp(a,b,sizeof(a)));
 unsigned painted=0;for(unsigned i=0;i<80*60;i++)if(a[i*4+1]>180&&a[i*4]<80)painted++;CHECK(painted>100&&painted<2000);
 for(unsigned i=0;i<4;i++){matrix[i*4+((i+1)%3)]+=.01f;/* Keep affine bottom row. */matrix[3]=matrix[7]=matrix[11]=0;matrix[15]=1;
  Uniform4f(loc[i],matrix[i*4],matrix[i*4+1],matrix[i*4+2],matrix[i*4+3]);CvSubmittedUniform4(&cache,&key,++sequence,15+i,loc[i],1,matrix+4*i);CHECK(CvSubmittedRead(&cache,&key,15+i,&snapshot));CHECK(!memcmp(snapshot.matrix,matrix,64));driver_equals(program,matrix);}
 matrix[12]=-.25f;ProgramUniform4fv(program,loc[0],4,matrix);CvSubmittedUnknown(&cache,&key,++sequence,20);CHECK(!CvSubmittedRead(&cache,&key,20,&snapshot));driver_equals(program,matrix);
 Uniform4fv(loc[0],4,matrix);CvSubmittedUniform4(&cache,&key,++sequence,21,loc[0],4,matrix);CHECK(CvSubmittedRead(&cache,&key,21,&snapshot));
 CHECK(!CvSubmittedRead(&cache,&key,112,&snapshot));driver_equals(program,matrix);
 /* The actual driver relink resets uniform state. The old link's cache must
    refuse the new identity; no numeric program-handle reuse can repair it. */
 CvSubmittedInvalidate(&cache);CHECK(!CvSubmittedRead(&cache,&key,113,&snapshot));LinkProgram(program);GetProgramiv(program,GL_LINK_STATUS,&linked);CHECK(linked);key.link_generation++;
 CHECK(!CvSubmittedRead(&cache,&key,113,&snapshot));CHECK(CvSubmittedBind(&cache,&key,++sequence,114));metadata(program,114);
 CHECK(CvSubmittedBegin(&cache,&key,115,200));CHECK(!CvSubmittedRead(&cache,&key,115,&snapshot));UseProgram(program);
 Uniform4fv(loc[0],4,matrix);CvSubmittedUniform4(&cache,&key,++sequence,116,loc[0],4,matrix);CHECK(CvSubmittedRead(&cache,&key,116,&snapshot));driver_equals(program,matrix);
 CHECK(glGetError()==GL_NO_ERROR);DeleteProgram(program);wglMakeCurrent(NULL,NULL);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
 printf("{\"submittedTransformGpuChecks\":%u,\"cacheGlCalls\":0,\"pixelsUnchanged\":true,\"runtimeInstalled\":false}\n",checks);return 0;
}
