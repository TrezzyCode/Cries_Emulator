#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "renderdoc_app.h"

typedef HGLRC (WINAPI *CreateContextAttribs)(HDC,HGLRC,const int*);
typedef GLuint (APIENTRY *CreateShaderFn)(GLenum);
typedef void (APIENTRY *ShaderSourceFn)(GLuint,GLsizei,const char *const*,const GLint*);
typedef void (APIENTRY *CompileShaderFn)(GLuint);
typedef void (APIENTRY *GetShaderivFn)(GLuint,GLenum,GLint*);
typedef GLuint (APIENTRY *CreateProgramFn)(void);
typedef void (APIENTRY *AttachShaderFn)(GLuint,GLuint);
typedef void (APIENTRY *LinkProgramFn)(GLuint);
typedef void (APIENTRY *GetProgramivFn)(GLuint,GLenum,GLint*);
typedef void (APIENTRY *UseProgramFn)(GLuint);
typedef GLint (APIENTRY *GetUniformLocationFn)(GLuint,const char*);
typedef void (APIENTRY *Uniform4fFn)(GLint,GLfloat,GLfloat,GLfloat,GLfloat);
typedef void (APIENTRY *GenVertexArraysFn)(GLsizei,GLuint*);
typedef void (APIENTRY *BindVertexArrayFn)(GLuint);
#define LOAD(type,name) type name=(type)(void*)wglGetProcAddress("gl" #name)
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 2;}}while(0)

static int run_probe(int argc,char **argv) {
    REQUIRE(argc==3);
    int core=strcmp(argv[1],"core")==0;
    HMODULE module=GetModuleHandleA("renderdoc.dll");
    RENDERDOC_API_1_6_0 *api=NULL;
    if(module) {
        pRENDERDOC_GetAPI get_api=(pRENDERDOC_GetAPI)(void*)GetProcAddress(module,"RENDERDOC_GetAPI");
        REQUIRE(get_api&&get_api(eRENDERDOC_API_Version_1_6_0,(void**)&api));
        api->MaskOverlayBits(0,0);api->SetCaptureKeys(NULL,0);api->SetFocusToggleKeys(NULL,0);
        api->SetCaptureFilePathTemplate(argv[2]);
    }
    HWND window=CreateWindowExA(0,"STATIC","Cries capture probe",WS_POPUP,-32000,-32000,160,120,NULL,NULL,GetModuleHandleA(NULL),NULL);REQUIRE(window);
    HDC dc=GetDC(window);REQUIRE(dc);
    PIXELFORMATDESCRIPTOR format={0};format.nSize=sizeof(format);format.nVersion=1;
    format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=24;format.cDepthBits=24;
    int pixel=ChoosePixelFormat(dc,&format);REQUIRE(pixel&&SetPixelFormat(dc,pixel,&format));
    HGLRC context=wglCreateContext(dc);REQUIRE(context&&wglMakeCurrent(dc,context));
    if(core) {
        CreateContextAttribs create=(CreateContextAttribs)(void*)wglGetProcAddress("wglCreateContextAttribsARB");REQUIRE(create);
        int attributes[]={0x2091,3,0x2092,3,0x9126,1,0};
        HGLRC replacement=create(dc,NULL,attributes);REQUIRE(replacement);
        wglMakeCurrent(NULL,NULL);wglDeleteContext(context);context=replacement;REQUIRE(wglMakeCurrent(dc,context));
    }
    GLint profile=0;glGetIntegerv(0x9126,&profile);
    const char *version=(const char*)glGetString(GL_VERSION);
    LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);
    LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);
    LOAD(UseProgramFn,UseProgram);LOAD(GetUniformLocationFn,GetUniformLocation);LOAD(Uniform4fFn,Uniform4f);
    LOAD(GenVertexArraysFn,GenVertexArrays);LOAD(BindVertexArrayFn,BindVertexArray);
    REQUIRE(CreateShader&&ShaderSource&&CompileShader&&CreateProgram&&UseProgram&&GenVertexArrays&&BindVertexArray);
    const char *vertex="#version 330 core\nuniform vec4 uPlacement;void main(){vec2 p[3]=vec2[3](vec2(-.6,-.5),vec2(.6,-.5),vec2(0,.6));gl_Position=vec4(p[gl_VertexID]*uPlacement.zw+uPlacement.xy,0,1);}";
    const char *fragment="#version 330 core\nuniform vec4 uColor;out vec4 color;void main(){color=uColor;}";
    GLuint vs=CreateShader(0x8b31),fs=CreateShader(0x8b30);ShaderSource(vs,1,&vertex,NULL);ShaderSource(fs,1,&fragment,NULL);CompileShader(vs);CompileShader(fs);
    GLint valid=0;GetShaderiv(vs,0x8b81,&valid);REQUIRE(valid);GetShaderiv(fs,0x8b81,&valid);REQUIRE(valid);
    GLuint program=CreateProgram();AttachShader(program,vs);AttachShader(program,fs);LinkProgram(program);GetProgramiv(program,0x8b82,&valid);REQUIRE(valid);
    GLuint vao=0;GenVertexArrays(1,&vao);BindVertexArray(vao);UseProgram(program);
    GLint place=GetUniformLocation(program,"uPlacement"),color=GetUniformLocation(program,"uColor");REQUIRE(place>=0&&color>=0);
    glViewport(0,0,160,120);glClearColor(.05f,.06f,.08f,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);
    if(api)api->StartFrameCapture((void*)context,(void*)window);
    unsigned started=api?api->IsFrameCapturing():0;glClear(GL_COLOR_BUFFER_BIT);
    for(int i=0;i<3;i++){
        Uniform4f(place,(i-1)*.55f,-.05f,.4f,.65f);Uniform4f(color,i==0?.8f:.1f,i==1?.8f:.1f,i==2?.8f:.1f,1);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    SwapBuffers(dc);
    unsigned ended=started?api->EndFrameCapture((void*)context,(void*)window):0;
    unsigned captures=api?api->GetNumCaptures():0;
    printf("{\"requestedProfile\":\"%s\",\"observedProfileMask\":%d,\"glVersion\":\"%s\",\"renderdocLoaded\":%u,\"captureStarted\":%u,\"captureEnded\":%u,\"captureCount\":%u,\"ownDrawCalls\":3}\n",argv[1],profile,version?version:"unknown",api?1:0,started,ended,captures);
    wglMakeCurrent(NULL,NULL);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
    return 0;
}
#ifdef CRIES_PROBE_DLL
__declspec(dllexport) int CriesCaptureProbe(const char *mode,const char *path) {
    char *args[]={"capture-probe",(char*)mode,(char*)path};
    return run_probe(3,args);
}
#else
int main(int argc,char **argv) { return run_probe(argc,argv); }
#endif
