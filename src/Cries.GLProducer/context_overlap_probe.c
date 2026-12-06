#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#include "overlap_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s (win32=%lu)\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
typedef HGLRC(WINAPI *CreateFn)(HDC);
typedef BOOL(WINAPI *MakeFn)(HDC,HGLRC);
typedef BOOL(WINAPI *DeleteFn)(HGLRC);
typedef BOOL(WINAPI *ShareFn)(HGLRC,HGLRC);
typedef BOOL(WINAPI *SwapFn)(HDC);
typedef void(APIENTRY *ViewportFn)(GLint,GLint,GLsizei,GLsizei);
typedef void(APIENTRY *MatrixFn)(GLint,GLsizei,GLboolean,const GLfloat*);
static HDC dc[2];static HWND window[2];static HGLRC context[2];
static MakeFn make;static SwapFn original_swap,swap;static MatrixFn matrix;
static HANDLE ready,go_swap,entered,release_call,swap_done,go_matrix,matrix_done,quit;
static void await(HANDLE h){CHECK(WaitForSingleObject(h,5000)==WAIT_OBJECT_0);}
static CvProducerReport status(void){CvProducerReport s;CHECK(CvProducerReportGet(&s,sizeof(s)));return s;}
static CvProducerConcurrency counts(void){CvProducerConcurrency s;CHECK(CvProducerConcurrencyGet(&s,sizeof(s)));return s;}
static BOOL WINAPI blocking_swap(HDC target){
 CHECK(GetLastError()==555);SetEvent(entered);await(release_call);
 BOOL okay=original_swap(target);SetLastError(777);return okay;
}
static void APIENTRY blocking_matrix(GLint location,GLsizei count,GLboolean transpose,const GLfloat *values){
 CHECK(location==-1&&count==0&&transpose==GL_FALSE&&!values);
 SetEvent(entered);await(release_call);SetLastError(778);
}
static DWORD WINAPI worker(LPVOID ignored){
 (void)ignored;CHECK(make(dc[1],context[1]));SetEvent(ready);await(go_swap);
 SetLastError(555);CHECK(swap(dc[1])&&GetLastError()==777);
 GLint viewport[4]={0};glGetIntegerv(GL_VIEWPORT,viewport);CHECK(viewport[2]!=73||viewport[3]!=61);
 SetEvent(swap_done);await(go_matrix);matrix(-1,0,GL_FALSE,NULL);CHECK(GetLastError()==778);SetEvent(matrix_done);
 await(quit);CHECK(make(NULL,NULL));return 0;
}
static FARPROC native(HMODULE gl,const char *name){FARPROC p=GetProcAddress(gl,name);CHECK(p);return CvProducerResolve(name,p);}
static void policy_contract(void){
 CHECK(CvOverlapDomain("glViewport")==CV_OVERLAP_LOCAL_STATE&&CvOverlapDomain("SwapBuffers")==CV_OVERLAP_BOUNDARY);PASS("exact modeled local state and frame boundary names");
 CHECK(!CvOverlapDomain("glUniform4fv")&&!CvOverlapDomain("glBindFramebufferEXT")&&!CvOverlapDomain("glViewportArrayv")&&!CvOverlapDomain(NULL));PASS("shared mutation unknown extension and aliases are not implicitly admitted");
 CHECK(CvOverlapIndependent(1,10,4,1,2,20,4,2)&&CvOverlapIndependent(2,20,4,2,1,10,4,1));PASS("observed same-share-group local boundary pair admitted symmetrically");
 CHECK(CvOverlapIndependent(1,10,4,1,2,20,5,1));PASS("distinct-group local state pair admits independent observation");
 CHECK(!CvOverlapIndependent(1,10,4,1,2,10,4,1));PASS("same context remains a conflict");
 CHECK(!CvOverlapIndependent(1,10,4,1,1,20,4,1));PASS("same-thread recursion remains a conflict");
 CHECK(!CvOverlapIndependent(1,0,4,1,2,20,4,1)&&!CvOverlapIndependent(1,10,0,1,2,20,4,1));PASS("unknown context or share group never admitted");
 CHECK(!CvOverlapIndependent(1,10,4,0,2,20,5,1)&&!CvOverlapIndependent(1,10,4,1,2,20,5,0));PASS("unmodeled and shared-object calls conflict in both orders even in distinct groups");
 CHECK(!CvOverlapIndependent(1,10,4,2,2,20,4,2));PASS("two frame boundaries are not granted an independent ordering");
}
int main(int argc,char **argv){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 CHECK(argc==2&&(!strcmp(argv[1],"local")||!strcmp(argv[1],"strict")));int local=!strcmp(argv[1],"local");
 policy_contract();CHECK(CvProducerStart(NULL,0));CHECK(counts().policy_enabled==(unsigned)local&&counts().abi==1);
 HMODULE gl=LoadLibraryW(L"opengl32.dll");CHECK(gl);HMODULE gdi=GetModuleHandleW(L"gdi32.dll");CHECK(gdi);
 CreateFn create=(CreateFn)(void*)native(gl,"wglCreateContext");make=(MakeFn)(void*)native(gl,"wglMakeCurrent");
 DeleteFn destroy=(DeleteFn)(void*)native(gl,"wglDeleteContext");ShareFn share=(ShareFn)(void*)native(gl,"wglShareLists");
 original_swap=(SwapFn)(void*)GetProcAddress(gdi,"SwapBuffers");CHECK(original_swap);
 swap=(SwapFn)(void*)CvProducerResolve("SwapBuffers",(FARPROC)(void*)blocking_swap);
 matrix=(MatrixFn)(void*)CvProducerResolve("glUniformMatrix4fv",(FARPROC)(void*)blocking_matrix);
 ViewportFn viewport=(ViewportFn)(void*)native(gl,"glViewport");
 for(unsigned i=0;i<2;i++){
  window[i]=CreateWindowExA(0,"STATIC","Cries owned overlap fixture",WS_POPUP,-32000,-32000,160,120,NULL,NULL,GetModuleHandleW(NULL),NULL);CHECK(window[i]);
  dc[i]=GetDC(window[i]);CHECK(dc[i]);PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=24;p.cDepthBits=24;
  int format=ChoosePixelFormat(dc[i],&p);CHECK(format&&SetPixelFormat(dc[i],format,&p));context[i]=create(dc[i]);CHECK(context[i]);
 }
 CHECK(share(context[0],context[1])&&make(dc[0],context[0])&&!status().history_lost);PASS("two real WGL contexts and successful sharing observed without history loss");
 HANDLE *events[]={&ready,&go_swap,&entered,&release_call,&swap_done,&go_matrix,&matrix_done,&quit};
 for(unsigned i=0;i<8;i++){*events[i]=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(*events[i]);}
 HANDLE thread=CreateThread(NULL,0,worker,NULL,0,NULL);CHECK(thread);await(ready);
 SetEvent(go_swap);await(entered);viewport(3,7,73,61);
 CvProducerReport first=status();CvProducerConcurrency c=counts();
 CHECK(first.overlapping_calls==1&&first.history_lost==(unsigned)!local&&c.conflicting_pairs==(uint64_t)!local&&c.independent_pairs==(uint64_t)local);
 PASS("actual concurrent SwapBuffers and viewport follows selected policy without driver serialization");
 GLint actual[4]={0};glGetIntegerv(GL_VIEWPORT,actual);CHECK(actual[0]==3&&actual[1]==7&&actual[2]==73&&actual[3]==61);PASS("original viewport state actually reaches the GPU context");
 SetEvent(release_call);await(swap_done);
 CvProducerOverlap overlap;CHECK(CvProducerOverlapGet(&overlap,sizeof(overlap))&&overlap.captured&&!overlap.history_lost_before&&overlap.first_context!=overlap.second_context&&overlap.first_group==overlap.second_group&&overlap.first_group&&!strcmp(overlap.first_function,"SwapBuffers")&&!strcmp(overlap.second_function,"glViewport"));
 PASS("real first-overlap metadata keeps distinct contexts and actual same share group");
 CvProducerOverlap conflict;CHECK(CvProducerConflictGet(&conflict,sizeof(conflict))&&conflict.captured==(unsigned)!local);PASS("admitted overlap is not mislabeled as first conflicting pair");
 ResetEvent(entered);ResetEvent(release_call);SetEvent(go_matrix);await(entered);viewport(0,0,160,120);SetEvent(release_call);await(matrix_done);
 CHECK(status().history_lost&&counts().conflicting_pairs>0&&counts().unknown_pairs>0);PASS("overlapping potential uniform mutation still loses history with distinct real contexts");
 CHECK(CvProducerConflictGet(&conflict,sizeof(conflict))&&conflict.captured&&!conflict.history_lost_before&&!strcmp(conflict.first_function,local?"glUniformMatrix4fv":"SwapBuffers")&&!strcmp(conflict.second_function,"glViewport"));PASS("first conflict separately identifies the event that actually tainted history");
 CHECK(!CvProducerConcurrencyGet(&c,sizeof(c)-1)&&!CvProducerConcurrencyGet(NULL,sizeof(c)));PASS("new pair-counter ABI rejects invalid size and null output");
 CHECK(status().read_only&&status().write_plans==0&&!status().context_mismatches);SetEvent(quit);await(thread);CloseHandle(thread);
 CHECK(make(NULL,NULL));for(unsigned i=0;i<2;i++){CHECK(destroy(context[i]));ReleaseDC(window[i],dc[i]);CHECK(DestroyWindow(window[i]));}
 for(unsigned i=0;i<8;i++)CloseHandle(*events[i]);CvProducerStop();CHECK(!status().recording);PASS("normal owned cleanup preserves read-only producer and forwarded dispatch");
 printf("{\"passed\":%u,\"policy\":\"%s\",\"runtimeIntegrated\":false,\"fovApplied\":false}\n",passed,argv[1]);return 0;
}
