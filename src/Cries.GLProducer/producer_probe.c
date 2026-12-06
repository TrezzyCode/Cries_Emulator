#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#include "import_binder.h"
#define W 160
#define H 120
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s (win32=%lu)\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
static unsigned passed;
static const char vertex_head[]="#version 130\n";
static const char vertex_body[]="uniform vec4 vp[4];void main(){gl_Position=vp[0]*gl_Vertex.x+vp[1]*gl_Vertex.y+vp[2]*gl_Vertex.z+vp[3]*gl_Vertex.w;}";
static const char fragment_source[]="#version 130\nuniform vec4 color;void main(){gl_FragColor=color;}";
static HMODULE gl_module;
static int tracked;
typedef PROC(WINAPI *ResolverFn)(LPCSTR);
typedef HGLRC(WINAPI *CreateFn)(HDC);
typedef BOOL(WINAPI *MakeFn)(HDC,HGLRC);
typedef BOOL(WINAPI *DeleteFn)(HGLRC);
static ResolverFn resolve_ext;
static CreateFn create_context;
static MakeFn make_current;
static DeleteFn delete_context;
static MakeFn unwrapped_make;
/* Independent IAT readback of this owned executable's actual compiler import. */
extern PVOID __imp_GetProcAddress;
static DWORD import_protection(void){MEMORY_BASIC_INFORMATION info;CHECK(VirtualQuery((const void*)&__imp_GetProcAddress,&info,sizeof(info))==sizeof(info));return info.Protect;}
static HDC dc;static HWND window;static HGLRC context;
static unsigned char baseline[W*H*3],image[W*H*3];
static FARPROC legacy(const char *name){FARPROC p=GetProcAddress(gl_module,name);CHECK(p);return tracked?CvProducerResolve(name,p):p;}
static void *extension(const char *name){PROC p=resolve_ext(name);CHECK(p&&p!=(PROC)1&&p!=(PROC)2&&p!=(PROC)3&&p!=(PROC)-1);return (void*)p;}
#define LEGACY(result,name,args) typedef result(APIENTRY *name##Fn)args;name##Fn name=(name##Fn)(void*)legacy("gl" #name)
#define EXT(result,name,args) typedef result(APIENTRY *name##Fn)args;name##Fn name=(name##Fn)extension("gl" #name)
static void open_surface(void){
 create_context=(CreateFn)(void*)legacy("wglCreateContext");make_current=(MakeFn)(void*)legacy("wglMakeCurrent");delete_context=(DeleteFn)(void*)legacy("wglDeleteContext");resolve_ext=(ResolverFn)(void*)legacy("wglGetProcAddress");
 window=CreateWindowExA(0,"STATIC","Cries owned read-only producer fixture",WS_POPUP,-32000,-32000,W,H,NULL,NULL,GetModuleHandleA(NULL),NULL);CHECK(window);dc=GetDC(window);CHECK(dc);
 PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=24;p.cDepthBits=24;
 int format=ChoosePixelFormat(dc,&p);CHECK(format&&SetPixelFormat(dc,format,&p));context=create_context(dc);CHECK(context&&make_current(dc,context));
}
static void close_surface(void){CHECK(make_current(NULL,NULL));CHECK(delete_context(context));ReleaseDC(window,dc);DestroyWindow(window);}
static void projection(float m[16],double fov){memset(m,0,16*sizeof(float));double y=1/tan(fov*3.141592653589793/360);m[0]=(float)(y*H/W);m[5]=(float)y;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static GLuint render(void){
 EXT(GLuint,CreateShader,(GLenum));EXT(void,ShaderSource,(GLuint,GLsizei,const char *const*,const GLint*));EXT(void,CompileShader,(GLuint));EXT(void,GetShaderiv,(GLuint,GLenum,GLint*));
 EXT(GLuint,CreateProgram,(void));EXT(void,AttachShader,(GLuint,GLuint));EXT(void,LinkProgram,(GLuint));EXT(void,GetProgramiv,(GLuint,GLenum,GLint*));EXT(void,UseProgram,(GLuint));
 EXT(void,GetActiveUniform,(GLuint,GLuint,GLsizei,GLsizei*,GLint*,GLenum*,char*));EXT(GLint,GetUniformLocation,(GLuint,const char*));EXT(void,Uniform4fv,(GLint,GLsizei,const GLfloat*));EXT(void,Uniform4f,(GLint,GLfloat,GLfloat,GLfloat,GLfloat));EXT(void,GetUniformfv,(GLuint,GLint,GLfloat*));EXT(void,BindFramebuffer,(GLenum,GLuint));
 LEGACY(void,Viewport,(GLint,GLint,GLsizei,GLsizei));LEGACY(void,Enable,(GLenum));LEGACY(void,Disable,(GLenum));LEGACY(void,DepthMask,(GLboolean));LEGACY(void,DepthFunc,(GLenum));LEGACY(void,ColorMask,(GLboolean,GLboolean,GLboolean,GLboolean));LEGACY(void,ClearDepth,(GLdouble));LEGACY(void,ClearColor,(GLfloat,GLfloat,GLfloat,GLfloat));LEGACY(void,Clear,(GLbitfield));LEGACY(void,Begin,(GLenum));LEGACY(void,Vertex3f,(GLfloat,GLfloat,GLfloat));LEGACY(void,End,(void));
 GLuint vs=CreateShader(CV_GL_VERTEX),fs=CreateShader(CV_GL_FRAGMENT);const char *parts[2]={vertex_head,vertex_body};GLint lengths[2]={-1,(GLint)strlen(vertex_body)};ShaderSource(vs,2,parts,lengths);CompileShader(vs);
 char fragment_with_tail[512];snprintf(fragment_with_tail,sizeof(fragment_with_tail),"%sIgnored source tail",fragment_source);const char *source=fragment_with_tail;GLint length=(GLint)strlen(fragment_source);ShaderSource(fs,1,&source,&length);CompileShader(fs);GLint valid=0;GetShaderiv(vs,0x8b81,&valid);CHECK(valid);GetShaderiv(fs,0x8b81,&valid);CHECK(valid);
 GLuint program=CreateProgram();AttachShader(program,vs);AttachShader(program,fs);LinkProgram(program);GetProgramiv(program,0x8b82,&valid);CHECK(valid);UseProgram(program);
 GLint count=0;GetProgramiv(program,0x8b86,&count);for(GLint i=0;i<count;i++){char name[96]={0};GLsizei n=0;GLint size=0;GLenum type=0;GetActiveUniform(program,i,sizeof(name),&n,&size,&type,name);}
 GLint locations[4];for(unsigned i=0;i<4;i++){char name[16];snprintf(name,sizeof(name),"vp[%u]",i);locations[i]=GetUniformLocation(program,name);CHECK(locations[i]>=0);}GLint color=GetUniformLocation(program,"color");CHECK(color>=0);
 BindFramebuffer(0x8d40,0);Viewport(0,0,W,H);Disable(GL_BLEND);Disable(GL_DITHER);Disable(GL_SCISSOR_TEST);Enable(GL_DEPTH_TEST);DepthMask(GL_TRUE);DepthFunc(GL_LEQUAL);ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);ClearDepth(1);ClearColor(.03f,.04f,.05f,1);Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 float matrix[16];projection(matrix,60);Uniform4f(color,.15f,.4f,.25f,1);Uniform4fv(locations[0],4,matrix);Begin(GL_TRIANGLES);Vertex3f(-1,-.8f,-2);Vertex3f(1,-.8f,-2);Vertex3f(0,.8f,-2);End();
 Clear(GL_DEPTH_BUFFER_BIT);projection(matrix,40);Uniform4f(color,.1f,.65f,.9f,1);Uniform4fv(locations[0],4,matrix);Begin(GL_TRIANGLES);Vertex3f(.12f,-.35f,-1.5f);Vertex3f(.65f,-.35f,-1.5f);Vertex3f(.5f,-.05f,-1.5f);End();
 float returned[16];for(unsigned i=0;i<4;i++)GetUniformfv(program,locations[i],returned+i*4);CHECK(!memcmp(matrix,returned,sizeof(matrix)));
 glFinish();glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,image);CHECK(glGetError()==GL_NO_ERROR);
 typedef BOOL(WINAPI *SwapFn)(HDC);FARPROC swap=GetProcAddress(GetModuleHandleW(L"gdi32.dll"),"SwapBuffers");CHECK(swap);if(tracked)swap=CvProducerResolve("SwapBuffers",swap);CHECK(((SwapFn)(void*)swap)(dc));return program;
}
static CvObservedCatalog diagnostic(void){CvObservedCatalog c={0};char text[1024];snprintf(text,sizeof(text),"%s%s",vertex_head,vertex_body);CHECK(CvObserverHash(text,strlen(text),c.vertex));CHECK(CvObserverHash(fragment_source,strlen(fragment_source),c.fragment));c.matrix_name="vp";c.role=CV_WEAPON;c.transform_accepted=1;return c;}
static CvProducerReport status(void){CvProducerReport s;CHECK(CvProducerReportGet(&s,sizeof(s)));return s;}
static int mock_values[4];
static void APIENTRY other_viewport(GLint x,GLint y,GLsizei width,GLsizei height){mock_values[0]=x;mock_values[1]=y;mock_values[2]=width;mock_values[3]=height;}
static HANDLE entered,release_call;
static void APIENTRY error_binary(GLuint program,GLenum format,const void *binary,GLsizei length){(void)program;(void)format;(void)binary;(void)length;SetLastError(777);}
static void APIENTRY blocking_uniform(GLint location,GLsizei count,GLboolean transpose,const GLfloat *values){(void)location;(void)count;(void)transpose;(void)values;SetEvent(entered);CHECK(WaitForSingleObject(release_call,5000)==WAIT_OBJECT_0);}
typedef void(APIENTRY *MatrixFn)(GLint,GLsizei,GLboolean,const GLfloat*);
static DWORD WINAPI worker(LPVOID pointer){MatrixFn function=(MatrixFn)pointer;function(0,0,GL_FALSE,NULL);return 0;}
static DWORD WINAPI release_serial_waiter(LPVOID unused){
 (void)unused;ULONGLONG until=GetTickCount64()+5000;CvProducerSubmission s;
 do{CHECK(GetTickCount64()<until&&CvProducerSubmissionGet(&s,sizeof(s)));if(!s.waiters)SwitchToThread();}while(!s.waiters);
 SetEvent(release_call);return 0;
}
/* Owned QA executable only: log faults and exit; never install this handler in
   the emulator, swallow a game/driver failure, or alter system WER settings. */
static LONG WINAPI fixture_fault(EXCEPTION_POINTERS *exception){
 EXCEPTION_RECORD *record=exception->ExceptionRecord;HMODULE module=NULL;
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)record->ExceptionAddress,&module);
 fprintf(stderr,"OWNED_FIXTURE_EXCEPTION code=0x%lx instruction=%p module=%p rva=0x%llx access=%llu address=%p\n",(unsigned long)record->ExceptionCode,record->ExceptionAddress,(void*)module,(unsigned long long)((uintptr_t)record->ExceptionAddress-(uintptr_t)module),(unsigned long long)(record->NumberParameters?record->ExceptionInformation[0]:0),(void*)(record->NumberParameters>1?record->ExceptionInformation[1]:0));
 return EXCEPTION_EXECUTE_HANDLER;
}
int main(int argc,char **argv){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);SetUnhandledExceptionFilter(fixture_fault);
 gl_module=LoadLibraryW(L"opengl32.dll");CHECK(gl_module);
 unwrapped_make=(MakeFn)(void*)GetProcAddress(gl_module,"wglMakeCurrent");CHECK(unwrapped_make);
 tracked=0;open_surface();render();memcpy(baseline,image,sizeof(image));unsigned colored=0;for(unsigned i=0;i<W*H;i++)if(image[i*3+2]>180)colored++;CHECK(colored>50);close_surface();PASS("baseline actual OpenGL scene has nonempty foreground");
 CvObservedCatalog catalog=diagnostic();CHECK(CvProducerStart(&catalog,1));CHECK(!CvProducerStart(&catalog,1));PASS("explicit initialization and duplicate-start guard");
 int import_mode=argc==2;
 PVOID saved_import=__imp_GetProcAddress;DWORD saved_protection=import_protection();
 if(import_mode){CHECK(strlen(argv[1])==64);unsigned char expected[32],wrong[32]={0};for(unsigned i=0;i<32;i++){unsigned byte=0;CHECK(sscanf(argv[1]+i*2,"%2x",&byte)==1);expected[i]=(unsigned char)byte;}
  CHECK(!CvImportsBindOwned(GetModuleHandleW(NULL),wrong));PASS("owned import binder refuses incorrect file hash before patching");
  CHECK(!CvImportsBindOwned(gl_module,expected));PASS("owned import binder refuses foreign modules including OpenGL system library");
  CHECK(CvImportsBindOwned(GetModuleHandleW(NULL),expected));CvImportReport binding;CHECK(CvImportsReportGet(&binding,sizeof(binding))&&binding.bound&&binding.patches>0&&binding.fixture_only);PASS("hash-guarded owned PE import seam installed");
  CHECK(__imp_GetProcAddress!=saved_import&&import_protection()==saved_protection);PASS("actual compiler IAT changed while original page protection was retained");
 }
 tracked=import_mode?0:1;open_surface();render();CHECK(!memcmp(baseline,image,sizeof(image)));PASS("resolver forwarders preserve exact actual GPU pixels");
 CvProducerReport normal=status();CHECK(normal.abi==1&&normal.recording&&normal.read_only&&!normal.history_lost&&!normal.coverage_incomplete&&normal.calls>40&&normal.draw_calls==2&&normal.swap_calls==1&&normal.created_contexts==1&&normal.recognized_matrix_draws==2&&normal.write_plans==0);PASS("real calls automatically feed native lifecycle uniform draw and swap observations");
 {typedef void(APIENTRY *ArraysFn)(GLenum,GLint,GLsizei);typedef void(APIENTRY *ElementsFn)(GLenum,GLsizei,GLenum,const void*);ArraysFn arrays=(ArraysFn)(void*)legacy("glDrawArrays");ElementsFn elements=(ElementsFn)(void*)legacy("glDrawElements");
  const float vertices[18]={-.4f,-.1f,-1.3f,-.1f,-.1f,-1.3f,-.25f,.2f,-1.3f,.1f,-.1f,-1.3f,.4f,-.1f,-1.3f,.25f,.2f,-1.3f};const unsigned short indices[3]={3,4,5};
  glClear(GL_DEPTH_BUFFER_BIT);glEnableClientState(GL_VERTEX_ARRAY);glVertexPointer(3,GL_FLOAT,0,vertices);arrays(GL_TRIANGLES,0,3);elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,indices);glDisableClientState(GL_VERTEX_ARRAY);glFinish();unsigned char left[3],right[3];glReadPixels(48,60,1,1,GL_RGB,GL_UNSIGNED_BYTE,left);glReadPixels(112,60,1,1,GL_RGB,GL_UNSIGNED_BYTE,right);
  CHECK(glGetError()==GL_NO_ERROR&&left[2]>180&&right[2]>180&&status().draw_calls==normal.draw_calls+2);PASS("actual DrawArrays and DrawElements preserve arguments and draw both triangles");
 }
 typedef HGLRC(WINAPI *AttribFn)(HDC,HGLRC,const int*);AttribFn attrib=(AttribFn)extension("wglCreateContextAttribsARB");HGLRC sibling=attrib(dc,context,NULL);CHECK(sibling);CHECK(delete_context(sibling));CHECK(status().created_contexts==2&&!status().context_mismatches);PASS("actual shared context creation and deletion forward correctly");
 CHECK(make_current(NULL,NULL)&&make_current(dc,context));render();CHECK(!memcmp(baseline,image,sizeof(image))&&!status().history_lost);PASS("observed context unbind and rebind preserve actual rendering");
 FARPROC viewport=legacy("glViewport");CHECK(CvProducerResolve("glViewport",viewport)==viewport);PASS("resolver is idempotent when given an existing wrapper");
 {LEGACY(void,Scissor,(GLint,GLint,GLsizei,GLsizei));Scissor(3,5,W-6,H-10);GLint box[4]={0};glGetIntegerv(GL_SCISSOR_BOX,box);CHECK(box[0]==3&&box[1]==5&&box[2]==W-6&&box[3]==H-10);Scissor(0,0,W,H);
  uint64_t scissor_calls=0,resolver_calls=0;for(unsigned i=0;i<CvProducerSymbolCount();i++){CvResolvedSymbol s;CHECK(CvProducerSymbolGet(i,&s,sizeof(s)));if(!strcmp(s.name,"glScissor"))scissor_calls=CvProducerSymbolCalls(i);if(!strcmp(s.name,"wglGetProcAddress"))resolver_calls=CvProducerSymbolCalls(i);}
  CHECK(scissor_calls==2&&resolver_calls>2&&!status().history_lost);PASS("new typed scissor event preserves box and has a distinct resolver invocation tag");
 }
 CHECK(CvProducerResolve("glUseProgram",NULL)==NULL&&CvProducerResolve("glUseProgram",(FARPROC)1)==(FARPROC)1);PASS("invalid WGL procedure sentinels pass through unchanged");
 {EXT(void,UseProgram,(GLuint));GLint before=0,after=0;glGetIntegerv(0x8b8d,&before);UseProgram(0x7fffffffu);glGetIntegerv(0x8b8d,&after);CHECK(before>0&&before==after&&glGetError()==GL_INVALID_VALUE&&glGetError()==GL_NO_ERROR&&!status().history_lost);PASS("failed actual program bind preserves old binding and original GL error without losing tracked identity");}
 {CHECK(!status().history_lost);EXT(GLuint,CreateProgram,(void));EXT(void,AttachShader,(GLuint,GLuint));GLuint invalid=CreateProgram();AttachShader(invalid,0);CHECK(glGetError()!=GL_NO_ERROR&&glGetError()==GL_NO_ERROR&&status().history_lost);PASS("inner observer failure propagates to producer health without a pointer or context mismatch");}
 {typedef void(APIENTRY *BinaryFn)(GLuint,GLenum,const void*,GLsizei);BinaryFn error=(BinaryFn)(void*)CvProducerResolve("glProgramBinary",(FARPROC)(void*)error_binary);SetLastError(55);error(0,0,NULL,0);CHECK(GetLastError()==777);PASS("forwarder preserves original Win32 last-error despite observation");}
 LEGACY(void,Enable,(GLenum));Enable(0xffffffffu);CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);CHECK(status().coverage_incomplete);PASS("original GL error remains observable and unsupported state is flagged");
 FARPROC original=GetProcAddress(gl_module,"glColorMask");CHECK(CvProducerResolve("glUncoveredMutationForFixture",original)==original&&status().coverage_incomplete);PASS("unknown resolved symbol forwards original and reports incomplete coverage");
 FARPROC alternate=CvProducerResolve("glViewport",(FARPROC)(void*)other_viewport);CHECK(alternate==(FARPROC)(void*)other_viewport);((void(APIENTRY*)(GLint,GLint,GLsizei,GLsizei))(void*)alternate)(1,2,3,4);CHECK(mock_values[0]==1&&mock_values[3]==4&&status().pointer_conflicts==1&&status().history_lost);PASS("conflicting procedure pointer never silently replaces original dispatch");
 entered=CreateEventW(NULL,TRUE,FALSE,NULL);release_call=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(entered&&release_call);FARPROC block=CvProducerResolve("glUniformMatrix4fv",(FARPROC)(void*)blocking_uniform);HANDLE thread=CreateThread(NULL,0,worker,(LPVOID)block,0,NULL);CHECK(thread&&WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
 CvProducerSubmission submission;CHECK(CvProducerSubmissionGet(&submission,sizeof(submission)));HANDLE releasing=submission.enabled?CreateThread(NULL,0,release_serial_waiter,NULL,0,NULL):NULL;if(submission.enabled)CHECK(releasing);
 ((void(APIENTRY*)(GLint,GLint,GLsizei,GLsizei))(void*)viewport)(0,0,W,H);SetEvent(release_call);CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);CloseHandle(thread);
 if(releasing){CHECK(WaitForSingleObject(releasing,5000)==WAIT_OBJECT_0);CloseHandle(releasing);CHECK(!status().overlapping_calls);PASS("experimental serial forwarding waits for restoration scope before actual GPU work");}
 else{CHECK(status().overlapping_calls>0);PASS("overlapping owned callbacks taint history without serializing driver calls");}CloseHandle(entered);CloseHandle(release_call);
 CHECK(unwrapped_make(NULL,NULL));((void(APIENTRY*)(GLint,GLint,GLsizei,GLsizei))(void*)viewport)(0,0,W,H);CHECK(status().context_mismatches>0);CHECK(make_current(dc,context));PASS("bypassed context transition is detected against actual WGL context");
 render();CHECK(!memcmp(baseline,image,sizeof(image)));PASS("tainted observer continues forwarding original GPU work");
 CvProducerReport final=status();CHECK(final.write_plans==0&&final.read_only);PASS("producer remains read-only even when caller catalog requested admission");close_surface();
 if(import_mode){CHECK(CvImportsUnbindOwned());CvImportReport binding;CHECK(CvImportsReportGet(&binding,sizeof(binding))&&!binding.bound&&!binding.patches&&!binding.conflicts);PASS("owned import seam reports successful unbind");
  CHECK(__imp_GetProcAddress==saved_import&&import_protection()==saved_protection);PASS("independent IAT pointer and page-protection readback match original");
 }
 CvProducerStop();CHECK(!status().recording);PASS("stop disables recording without changing forwarded dispatch");
 tracked=0;open_surface();CHECK(CvProducerStart(&catalog,1)&&status().history_lost&&status().coverage_incomplete);CvProducerStop();close_surface();PASS("late initialization with preexisting current context is marked incomplete");
 printf("{\"passed\":%u,\"ownedImportBinding\":%s,\"normalObservedCalls\":%llu,\"normalObservedDrawCalls\":%llu,\"normalRecognizedMatrixDraws\":%llu,\"normalHistoryLost\":false,\"negativeTestsDetectedOverlaps\":%llu,\"negativeTestsDetectedContextMismatch\":%llu,\"writePlans\":0,\"runtimeIntegrated\":false,\"scope\":\"Owned actual GL resolver/import seam, not installed HD-Player interception\"}\n",passed,import_mode?"true":"false",(unsigned long long)normal.calls,(unsigned long long)normal.draw_calls,(unsigned long long)normal.recognized_matrix_draws,(unsigned long long)final.overlapping_calls,(unsigned long long)final.context_mismatches);
 return 0;
}
