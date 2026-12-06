#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "producer.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s error=%lu\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
static HANDLE entered,release_native;
static volatile LONG blocking,native_viewports,native_swaps,native_extra,reenter;
typedef BOOL(WINAPI *SwapFn)(HDC);
typedef void(APIENTRY *ViewportFn)(GLint,GLint,GLsizei,GLsizei);
typedef void(APIENTRY *BufferReadFn)(GLenum,intptr_t,intptr_t,void*);
static SwapFn swap;
static ViewportFn viewport;
static BufferReadFn extra;
static void await(HANDLE h){CHECK(WaitForSingleObject(h,5000)==WAIT_OBJECT_0);}
static CvProducerReport report(void){CvProducerReport r;CHECK(CvProducerReportGet(&r,sizeof(r)));return r;}
static CvProducerSubmission submission(void){CvProducerSubmission r;CHECK(CvProducerSubmissionGet(&r,sizeof(r)));return r;}
static void await_waiters(unsigned n){ULONGLONG until=GetTickCount64()+5000;while(submission().waiters<n){CHECK(GetTickCount64()<until);SwitchToThread();}}
static void APIENTRY native_viewport(GLint x,GLint y,GLsizei w,GLsizei h){
 CHECK(x==3&&y==7&&w==73&&h==61&&GetLastError()==555);
 InterlockedIncrement(&native_viewports);SetLastError(777);
}
static BOOL WINAPI native_swap(HDC dc){
 CHECK(!dc&&GetLastError()==556);InterlockedIncrement(&native_swaps);
 if(InterlockedCompareExchange(&reenter,0,0)){SetLastError(555);viewport(3,7,73,61);CHECK(GetLastError()==777);}
 if(InterlockedCompareExchange(&blocking,0,0)){SetEvent(entered);await(release_native);}
 SetLastError(778);return TRUE;
}
static void APIENTRY native_buffer(GLenum target,intptr_t offset,intptr_t bytes,void *data){
 CHECK(target==0x8892&&offset==4&&bytes==4&&data&&GetLastError()==558);InterlockedIncrement(&native_extra);
 SetEvent(entered);await(release_native);*(uint32_t*)data=0x12345678;SetLastError(780);
}
static void APIENTRY uncovered(void){}
static int WINAPI native_pixel(HDC dc,int format,UINT bytes,PIXELFORMATDESCRIPTOR *out){
 CHECK(!dc&&format==3&&bytes==sizeof(*out)&&out&&GetLastError()==561);out->nSize=sizeof(*out);SetLastError(782);return 17;
}
static DWORD WINAPI pixel_worker(LPVOID unused){
 (void)unused;typedef int(WINAPI *PixelFn)(HDC,int,UINT,PIXELFORMATDESCRIPTOR*);
 PixelFn p=(PixelFn)(void*)CvProducerResolve("wglDescribePixelFormat",(FARPROC)(void*)native_pixel);CHECK(p&&(void*)p!=(void*)native_pixel);
 PIXELFORMATDESCRIPTOR format={0};SetLastError(561);CHECK(p(NULL,3,sizeof(format),&format)==17&&format.nSize==sizeof(format)&&GetLastError()==782);return 0;
}
static DWORD WINAPI draw_worker(LPVOID unused){(void)unused;SetLastError(556);CHECK(swap(NULL)&&GetLastError()==778);return 0;}
static DWORD WINAPI viewport_worker(LPVOID unused){(void)unused;SetLastError(555);viewport(3,7,73,61);CHECK(GetLastError()==777);return 0;}
static DWORD WINAPI resolver_worker(LPVOID unused){(void)unused;SetLastError(557);CHECK(CvProducerResolve("glViewport",(FARPROC)(void*)native_viewport)==(FARPROC)(void*)viewport&&GetLastError()==557);return 0;}
static DWORD WINAPI stop_worker(LPVOID unused){(void)unused;CvProducerStop();return 0;}
static DWORD WINAPI extra_worker(LPVOID unused){(void)unused;uint32_t data=0;SetLastError(558);extra(0x8892,4,4,&data);CHECK(data==0x12345678&&GetLastError()==780);return 0;}
static HANDLE start(LPTHREAD_START_ROUTINE fn){HANDLE h=CreateThread(NULL,0,fn,NULL,0,NULL);CHECK(h);return h;}
static void finish(HANDLE h){await(h);CloseHandle(h);}
typedef HGLRC(WINAPI *LayerFn)(HDC,int);
typedef HGLRC(WINAPI *FactoryFn)(HDC,HGLRC,const int*);
static unsigned factory_mismatch;
static HGLRC WINAPI native_layer(HDC dc,int plane){CHECK(dc==(HDC)(uintptr_t)0x1234&&plane==0);SetLastError(783);return (HGLRC)(uintptr_t)0x6060;}
static HGLRC WINAPI native_factory(HDC dc,HGLRC share,const int *attributes){
 CHECK(dc==(HDC)(uintptr_t)0x1234&&!share&&!attributes);
 LayerFn layer=(LayerFn)(void*)CvProducerResolve("wglCreateLayerContext",(FARPROC)(void*)native_layer);CHECK(layer&&(void*)layer!=(void*)native_layer);
 HGLRC result=layer(dc,0);CHECK(result==(HGLRC)(uintptr_t)0x6060&&GetLastError()==783);return factory_mismatch?(HGLRC)(uintptr_t)0x6161:result;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 CvProducerSubmission invalid;CHECK(!CvProducerSubmissionGet(NULL,sizeof(invalid))&&!CvProducerSubmissionGet(&invalid,sizeof(invalid)-1));PASS("submission diagnostics reject incompatible ABI");
 SetLastError(554);CHECK(CvProducerStart(NULL,0)&&GetLastError()==554);CHECK(submission().enabled&&submission().abi==1);PASS("explicit serial build starts outside loader lock without changing last error");
 swap=(SwapFn)(void*)CvProducerResolve("SwapBuffers",(FARPROC)(void*)native_swap);
 viewport=(ViewportFn)(void*)CvProducerResolve("glViewport",(FARPROC)(void*)native_viewport);
 CHECK(swap!=(SwapFn)(void*)native_swap&&viewport!=(ViewportFn)(void*)native_viewport);
 entered=CreateEventW(NULL,TRUE,FALSE,NULL);release_native=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(entered&&release_native);
 InterlockedExchange(&blocking,1);HANDLE drawing=start(draw_worker);await(entered);HANDLE viewing=start(viewport_worker);await_waiters(1);
 CHECK(native_viewports==0&&report().calls==1&&!report().history_lost);PASS("confirmed waiting second thread cannot enter original native dispatch");
 HANDLE pixel=start(pixel_worker);finish(pixel);CHECK(native_viewports==0&&!report().history_lost&&submission().waiters==1);PASS("exact context-free pixel callback resolves and returns while program submission remains blocked");
 HANDLE resolving=start(resolver_worker);await_waiters(2);CHECK(native_viewports==0);PASS("resolver waits for dispatch before returning a callable");
 HANDLE stopping=start(stop_worker);await_waiters(3);CHECK(report().recording);PASS("stop waits for actual active native dispatch before destroying observer");
 SetEvent(release_native);finish(drawing);finish(viewing);finish(resolving);finish(stopping);
 CHECK(native_swaps==1&&native_viewports==1&&!report().recording&&!report().history_lost&&!report().overlapping_calls&&submission().waiters==0);PASS("all original calls complete once with exact return and last-error propagation");
 InterlockedExchange(&blocking,0);SetLastError(555);viewport(3,7,73,61);CHECK(GetLastError()==777&&native_viewports==2);PASS("cached forwarders retain lifetime and dispatch after recording stop");
 CHECK(CvProducerStart(NULL,0));InterlockedExchange(&reenter,1);SetLastError(556);CHECK(swap(NULL)&&GetLastError()==778);InterlockedExchange(&reenter,0);
 CHECK(report().history_lost&&report().overlapping_calls==1&&submission().recursive>0&&native_viewports==3);PASS("same-thread native callback returns without deadlock and invalidates observation");CvProducerStop();
 CHECK(CvProducerStart(NULL,0));SetLastError(559);CHECK(CvProducerResolve("glGetCriesUncovered",(FARPROC)(void*)uncovered)==(FARPROC)(void*)uncovered&&GetLastError()==559);
 CHECK(report().history_lost&&report().coverage_incomplete&&report().unwrapped_symbols==1);PASS("even uncovered read-looking callable invalidates serialized coverage before return");CvProducerStop();
 CHECK(CvProducerStart(NULL,0));extra=(BufferReadFn)(void*)CvProducerResolve("glGetBufferSubData",(FARPROC)(void*)native_buffer);CHECK(extra!=(BufferReadFn)(void*)native_buffer);
 ResetEvent(entered);ResetEvent(release_native);HANDLE reading=start(extra_worker);await(entered);HANDLE second=start(viewport_worker);await_waiters(1);
 CHECK(native_extra==1&&native_viewports==3);PASS("compiler-typed extra entry participates in the same submission scope");
 SetEvent(release_native);finish(reading);finish(second);CHECK(!report().history_lost&&!report().overlapping_calls&&native_viewports==4&&report().read_only&&report().write_plans==0);PASS("extra read and subsequent dispatch preserve output with no observer overlap or FOV writes");
 CvProducerStop();CHECK(CvProducerStart(NULL,0));FactoryFn factory=(FactoryFn)(void*)CvProducerResolve("wglCreateContextAttribsARB",(FARPROC)(void*)native_factory);CHECK(factory);
 factory_mismatch=0;CHECK(factory((HDC)(uintptr_t)0x1234,NULL,NULL)==(HGLRC)(uintptr_t)0x6060&&GetLastError()==783&&!report().history_lost&&report().created_contexts==1&&!report().overlapping_calls);PASS("nested native layer factory is one observed creation only after exact outer handle agreement");CvProducerStop();
 CHECK(CvProducerStart(NULL,0));factory_mismatch=1;CHECK(factory((HDC)(uintptr_t)0x1234,NULL,NULL)==(HGLRC)(uintptr_t)0x6161&&report().history_lost);PASS("mismatched nested and outer context handles invalidate history instead of joining guessed identities");CvProducerStop();
 CHECK(CvProducerStart(NULL,0));LayerFn layer=(LayerFn)(void*)CvProducerResolve("wglCreateLayerContext",(FARPROC)(void*)native_layer);CHECK(layer((HDC)(uintptr_t)0x1234,0)==(HGLRC)(uintptr_t)0x6060&&!report().history_lost&&report().created_contexts==1);PASS("direct layer factory remains an ordinary observed context creation outside an alias transaction");CvProducerStop();
 CloseHandle(entered);CloseHandle(release_native);
 printf("{\"passed\":%u,\"runtimeIntegrated\":false,\"fovApplied\":false,\"writePlans\":0,\"scope\":\"Owned native submission concurrency, not game or GPU FOV acceptance\"}\n",passed);return 0;
}
