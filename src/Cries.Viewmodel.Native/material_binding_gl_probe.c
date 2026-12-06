#include "material_binding.h"
#include <stdio.h>
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s GL=%x\n",__LINE__,#x,glGetError());return 1;}checks++;}while(0)
static void *get(const char *name){PROC p=wglGetProcAddress(name);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
int main(void){
 WNDCLASSW wc={0};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"CriesOwnedMaterialBinding";wc.hInstance=GetModuleHandleW(NULL);CHECK(RegisterClassW(&wc));
 HWND window=CreateWindowW(wc.lpszClassName,L"Owned binding observation",WS_POPUP,0,0,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);
 HDC dc=GetDC(window);PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;
 int pf=ChoosePixelFormat(dc,&p);CHECK(pf&&SetPixelFormat(dc,pf,&p));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);CHECK(major>4||(major==4&&minor>=5));
 PFNGLCREATESHADERPROC create=(PFNGLCREATESHADERPROC)get("glCreateShader");PFNGLSHADERSOURCEPROC source=(PFNGLSHADERSOURCEPROC)get("glShaderSource");PFNGLCOMPILESHADERPROC compile=(PFNGLCOMPILESHADERPROC)get("glCompileShader");PFNGLCREATEPROGRAMPROC program=(PFNGLCREATEPROGRAMPROC)get("glCreateProgram");PFNGLATTACHSHADERPROC attach=(PFNGLATTACHSHADERPROC)get("glAttachShader");PFNGLLINKPROGRAMPROC link=(PFNGLLINKPROGRAMPROC)get("glLinkProgram");PFNGLGETPROGRAMIVPROC program_i=(PFNGLGETPROGRAMIVPROC)get("glGetProgramiv");PFNGLGETUNIFORMLOCATIONPROC location=(PFNGLGETUNIFORMLOCATIONPROC)get("glGetUniformLocation");PFNGLUSEPROGRAMPROC use=(PFNGLUSEPROGRAMPROC)get("glUseProgram");PFNGLUNIFORM1IPROC set=(PFNGLUNIFORM1IPROC)get("glUniform1i");PFNGLACTIVETEXTUREPROC active=(PFNGLACTIVETEXTUREPROC)get("glActiveTexture");PFNGLDELETEPROGRAMPROC drop=(PFNGLDELETEPROGRAMPROC)get("glDeleteProgram");PFNGLDELETESHADERPROC drop_shader=(PFNGLDELETESHADERPROC)get("glDeleteShader");
 CvMaterialBindingGl gl={(PFNGLGETUNIFORMIVPROC)get("glGetUniformiv"),(PFNGLGETINTEGERI_VPROC)get("glGetIntegeri_v")};CHECK(create&&source&&compile&&program&&attach&&link&&program_i&&location&&use&&set&&active&&drop&&drop_shader&&gl.uniform&&gl.indexed);
 const char *vs="#version 330\nvoid main(){gl_Position=vec4(0,0,0,1);}";const char *fs="#version 330\nuniform sampler2D _MainTex;out vec4 c;void main(){c=texture(_MainTex,vec2(.5));}";
 GLuint v=create(GL_VERTEX_SHADER),f=create(GL_FRAGMENT_SHADER),pr=program();source(v,1,&vs,NULL);compile(v);source(f,1,&fs,NULL);compile(f);attach(pr,v);attach(pr,f);link(pr);GLint linked=0;program_i(pr,GL_LINK_STATUS,&linked);CHECK(linked);
 GLint loc=location(pr,"_MainTex"),max_units=0;glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&max_units);CHECK(loc>=0&&max_units>3);use(pr);set(loc,3);
 GLuint textures[2];glGenTextures(2,textures);active(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,textures[0]);active(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,textures[1]);CHECK(glGetError()==GL_NO_ERROR);
 GLuint unit=0,texture=0;SetLastError(0x1717);CHECK(CvMaterialBindingRead(&gl,pr,loc,max_units,&unit,&texture)&&unit==3&&texture==textures[0]&&GetLastError()==0x1717);
 GLint after=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&after);CHECK(after==GL_TEXTURE1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&after);CHECK(after==(GLint)textures[1]);gl.indexed(GL_TEXTURE_BINDING_2D,3,&after);CHECK(after==(GLint)textures[0]);glGetIntegerv(GL_CURRENT_PROGRAM,&after);CHECK(after==(GLint)pr);CHECK(glGetError()==GL_NO_ERROR);
 glEnable(0xffff);CHECK(CvMaterialBindingRead(&gl,pr,loc,max_units,&unit,&texture)&&glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);
 set(loc,2);CHECK(!CvMaterialBindingRead(&gl,pr,loc,max_units,&unit,&texture)&&unit==UINT32_MAX&&texture==0&&glGetError()==GL_NO_ERROR);
 glDeleteTextures(2,textures);use(0);drop(pr);drop_shader(v);drop_shader(f);CHECK(wglMakeCurrent(NULL,NULL)&&wglDeleteContext(context));ReleaseDC(window,dc);DestroyWindow(window);
 printf("{\"passed\":%u,\"scope\":\"Owned real GL 4.5 indexed binding observation; active unit, bindings, program, last error and existing GL error queue preserved; no game\"}\n",checks);return 0;
}
