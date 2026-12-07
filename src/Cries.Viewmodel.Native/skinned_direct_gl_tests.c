#include "skinned_direct_gl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks,calls;static int missing=-1;static uintptr_t invalid;
static HGLRC WINAPI context(void){calls++;return (HGLRC)(uintptr_t)0x555;}
static void APIENTRY bind_texture(GLenum a,GLuint b){CHECK(a==7&&b==8);calls++;}
static void APIENTRY delete_textures(GLsizei a,const GLuint *b){CHECK(a==2&&b[0]==10&&b[1]==11);calls++;}
static void APIENTRY depth_func(GLenum a){CHECK(a==GL_LEQUAL);calls++;}
static void APIENTRY depth_mask(GLboolean a){CHECK(a==GL_FALSE);calls++;}
static void APIENTRY disable(GLenum a){CHECK(a==GL_CULL_FACE);calls++;}
static void APIENTRY draw(GLenum a,GLsizei b,GLenum c,const void *d){CHECK(a==GL_TRIANGLES&&b==33&&c==GL_UNSIGNED_SHORT&&(uintptr_t)d==28);calls++;}
static void APIENTRY enable(GLenum a){CHECK(a==GL_DEPTH_TEST);calls++;}
static void APIENTRY get_bool(GLenum a,GLboolean *b){CHECK(a==GL_DEPTH_WRITEMASK);*b=GL_TRUE;calls++;}
static void APIENTRY get_double(GLenum a,GLdouble *b){CHECK(a==GL_DEPTH_RANGE);b[0]=.25;b[1]=.75;calls++;}
static void APIENTRY get_integer(GLenum a,GLint *b){CHECK(a==GL_CURRENT_PROGRAM);*b=47;calls++;}
static GLboolean APIENTRY is_enabled(GLenum a){CHECK(a==GL_BLEND);calls++;return GL_TRUE;}
static const char *names[]={"wglGetCurrentContext","glBindTexture","glDeleteTextures","glDepthFunc","glDepthMask","glDisable","glDrawElements","glEnable","glGetBooleanv","glGetDoublev","glGetIntegerv","glIsEnabled"};
static void *functions[]={(void*)context,(void*)bind_texture,(void*)delete_textures,(void*)depth_func,(void*)depth_mask,(void*)disable,(void*)draw,(void*)enable,(void*)get_bool,(void*)get_double,(void*)get_integer,(void*)is_enabled};
static void *resolve(const char *name){for(unsigned i=0;i<12;i++)if(!strcmp(name,names[i]))return (int)i==missing?(void*)invalid:functions[i];return NULL;}
static DWORD WINAPI install(void *arg){(void)arg;for(unsigned i=0;i<100;i++)if(!CvSkinDirectGlInit(resolve))return 1;return 0;}
int main(void){
 SetLastError(0x4353);CHECK(!CvSkinGlCurrentContext());CHECK(!CvSkinDirectGlInit(NULL));CHECK(GetLastError()==0x4353);
 for(unsigned j=0;j<12;j++)for(unsigned k=0;k<5;k++){missing=(int)j;invalid=k==4?UINTPTR_MAX:k;CHECK(!CvSkinDirectGlInit(resolve));CHECK(!CvSkinGlCurrentContext());CHECK(GetLastError()==0x4353);}
 missing=-1;void *self[]={(void*)CvSkinGlCurrentContext,(void*)CvSkinGlBindTexture,(void*)CvSkinGlDeleteTextures,(void*)CvSkinGlDepthFunc,(void*)CvSkinGlDepthMask,(void*)CvSkinGlDisable,(void*)CvSkinGlDrawElements,(void*)CvSkinGlEnable,(void*)CvSkinGlGetBooleanv,(void*)CvSkinGlGetDoublev,(void*)CvSkinGlGetIntegerv,(void*)CvSkinGlIsEnabled};for(unsigned j=0;j<12;j++){void *old=functions[j];functions[j]=self[j];CHECK(!CvSkinDirectGlInit(resolve));CHECK(!CvSkinGlCurrentContext());functions[j]=old;}HANDLE threads[16];for(unsigned i=0;i<16;i++){threads[i]=CreateThread(NULL,0,install,NULL,0,NULL);CHECK(threads[i]);}CHECK(WaitForMultipleObjects(16,threads,TRUE,10000)==WAIT_OBJECT_0);for(unsigned i=0;i<16;i++){DWORD code=1;CHECK(GetExitCodeThread(threads[i],&code)&&!code);CloseHandle(threads[i]);}
 CHECK(CvSkinDirectGlInit(resolve));CHECK(CvSkinGlCurrentContext()==(HGLRC)(uintptr_t)0x555);GLuint textures[2]={10,11};
 CvSkinGlBindTexture(7,8);CvSkinGlDeleteTextures(2,textures);CvSkinGlDepthFunc(GL_LEQUAL);CvSkinGlDepthMask(GL_FALSE);CvSkinGlDisable(GL_CULL_FACE);CvSkinGlDrawElements(GL_TRIANGLES,33,GL_UNSIGNED_SHORT,(void*)(uintptr_t)28);CvSkinGlEnable(GL_DEPTH_TEST);
 GLboolean b=0;GLdouble d[2]={0};GLint n=0;CvSkinGlGetBooleanv(GL_DEPTH_WRITEMASK,&b);CvSkinGlGetDoublev(GL_DEPTH_RANGE,d);CvSkinGlGetIntegerv(GL_CURRENT_PROGRAM,&n);CHECK(CvSkinGlIsEnabled(GL_BLEND));CHECK(b&&d[0]==.25&&d[1]==.75&&n==47&&calls==12);
 void *saved=functions[0];functions[0]=(void*)CvSkinGlCurrentContext;CHECK(!CvSkinDirectGlInit(resolve));CHECK(CvSkinGlCurrentContext()==(HGLRC)(uintptr_t)0x555);functions[0]=saved;
 missing=0;invalid=0;CHECK(!CvSkinDirectGlInit(resolve));CHECK(CvSkinGlCurrentContext()==(HGLRC)(uintptr_t)0x555);
 printf("{\"directGlChecks\":%u,\"concurrentInitCalls\":1600,\"runtimeInstalled\":false}\n",checks);return 0;
}
