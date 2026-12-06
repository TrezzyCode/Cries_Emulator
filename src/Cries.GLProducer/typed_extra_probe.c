#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define PASS(x) do{passed++;printf("PASS %s\n",x);}while(0)
static unsigned passed;
static GLfloat scalar;
static GLint scalar_location;
static const GLubyte text[]="owned return pointer";
static void *const pointer=(void*)(uintptr_t)0x1234567887654321ull;
static HANDLE entered,release_call;
static void APIENTRY uniform(GLint location,GLfloat value){scalar_location=location;scalar=value;CHECK(GetLastError()==555);SetLastError(777);}
static const GLubyte *APIENTRY get_string(GLenum value){CHECK(value==0x1234&&GetLastError()==555);SetLastError(778);return text;}
static GLboolean APIENTRY is_buffer(GLuint value){CHECK(value==0x12345678);return 0x7f;}
static void APIENTRY depth(GLclampd a,GLclampd b){CHECK(a==.125&&b==.875);if(entered){SetEvent(entered);CHECK(WaitForSingleObject(release_call,5000)==WAIT_OBJECT_0);}}
static void APIENTRY get_pointer(GLenum a,GLenum b,void **out){CHECK(a==0x8892&&b==0x88bd);*out=pointer;}
static void APIENTRY get_data(GLenum target,GLintptr offset,GLsizeiptr size,void *out){CHECK(target==0x8892&&offset==(GLintptr)0x1234567887654321ull&&size==3);memset(out,0x5a,3);}
static GLenum APIENTRY client_wait(GLsync sync,GLbitfield mask,GLuint64 timeout){CHECK((void*)sync==pointer&&mask==0x12&&timeout==0xfedcba9876543210ull);return 0x911a;}
static void APIENTRY invalidate(GLenum target,GLsizei count,const GLenum *attachments){CHECK(target==GL_READ_FRAMEBUFFER&&count==2&&attachments==pointer&&GetLastError()==555);SetLastError(779);}
static void APIENTRY invalidate_sub(GLenum target,GLsizei count,const GLenum *attachments,GLint x,GLint y,GLsizei w,GLsizei h){CHECK(target==GL_DRAW_FRAMEBUFFER&&count==1&&attachments==pointer&&x==-7&&y==9&&w==31&&h==17&&GetLastError()==555);SetLastError(780);}
static void APIENTRY copy2d(GLenum target,GLint level,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){CHECK(target==GL_TEXTURE_2D&&level==2&&xo==3&&yo==4&&x==-7&&y==9&&w==31&&h==17&&GetLastError()==555);SetLastError(781);}
static void APIENTRY parameter_f(GLenum target,GLenum name,GLfloat value){CHECK(target==GL_TEXTURE_2D&&name==GL_TEXTURE_MIN_LOD&&value==.125f&&GetLastError()==555);SetLastError(782);}
static void APIENTRY parameter_fv(GLenum target,GLenum name,const GLfloat *values){CHECK(target==GL_TEXTURE_2D&&name==GL_TEXTURE_BORDER_COLOR&&(const void*)values==pointer&&GetLastError()==555);SetLastError(783);}
static void APIENTRY parameter_i(GLenum target,GLenum name,GLint value){CHECK(target==GL_TEXTURE_2D&&name==GL_TEXTURE_WRAP_S&&value==GL_CLAMP_TO_EDGE&&GetLastError()==555);SetLastError(784);}
static void APIENTRY parameter_iv(GLenum target,GLenum name,const GLint *values){CHECK(target==GL_TEXTURE_2D&&name==GL_TEXTURE_SWIZZLE_RGBA&&(const void*)values==pointer&&GetLastError()==555);SetLastError(785);}
static void APIENTRY upload2d(GLenum target,GLint level,GLint x,GLint y,GLsizei width,GLsizei height,GLenum format,GLenum type,const void *pixels){CHECK(target==GL_TEXTURE_2D&&level==2&&x==-3&&y==5&&width==31&&height==17&&format==GL_RGBA&&type==GL_UNSIGNED_BYTE&&pixels==pointer&&GetLastError()==555);SetLastError(786);}
static void APIENTRY image3d(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei d,GLint border,GLenum format,GLenum type,const void *data){CHECK(target==0x806f&&level==2&&internal==0x8058&&w==3&&h==5&&d==7&&border==0&&format==0x1908&&type==0x1401&&data==pointer);}
static uint64_t calls(const char *name){for(unsigned i=0;i<CvProducerSymbolCount();i++){CvResolvedSymbol s;CHECK(CvProducerSymbolGet(i,&s,sizeof(s)));if(!strcmp(s.name,name))return CvProducerSymbolCalls(i);}CHECK(0);return 0;}
static CvProducerReport status(void){CvProducerReport p;CHECK(CvProducerReportGet(&p,sizeof(p)));return p;}
typedef void(APIENTRY *DepthFn)(GLclampd,GLclampd);
static DWORD WINAPI other_thread(LPVOID p){((DepthFn)p)(.125,.875);return 0;}
static DWORD WINAPI release_serial(LPVOID unused){
 (void)unused;ULONGLONG until=GetTickCount64()+5000;CvProducerSubmission s;
 do{CHECK(GetTickCount64()<until&&CvProducerSubmissionGet(&s,sizeof(s)));if(!s.waiters)SwitchToThread();}while(!s.waiters);
 SetEvent(release_call);return 0;
}
static LONG WINAPI fault(EXCEPTION_POINTERS *p){fprintf(stderr,"OWNED_TYPED_EXTRA_EXCEPTION %lx\n",(unsigned long)p->ExceptionRecord->ExceptionCode);return EXCEPTION_EXECUTE_HANDLER;}
#define ERASE(fn) ((FARPROC)(void*)(fn))
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);SetUnhandledExceptionFilter(fault);
 CHECK(CvProducerStart(NULL,0));
 PFNGLINVALIDATEFRAMEBUFFERPROC discard=(PFNGLINVALIDATEFRAMEBUFFERPROC)(void*)CvProducerResolve("glInvalidateFramebuffer",ERASE(invalidate));
 SetLastError(555);discard(GL_READ_FRAMEBUFFER,2,pointer);CHECK(GetLastError()==779&&calls("glInvalidateFramebuffer")==1);PASS("typed framebuffer READ target, pointer and original error forwarded");
 PFNGLINVALIDATESUBFRAMEBUFFERPROC sub=(PFNGLINVALIDATESUBFRAMEBUFFERPROC)(void*)CvProducerResolve("glInvalidateSubFramebuffer",ERASE(invalidate_sub));
 SetLastError(555);sub(GL_DRAW_FRAMEBUFFER,1,pointer,-7,9,31,17);CHECK(GetLastError()==780&&calls("glInvalidateSubFramebuffer")==1);PASS("typed framebuffer subregion and DRAW target forwarded");
 typedef void(APIENTRY *Copy2DFn)(GLenum,GLint,GLint,GLint,GLint,GLint,GLsizei,GLsizei);Copy2DFn copy=(Copy2DFn)(void*)CvProducerResolve("glCopyTexSubImage2D",ERASE(copy2d));
 SetLastError(555);copy(GL_TEXTURE_2D,2,3,4,-7,9,31,17);CHECK(GetLastError()==781&&calls("glCopyTexSubImage2D")==1);PASS("typed 2D copy target and eight original arguments retained");
 typedef void(APIENTRY *ParamF)(GLenum,GLenum,GLfloat);typedef void(APIENTRY *ParamFV)(GLenum,GLenum,const GLfloat*);typedef void(APIENTRY *ParamI)(GLenum,GLenum,GLint);typedef void(APIENTRY *ParamIV)(GLenum,GLenum,const GLint*);
 ParamF pf=(ParamF)(void*)CvProducerResolve("glTexParameterf",ERASE(parameter_f));SetLastError(555);pf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,.125f);CHECK(GetLastError()==782&&calls("glTexParameterf")==1);PASS("parameter scalar float target/name/value forwarded exactly");
 ParamFV pfv=(ParamFV)(void*)CvProducerResolve("glTexParameterfv",ERASE(parameter_fv));SetLastError(555);pfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,pointer);CHECK(GetLastError()==783&&calls("glTexParameterfv")==1);PASS("parameter float-vector pointer not read or replaced");
 ParamI pi=(ParamI)(void*)CvProducerResolve("glTexParameteri",ERASE(parameter_i));SetLastError(555);pi(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);CHECK(GetLastError()==784&&calls("glTexParameteri")==1);PASS("parameter scalar integer forwarded exactly");
 ParamIV piv=(ParamIV)(void*)CvProducerResolve("glTexParameteriv",ERASE(parameter_iv));SetLastError(555);piv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,pointer);CHECK(GetLastError()==785&&calls("glTexParameteriv")==1);PASS("parameter integer-vector pointer not read or replaced");
 typedef void(APIENTRY *Upload2DFn)(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const void*);Upload2DFn upload=(Upload2DFn)(void*)CvProducerResolve("glTexSubImage2D",ERASE(upload2d));SetLastError(555);upload(GL_TEXTURE_2D,2,-3,5,31,17,GL_RGBA,GL_UNSIGNED_BYTE,pointer);CHECK(GetLastError()==786&&calls("glTexSubImage2D")==1);PASS("typed subimage target, nine arguments and untouched client/PBO pointer forwarded");
 CvProducerStop();CHECK(CvProducerStart(NULL,0));
 typedef void(APIENTRY *UniformFn)(GLint,GLfloat);
 FARPROC resolved=CvProducerResolve("glUniform1f",ERASE(uniform));CHECK(resolved!=ERASE(uniform)&&!status().coverage_incomplete&&calls("glUniform1f")==0);PASS("resolving a compiler-typed API is distinct from invoking an unmodeled mutation");
 SetLastError(555);((UniformFn)(void*)resolved)(-3,1.25f);CHECK(scalar_location==-3&&scalar==1.25f&&GetLastError()==777&&status().coverage_incomplete&&calls("glUniform1f")==1);PASS("scalar float and signed argument forwarding preserves original Win32 error");
 CHECK(CvProducerResolve("glUniform1f",resolved)==resolved);PASS("typed wrapper resolution remains idempotent");
 typedef const GLubyte*(APIENTRY *StringFn)(GLenum);FARPROC string=CvProducerResolve("glGetString",ERASE(get_string));CHECK(string!=ERASE(get_string));SetLastError(555);CHECK(((StringFn)(void*)string)(0x1234)==text&&GetLastError()==778);PASS("pointer return is forwarded exactly");
 typedef GLboolean(APIENTRY *BoolFn)(GLuint);FARPROC boolean=CvProducerResolve("glIsBuffer",ERASE(is_buffer));CHECK(boolean!=ERASE(is_buffer)&&((BoolFn)(void*)boolean)(0x12345678)==0x7f);PASS("byte return and unsigned integer argument retain ABI width");
 FARPROC range=CvProducerResolve("glDepthRange",ERASE(depth));CHECK(range!=ERASE(depth));((DepthFn)(void*)range)(.125,.875);PASS("double precision argument registers remain exact");
 typedef void(APIENTRY *PointerFn)(GLenum,GLenum,void**);FARPROC query=CvProducerResolve("glGetBufferPointerv",ERASE(get_pointer));CHECK(query!=ERASE(get_pointer));void *returned=NULL;((PointerFn)(void*)query)(0x8892,0x88bd,&returned);CHECK(returned==pointer);PASS("pointer-to-pointer output is not copied or truncated");
 typedef void(APIENTRY *DataFn)(GLenum,GLintptr,GLsizeiptr,void*);FARPROC data=CvProducerResolve("glGetBufferSubData",ERASE(get_data));CHECK(data!=ERASE(get_data));unsigned char bytes[5]={1,2,3,4,5};((DataFn)(void*)data)(0x8892,(GLintptr)0x1234567887654321ull,3,bytes+1);CHECK(bytes[0]==1&&bytes[1]==0x5a&&bytes[3]==0x5a&&bytes[4]==5);PASS("pointer-sized offset and output buffer boundaries preserved");
 typedef GLenum(APIENTRY *WaitFn)(GLsync,GLbitfield,GLuint64);FARPROC wait=CvProducerResolve("glClientWaitSync",ERASE(client_wait));CHECK(wait!=ERASE(client_wait)&&((WaitFn)(void*)wait)((GLsync)pointer,0x12,0xfedcba9876543210ull)==0x911a);PASS("64-bit timeout and opaque sync pointer retain all bits");
 typedef void(APIENTRY *ImageFn)(GLenum,GLint,GLint,GLsizei,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);FARPROC image=CvProducerResolve("glTexImage3D",ERASE(image3d));CHECK(image!=ERASE(image3d));((ImageFn)(void*)image)(0x806f,2,0x8058,3,5,7,0,0x1908,0x1401,pointer);PASS("ten-argument stack/register forwarding remains exact");
 CvProducerOverlap overlap;CHECK(CvProducerOverlapGet(&overlap,sizeof(overlap))&&!overlap.captured&&!status().history_lost);
 entered=CreateEventW(NULL,TRUE,FALSE,NULL);release_call=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(entered&&release_call);HANDLE thread=CreateThread(NULL,0,other_thread,(LPVOID)range,0,NULL);CHECK(thread&&WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
 CvProducerSubmission submission;CHECK(CvProducerSubmissionGet(&submission,sizeof(submission)));HANDLE releasing=submission.enabled?CreateThread(NULL,0,release_serial,NULL,0,NULL):NULL;if(submission.enabled)CHECK(releasing);
 SetLastError(555);((UniformFn)(void*)resolved)(-3,1.25f);SetEvent(release_call);CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);CloseHandle(thread);
 if(releasing){CHECK(WaitForSingleObject(releasing,5000)==WAIT_OBJECT_0);CloseHandle(releasing);CHECK(CvProducerOverlapGet(&overlap,sizeof(overlap))&&!overlap.captured&&!status().history_lost);PASS("experimental serial scope orders typed extras without losing history");}
 else{CHECK(CvProducerOverlapGet(&overlap,sizeof(overlap))&&overlap.captured&&!overlap.history_lost_before&&overlap.first_thread!=overlap.second_thread&&overlap.first_context==0&&overlap.second_context==0&&!strcmp(overlap.first_function,"glDepthRange")&&!strcmp(overlap.second_function,"glUniform1f"));PASS("first overlap records exact function pair before the unchanged global-loss policy triggers");}CloseHandle(entered);CloseHandle(release_call);entered=NULL;
 CHECK(calls("glUniform1f")==2&&calls("glDepthRange")==2&&calls("glGetString")==1);PASS("observed invocation counts are independent of resolver request counts");
 CHECK(!CvProducerOverlapGet(&overlap,sizeof(overlap)-1)&&CvProducerSymbolCalls(511)==0);PASS("diagnostic ABI sizes and invalid counter indexes are guarded");
 CHECK(status().read_only&&status().write_plans==0);CvProducerStop();SetLastError(555);CHECK(((StringFn)(void*)string)(0x1234)==text&&GetLastError()==778&&!status().recording);PASS("stop retains cached ABI dispatch without loading a game or modifying GL state");
 printf("{\"passed\":%u,\"scope\":\"Owned ABI callbacks plus first-overlap diagnostics; GPU transparency validated separately\",\"runtimeIntegrated\":false,\"writePlans\":0}\n",passed);return 0;
}
