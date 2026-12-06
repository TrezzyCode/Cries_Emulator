#include <stdio.h>
#include <string.h>
#include "render_texture.h"
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s GL=%x\n",__LINE__,#x,glGetError());return 1;}checks++;}while(0)
static void *get(const char *name){PROC p=wglGetProcAddress(name);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
int main(void){
 WNDCLASSW wc={0};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"CriesOwnedTextureProbe";wc.hInstance=GetModuleHandleW(NULL);CHECK(RegisterClassW(&wc));
 HWND window=CreateWindowW(wc.lpszClassName,L"Owned texture readback",WS_POPUP,0,0,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);
 HDC dc=GetDC(window);PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;
 int pf=ChoosePixelFormat(dc,&p);CHECK(pf&&SetPixelFormat(dc,pf,&p));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 unsigned major=0,minor=0;CHECK(sscanf((const char*)glGetString(GL_VERSION),"%u.%u",&major,&minor)==2&&(major>4||(major==4&&minor>=5)));
 CvTextureReadGl gl={glGetIntegerv,(PFNGLGETTEXTURELEVELPARAMETERIVPROC)get("glGetTextureLevelParameteriv"),(PFNGLGETTEXTUREIMAGEPROC)get("glGetTextureImage")};CHECK(gl.level&&gl.image);
 unsigned char data[16*8*4];for(unsigned i=0;i<sizeof(data);i++)data[i]=(unsigned char)(i%251);
 GLuint texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,8,0,GL_RGBA,GL_UNSIGNED_BYTE,data);CHECK(glGetError()==GL_NO_ERROR);
 GLint binding=0,active=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);glGetIntegerv(GL_ACTIVE_TEXTURE,&active);CvTexturePreview out;SetLastError(0x1717);
 CHECK(CvRenderTextureRead(&gl,texture,&out)&&out.bytes==sizeof(data)&&!memcmp(data,out.pixels,sizeof(data))&&GetLastError()==0x1717&&glGetError()==GL_NO_ERROR);
 GLint after=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&after);CHECK(after==binding);glGetIntegerv(GL_ACTIVE_TEXTURE,&after);CHECK(after==active);
 glPixelStorei(GL_PACK_ROW_LENGTH,20);CHECK(!CvRenderTextureRead(&gl,texture,&out)&&out.reason==2&&glGetError()==GL_NO_ERROR);glGetIntegerv(GL_PACK_ROW_LENGTH,&after);CHECK(after==20);glPixelStorei(GL_PACK_ROW_LENGTH,0);
 PFNGLGENBUFFERSPROC gen=(PFNGLGENBUFFERSPROC)get("glGenBuffers");PFNGLBINDBUFFERPROC bind=(PFNGLBINDBUFFERPROC)get("glBindBuffer");PFNGLDELETEBUFFERSPROC drop=(PFNGLDELETEBUFFERSPROC)get("glDeleteBuffers");CHECK(gen&&bind&&drop);
 GLuint buffer;gen(1,&buffer);bind(GL_PIXEL_PACK_BUFFER,buffer);CHECK(!CvRenderTextureRead(&gl,texture,&out)&&out.reason==2&&glGetError()==GL_NO_ERROR);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&after);CHECK(after==(GLint)buffer);bind(GL_PIXEL_PACK_BUFFER,0);drop(1,&buffer);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,16,8,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,data);CHECK(glGetError()==GL_NO_ERROR&&!CvRenderTextureRead(&gl,texture,&out)&&out.reason==3&&glGetError()==GL_NO_ERROR);
 glDeleteTextures(1,&texture);CHECK(wglMakeCurrent(NULL,NULL)&&wglDeleteContext(context));ReleaseDC(window,dc);DestroyWindow(window);
 printf("{\"passed\":%u,\"scope\":\"Owned real GPU texture readback, exact bytes, untouched bindings/packing and PBO/integer refusal; no game capture or filtering\"}\n",checks);return 0;
}
