#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(CRIES_CACHE_STATIC) && !defined(CRIES_TEST_SHARED)
#define CRIES_CACHE_STATIC
#endif
#include "../binding_cache.h"

typedef void (APIENTRY *GenBuffers)(GLsizei,GLuint*);
typedef void (APIENTRY *DeleteBuffers)(GLsizei,const GLuint*);
typedef void (APIENTRY *BindBuffer)(GLenum,GLuint);
typedef void (APIENTRY *BufferData)(GLenum,ptrdiff_t,const void*,GLenum);
typedef void (APIENTRY *GetBufferSubData)(GLenum,ptrdiff_t,ptrdiff_t,void*);
static GenBuffers gen;
static DeleteBuffers del;
static BindBuffer raw_bind;
static BufferData upload;
static GetBufferSubData readback;
typedef struct { HWND window; HDC dc; HGLRC context; } Surface;
typedef struct { HGLRC current; uint64_t generation; unsigned forwards,queries; } Driver;
static unsigned passed;
#define REQUIRE(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s (win32=%lu)\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);} } while(0)
#define PASS(name) do {passed++;fprintf(stderr,"PASS %s\n",name);} while(0)
static void *proc(const char *name) {
    PROC p=wglGetProcAddress(name);
    REQUIRE(p && p!=(PROC)1 && p!=(PROC)2 && p!=(PROC)3 && p!=(PROC)-1);
    return (void *)p;
}
static Surface surface(void) {
    Surface s={0};
    /* Owned test surface only. It is never shown or activated. */
    s.window=CreateWindowExA(0,"STATIC","Cries isolated GL test",WS_POPUP,
                            -32000,-32000,16,16,NULL,NULL,GetModuleHandleA(NULL),NULL);
    REQUIRE(s.window); s.dc=GetDC(s.window);REQUIRE(s.dc);
    PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;
    p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=24;p.cDepthBits=24;p.iLayerType=PFD_MAIN_PLANE;
    int format=ChoosePixelFormat(s.dc,&p);REQUIRE(format && SetPixelFormat(s.dc,format,&p));
    s.context=wglCreateContext(s.dc);REQUIRE(s.context);return s;
}
static void close_surface(Surface s) {
    wglDeleteContext(s.context);ReleaseDC(s.window,s.dc);DestroyWindow(s.window);
}
static CbContext identity(Driver *d) {
    return (CbContext){(uintptr_t)d->current,d->generation,1,1,1,CB_BIND_QUERY_SUPPORTED};
}
static void forward(void *u,uint32_t target,uint32_t buffer) {
    Driver *d=u;d->forwards++;raw_bind(target,buffer);
}
static int query(void *u,const CbContext *expected,uint32_t *actual) {
    Driver *d=u;d->queries++;
    if ((uintptr_t)wglGetCurrentContext()!=expected->context ||
        expected->context_generation!=d->generation) return 0;
    GLint value=0;glGetIntegerv(0x8f37,&value);*actual=(uint32_t)value;return 1;
}
static int cached(CbCache *cache,Driver *d,GLuint buffer) {
    uint64_t t=CriesCacheBegin(cache,identity(d),1,CB_BIND_COMMAND);
    int result=CriesCacheBind(cache,1,CB_COPY_WRITE_BUFFER,buffer,forward,query,d);
    CriesCacheEnd(cache,t,1);return result;
}
static double seconds(void) {
    LARGE_INTEGER counter,frequency;QueryPerformanceCounter(&counter);QueryPerformanceFrequency(&frequency);
    return (double)counter.QuadPart/(double)frequency.QuadPart;
}
/* ~10.5% duplicate bind calls. Timings measure this isolated binding loop only;
   they exclude the cost of tracking unrelated renderer commands. */
static double bench(int mode,Driver *d,GLuint *buffers,unsigned count) {
    CbCache *cache=CriesCacheCreate();REQUIRE(cache);CriesCacheSetMode(cache,(uint32_t)(mode<0?CB_OFF:mode));
    unsigned index=0;double start=seconds();
    for(unsigned i=0;i<count;i++) {
        if(i%200>=21) index^=1;
        if(mode<0) raw_bind(CB_COPY_WRITE_BUFFER,buffers[index]);
        else cached(cache,d,buffers[index]);
    }
    double elapsed=seconds()-start;CriesCacheDestroy(cache);return elapsed*1e9/count;
}
static int compare_double(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;return (x>y)-(x<y);
}
int main(void) {
    Surface a=surface(),b=surface();REQUIRE(wglShareLists(a.context,b.context));
    REQUIRE(wglMakeCurrent(a.dc,a.context));
    const char *version=(const char*)glGetString(GL_VERSION);
    const char *vendor=(const char*)glGetString(GL_VENDOR);
    const char *renderer=(const char*)glGetString(GL_RENDERER);
    REQUIRE(version&&vendor&&renderer);
    int major=0,minor=0;sscanf(version,"%d.%d",&major,&minor);REQUIRE(major>3||(major==3&&minor>=1));
    gen=(GenBuffers)proc("glGenBuffers");del=(DeleteBuffers)proc("glDeleteBuffers");
    raw_bind=(BindBuffer)proc("glBindBuffer");upload=(BufferData)proc("glBufferData");
    readback=(GetBufferSubData)proc("glGetBufferSubData");
    Driver d={a.context,1,0,0};GLuint buffers[2];gen(2,buffers);REQUIRE(glGetError()==GL_NO_ERROR);
    CbCache *cache=CriesCacheCreate();REQUIRE(cache);CriesCacheSetMode(cache,CB_VERIFIED);
    REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);
    REQUIRE(cached(cache,&d,buffers[0])==CB_SKIPPED);REQUIRE(glGetError()==GL_NO_ERROR);PASS("real driver adjacent bind");
    uint32_t source[16],output[16];for(unsigned i=0;i<16;i++)source[i]=0x12340000u+i;
    upload(CB_COPY_WRITE_BUFFER,sizeof(source),source,0x88e8);
    readback(CB_COPY_WRITE_BUFFER,0,sizeof(output),output);REQUIRE(memcmp(source,output,sizeof(source))==0);PASS("upload and readback unchanged");
    /* A raw unbind simulates an unannounced stale-cache case. Query must catch it. */
    raw_bind(CB_COPY_WRITE_BUFFER,0);REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);REQUIRE(CriesCacheGetStats(cache).mismatches==1);PASS("actual binding overrides stale candidate");
    REQUIRE(cached(cache,&d,buffers[0])==CB_SKIPPED);
    raw_bind(0xffffffffu,buffers[0]);
    REQUIRE(cached(cache,&d,buffers[0])==CB_SKIPPED);
    REQUIRE(glGetError()==GL_INVALID_ENUM);REQUIRE(glGetError()==GL_NO_ERROR);PASS("existing GL error preserved");
    del(1,&buffers[0]);GLint actual=-1;glGetIntegerv(CB_COPY_WRITE_BUFFER,&actual);REQUIRE(actual==0);
    CriesCacheInvalidate(cache);gen(1,&buffers[0]);
    REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);PASS("real deletion and fresh object");
    REQUIRE(wglMakeCurrent(b.dc,b.context));d.current=b.context;
    REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);
    for(unsigned i=0;i<16;i++)source[i]^=0xa5a5a5a5u;
    upload(CB_COPY_WRITE_BUFFER,sizeof(source),source,0x88e8);
    uint64_t event=CriesCacheBegin(cache,identity(&d),1,CB_OTHER_COMMAND);CriesCacheEnd(cache,event,1);
    REQUIRE(wglMakeCurrent(a.dc,a.context));d.current=a.context;
    REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);
    readback(CB_COPY_WRITE_BUFFER,0,sizeof(output),output);REQUIRE(memcmp(source,output,sizeof(source))==0);PASS("shared context update remains visible");
    REQUIRE(cached(cache,&d,buffers[0])==CB_SKIPPED);d.generation++;
    REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);PASS("context generation invalidates");
    CriesCacheSetMode(cache,CB_SHADOW);cached(cache,&d,buffers[0]);
    unsigned before=d.forwards;REQUIRE(cached(cache,&d,buffers[0])==CB_FORWARDED);REQUIRE(d.forwards==before+1);PASS("shadow mode invokes actual driver");
    REQUIRE(glGetError()==GL_NO_ERROR);
    double raw[7],off[7],verified[7];
    bench(-1,&d,buffers,10000);bench(CB_VERIFIED,&d,buffers,10000);
    for(unsigned i=0;i<7;i++) {
        if(i&1){verified[i]=bench(CB_VERIFIED,&d,buffers,200000);raw[i]=bench(-1,&d,buffers,200000);}
        else{raw[i]=bench(-1,&d,buffers,200000);verified[i]=bench(CB_VERIFIED,&d,buffers,200000);}
        off[i]=bench(CB_OFF,&d,buffers,200000);
    }
    qsort(raw,7,sizeof(double),compare_double);qsort(off,7,sizeof(double),compare_double);qsort(verified,7,sizeof(double),compare_double);
    CbStats stats=CriesCacheGetStats(cache);
    printf("{\"status\":\"passed\",\"driverTestsPassed\":%u,\"glVersion\":\"%s\",\"vendor\":\"%s\",\"renderer\":\"%s\",",passed,version,vendor,renderer);
    printf("\"medianNsPerBinding\":{\"original\":%.3f,\"coreOff\":%.3f,\"verified\":%.3f},\"verifiedVsOriginalPercent\":%.3f,",raw[3],off[3],verified[3],(verified[3]/raw[3]-1)*100);
    printf("\"rounds\":7,\"bindingsPerRound\":200000,\"approxDuplicatePercent\":10.5,\"testStats\":{\"forwarded\":%llu,\"skipped\":%llu},",(unsigned long long)stats.forwarded,(unsigned long long)stats.skipped);
    printf("\"scope\":\"Isolated GL binding loop; not emulator or game FPS. Unrelated-command tracking overhead excluded.\"}\n");
    CriesCacheDestroy(cache);del(2,buffers);wglMakeCurrent(NULL,NULL);close_surface(b);close_surface(a);return 0;
}
