#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "producer.h"
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static HMODULE system_gl;
static HGLRC(WINAPI *CreateContext)(HDC);static BOOL(WINAPI *MakeCurrent)(HDC,HGLRC);
static BOOL(WINAPI *DeleteContext)(HGLRC);static BOOL(WINAPI *ShareLists)(HGLRC,HGLRC);
static void(APIENTRY *Begin)(GLenum);static void(APIENTRY *End)(void);
static void(APIENTRY *DrawArrays)(GLenum,GLint,GLsizei);static void(APIENTRY *DrawElements)(GLenum,GLsizei,GLenum,const void*);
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
static const char *vertex="#version 130\nuniform vec4 hlslcc_mtx4x4unity_ObjectToWorld[4];void main(){gl_Position=mat4(hlslcc_mtx4x4unity_ObjectToWorld[0],hlslcc_mtx4x4unity_ObjectToWorld[1],hlslcc_mtx4x4unity_ObjectToWorld[2],hlslcc_mtx4x4unity_ObjectToWorld[3])*gl_Vertex;}";
static const char *fragment="#version 130\nvoid main(){gl_FragColor=vec4(.2,.8,.4,1);}";
static const char *names[4]={"hlslcc_mtx4x4unity_ObjectToWorld[0]","hlslcc_mtx4x4unity_ObjectToWorld[1]","hlslcc_mtx4x4unity_ObjectToWorld[2]","hlslcc_mtx4x4unity_ObjectToWorld[3]"};
static GLint loc[4];static CvSubmittedSnapshot result;
static CvSubmittedRecord records[64];static CvSubmittedRecordReport record_report;
static unsigned worker_checks,worker_count;static HANDLE worker_ready;
#define WCHECK(x) do{worker_checks++;if(!(x)){fprintf(stderr,"FAIL worker line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static DWORD WINAPI consume_records(LPVOID unused){
 (void)unused;SetEvent(worker_ready);ULONGLONG limit=GetTickCount64()+5000;uint64_t next=1;
 while(GetTickCount64()<limit){
  CvSubmittedRecord batch[16];unsigned n=CvProducerSubmittedRecordDrain(4,batch,sizeof(batch));
  for(unsigned i=0;i<n;i++){
   WCHECK(batch[i].request==4&&batch[i].ordinal==next++&&batch[i].mode==4&&batch[i].count==3);
   WCHECK(batch[i].snapshot.key.program!=0&&batch[i].snapshot.last_submit<=batch[i].tick);
   worker_count++;
  }
  CvSubmittedRecordReport status;WCHECK(CvProducerSubmittedRecordReport(4,&status,sizeof(status)));
  WCHECK(status.status!=CV_SUBMITTED_LOST&&status.status!=CV_SUBMITTED_CAPACITY);
  if(status.status!=CV_SUBMITTED_ACTIVE&&!status.queued)return worker_count==100?0:1;
  Sleep(1);
 }
 return 1;
}
static FARPROC legacy(const char *name){FARPROC p=GetProcAddress(system_gl,name);CHECK(p);return CvProducerResolve(name,p);}
static void *raw(const char *name){void *p=(void*)wglGetProcAddress(name);CHECK(p&&(uintptr_t)p>3&&(uintptr_t)p!=UINTPTR_MAX);return p;}
static void *wrapped(const char *name){return (void*)CvProducerResolve(name,(FARPROC)raw(name));}
#define LOAD(x) do{*(void**)(&x)=wrapped("gl" #x);}while(0)
#define RAW(x) do{*(void**)(&x)=raw("gl" #x);}while(0)
static GLuint shader(GLenum type,const char *source){GLuint s=CreateShader(type);CHECK(s);ShaderSource(s,1,&source,NULL);CompileShader(s);GLint good=0;GetShaderiv(s,GL_COMPILE_STATUS,&good);CHECK(good);return s;}
static void metadata(GLuint program){
 GLint count=0;GetProgramiv(program,GL_ACTIVE_UNIFORMS,&count);CHECK(count>0);
 for(GLint i=0;i<count;i++){char name[128]={0};GLsizei length=0;GLint size=0;GLenum type=0;GetActiveUniform(program,(GLuint)i,128,&length,&size,&type,name);}
 for(unsigned i=0;i<4;i++){loc[i]=GetUniformLocation(program,names[i]);CHECK(loc[i]>=0);}
}
static int read(void){return CvProducerSubmittedRead(&result,sizeof(result));}
static void pixels(unsigned char out[80*60*4]){glClearColor(.05f,.07f,.09f,1);glClear(GL_COLOR_BUFFER_BIT);Begin(GL_TRIANGLES);glVertex3f(-.5f,-.5f,0);glVertex3f(.5f,-.5f,0);glVertex3f(0,.5f,0);End();glReadPixels(0,0,80,60,GL_RGBA,GL_UNSIGNED_BYTE,out);CHECK(glGetError()==GL_NO_ERROR);}
static void equals(GLuint program,const float matrix[16]){CHECK(read());CHECK(!memcmp(result.matrix,matrix,64));for(unsigned i=0;i<4;i++){float values[16]={0};GetUniformfv(program,loc[i],values);CHECK(!memcmp(values,matrix+4*i,16));}}
int main(void){
 system_gl=LoadLibraryW(L"opengl32.dll");CHECK(system_gl);
 CvObservedCatalog catalog={0};CHECK(CvObserverHash(vertex,strlen(vertex),catalog.vertex));CHECK(CvObserverHash(fragment,strlen(fragment),catalog.fragment));catalog.matrix_name="hlslcc_mtx4x4unity_MatrixVP";catalog.role=CV_WEAPON;
 CHECK(CvProducerStart(&catalog,1));CHECK(!read());
 *(void**)(&CreateContext)=legacy("wglCreateContext");*(void**)(&MakeCurrent)=legacy("wglMakeCurrent");*(void**)(&DeleteContext)=legacy("wglDeleteContext");*(void**)(&ShareLists)=legacy("wglShareLists");*(void**)(&Begin)=legacy("glBegin");*(void**)(&End)=legacy("glEnd");
 *(void**)(&DrawArrays)=legacy("glDrawArrays");*(void**)(&DrawElements)=legacy("glDrawElements");
 HWND window=CreateWindowExA(0,"STATIC","Owned uniform routing",WS_POPUP,-32000,-32000,80,60,NULL,NULL,GetModuleHandleA(NULL),NULL);CHECK(window);HDC dc=GetDC(window);CHECK(dc);
 PIXELFORMATDESCRIPTOR format={0};format.nSize=sizeof(format);format.nVersion=1;format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=32;int pixel=ChoosePixelFormat(dc,&format);CHECK(pixel&&SetPixelFormat(dc,pixel,&format));
 HGLRC first=CreateContext(dc);CHECK(first&&MakeCurrent(dc,first));
 LOAD(CreateShader);LOAD(ShaderSource);LOAD(CompileShader);LOAD(GetShaderiv);LOAD(CreateProgram);LOAD(AttachShader);LOAD(LinkProgram);LOAD(GetProgramiv);LOAD(UseProgram);LOAD(GetActiveUniform);LOAD(GetUniformLocation);LOAD(Uniform4fv);LOAD(Uniform4f);LOAD(GetUniformfv);LOAD(ProgramUniform4fv);LOAD(DeleteProgram);
 /* Owned validation target only. These raw FBO/texture operations do not write
    program uniforms; all tested program lifecycle/value calls use the real
    producer wrappers. This is not proof of complete arbitrary-app coverage. */
 RAW(GenFramebuffers);RAW(BindFramebuffer);RAW(FramebufferTexture2D);RAW(CheckFramebufferStatus);
 GLuint texture=0,framebuffer=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,80,60,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);GenFramebuffers(1,&framebuffer);BindFramebuffer(GL_FRAMEBUFFER,framebuffer);FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);CHECK(CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);glViewport(0,0,80,60);
 GLuint program=CreateProgram();CHECK(program);AttachShader(program,shader(GL_VERTEX_SHADER,vertex));AttachShader(program,shader(GL_FRAGMENT_SHADER,fragment));LinkProgram(program);GLint linked=0;GetProgramiv(program,GL_LINK_STATUS,&linked);CHECK(linked);UseProgram(program);metadata(program);
 float matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,.2f,-.1f,0,1};Uniform4fv(loc[0],4,matrix);CHECK(!read());
 CHECK(!CvProducerSubmittedBegin(12501));CHECK(CvProducerSubmittedBegin(12500));CHECK(!CvProducerSubmittedBegin(12500));CHECK(!read());
 for(unsigned i=0;i<4;i++){Uniform4fv(loc[i],1,matrix+4*i);CHECK(read()==(i==3));}equals(program,matrix);CvSubmittedKey first_key=result.key;
 unsigned char a[80*60*4],b[80*60*4];pixels(a);SetLastError(0x4c525943);CHECK(read());CHECK(GetLastError()==0x4c525943);pixels(b);CHECK(!memcmp(a,b,sizeof(a)));unsigned painted=0;for(unsigned i=0;i<80*60;i++)if(a[i*4+1]>180&&a[i*4]<80)painted++;CHECK(painted>100&&painted<2000);
 glEnable(0xffff);CHECK(read());CHECK(glGetError()==GL_INVALID_ENUM);
 for(unsigned round=0;round<50;round++){matrix[12]=.2f+.001f*(float)round;Uniform4fv(loc[0],4,matrix);equals(program,matrix);}
 HGLRC second=CreateContext(dc);CHECK(second&&ShareLists(first,second));CHECK(MakeCurrent(dc,second));UseProgram(program);CHECK(!read());
 Uniform4fv(loc[0],4,matrix);equals(program,matrix);CHECK(result.key.context_generation!=first_key.context_generation&&result.key.share_group==first_key.share_group);
 CHECK(MakeCurrent(dc,first));UseProgram(program);CHECK(!read());Uniform4fv(loc[0],1,matrix);CHECK(!read());Uniform4fv(loc[0],4,matrix);equals(program,matrix);CHECK(result.key.context_generation==first_key.context_generation);
 CHECK(DeleteContext(second));equals(program,matrix);
 LinkProgram(program);GetProgramiv(program,GL_LINK_STATUS,&linked);CHECK(linked);CHECK(!read());UseProgram(program);metadata(program);CHECK(!read());Uniform4fv(loc[0],4,matrix);equals(program,matrix);CHECK(result.key.link_generation!=first_key.link_generation);
 CvProducerSubmittedEnd();CHECK(!read());CHECK(CvProducerSubmittedBegin(1));
 /* GetTickCount64 can advance in coarse ticks; a fixed 5ms sleep does not
    establish expiry. Wait for the clock used by the actual lease. */
 ULONGLONG after_begin=GetTickCount64();unsigned waits=0;while(GetTickCount64()-after_begin<2){if(waits++>=200){fprintf(stderr,"Lease clock did not advance\n");return 1;}Sleep(1);}CHECK(GetTickCount64()-after_begin>=2);
 CHECK(!read());CHECK(CvProducerSubmittedBegin(12500));CHECK(!read());Uniform4fv(loc[0],4,matrix);equals(program,matrix);
 /* End-to-end: automatic core-draw records, bounded draining from a consumer
    thread with NO GL context. Immediate-mode calls above remain out of scope. */
 CvProducerSubmittedEnd();CHECK(!CvProducerSubmittedRecordBegin(0,12500));CHECK(!CvProducerSubmittedRecordBegin(1,12501));
 CHECK(CvProducerSubmittedRecordBegin(1,12500));CHECK(!CvProducerSubmittedRecordBegin(2,12500));CHECK(!CvProducerSubmittedBegin(12500));
 CHECK(CvProducerSubmittedRecordReport(1,&record_report,sizeof(record_report)));CHECK(record_report.status==CV_SUBMITTED_ACTIVE&&!record_report.recorded&&record_report.owner==GetCurrentProcessId());
 GLfloat vertices[9]={-.5f,-.5f,0,.5f,-.5f,0,0,.5f,0};GLushort indices[3]={0,1,2};glEnableClientState(GL_VERTEX_ARRAY);glVertexPointer(3,GL_FLOAT,0,vertices);
 DrawArrays(GL_TRIANGLES,0,3);CHECK(CvProducerSubmittedRecordReport(1,&record_report,sizeof(record_report)));CHECK(record_report.missing==1&&!record_report.recorded);
 Uniform4fv(loc[0],4,matrix);DrawArrays(GL_LINES,0,2);DrawArrays(GL_TRIANGLES,0,3);DrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,indices);
 CHECK(CvProducerSubmittedRecordReport(1,&record_report,sizeof(record_report)));CHECK(record_report.recorded==2&&record_report.queued==2&&record_report.ignored==1);
 CHECK(!CvProducerSubmittedRecordDrain(99,records,sizeof(records)));CHECK(!CvProducerSubmittedRecordDrain(1,records,sizeof(records)-1));
 SetLastError(0x4c525943);CHECK(CvProducerSubmittedRecordDrain(1,records,sizeof(records))==2);CHECK(GetLastError()==0x4c525943);
 for(unsigned i=0;i<2;i++){CHECK(records[i].ordinal==i+1&&records[i].request==1&&records[i].role==CV_WEAPON&&records[i].indexed==i&&records[i].thread==GetCurrentThreadId());CHECK(!memcmp(records[i].snapshot.matrix,matrix,64));CHECK(!memcmp(records[i].vertex,catalog.vertex,32)&&!memcmp(records[i].fragment,catalog.fragment,32));}
 CvProducerSubmittedRecordCancel(99);CHECK(CvProducerSubmittedRecordReport(1,&record_report,sizeof(record_report))&&record_report.status==CV_SUBMITTED_ACTIVE);
 CvProducerSubmittedRecordCancel(1);CHECK(CvProducerSubmittedRecordReport(1,&record_report,sizeof(record_report))&&record_report.status==CV_SUBMITTED_CANCELLED);CHECK(!CvProducerSubmittedRecordBegin(1,12500));
 CHECK(CvProducerSubmittedRecordBegin(2,12500));Uniform4fv(loc[0],4,matrix);for(unsigned i=0;i<CV_SUBMITTED_QUEUE+1;i++)DrawArrays(GL_TRIANGLES,0,3);
 CHECK(CvProducerSubmittedRecordReport(2,&record_report,sizeof(record_report)));CHECK(record_report.status==CV_SUBMITTED_CAPACITY&&record_report.recorded==CV_SUBMITTED_QUEUE&&record_report.dropped==1);
 unsigned drained=0,n;while((n=CvProducerSubmittedRecordDrain(2,records,sizeof(records)))){for(unsigned i=0;i<n;i++)CHECK(records[i].ordinal==++drained);}CHECK(drained==CV_SUBMITTED_QUEUE);
 CHECK(CvProducerSubmittedRecordBegin(3,1));ULONGLONG lease_clock=GetTickCount64();while(GetTickCount64()-lease_clock<2)Sleep(1);
 CHECK(CvProducerSubmittedRecordReport(3,&record_report,sizeof(record_report)));CHECK(record_report.status==CV_SUBMITTED_EXPIRED&&!record_report.recorded);
 CHECK(CvProducerSubmittedRecordBegin(4,1000));worker_ready=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(worker_ready);HANDLE consumer=CreateThread(NULL,0,consume_records,NULL,0,NULL);CHECK(consumer);CHECK(WaitForSingleObject(worker_ready,5000)==WAIT_OBJECT_0);
 for(unsigned i=0;i<100;i++){matrix[12]=.1f+.001f*(float)i;Uniform4fv(loc[0],4,matrix);DrawArrays(GL_TRIANGLES,0,3);}
 /* With no further draws, consumer polling must still expire the lease. */
 CHECK(WaitForSingleObject(consumer,5000)==WAIT_OBJECT_0);DWORD consumer_code=1;CHECK(GetExitCodeThread(consumer,&consumer_code));CloseHandle(consumer);CloseHandle(worker_ready);
 CHECK(consumer_code==0);CHECK(CvProducerSubmittedRecordReport(4,&record_report,sizeof(record_report)));CHECK(record_report.status==CV_SUBMITTED_EXPIRED&&!record_report.queued&&record_report.recorded==100&&record_report.drained==100);CHECK(worker_count==100);
 CHECK(CvProducerSubmittedRecordBegin(5,12500));Uniform4fv(loc[0],4,matrix);DrawArrays(GL_TRIANGLES,0,3);
 /* Existing conservative direct-program invalidation is retained. */
 matrix[12]=-.25f;ProgramUniform4fv(program,loc[0],4,matrix);CHECK(!read());for(unsigned i=0;i<4;i++){float v[16]={0};GetUniformfv(program,loc[i],v);CHECK(!memcmp(v,matrix+4*i,16));}CHECK(!CvProducerSubmittedBegin(12500));
 CHECK(CvProducerSubmittedRecordReport(5,&record_report,sizeof(record_report)));CHECK(record_report.status==CV_SUBMITTED_LOST&&!record_report.queued);CHECK(!CvProducerSubmittedRecordDrain(5,records,sizeof(records)));
 CvProducerReport report;CHECK(CvProducerReportGet(&report,sizeof(report)));CHECK(report.coverage_incomplete&&!report.history_lost&&!report.write_plans&&report.read_only);
 CvProducerSubmittedEnd();DeleteProgram(program);UseProgram(0);CHECK(MakeCurrent(NULL,NULL));CHECK(DeleteContext(first));CvProducerStop();CHECK(!read());ReleaseDC(window,dc);DestroyWindow(window);
 HMODULE normal=LoadLibraryA("Cries.Default.Recorder.dll");CHECK(normal);CHECK(!GetProcAddress(normal,"CvProducerSubmittedBegin"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedRead"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedEnd"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedRecordBegin"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedRecordDrain"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedRecordReport"));CHECK(!GetProcAddress(normal,"CvProducerSubmittedRecordCancel"));FreeLibrary(normal);
 printf("{\"submittedRoutingGpuChecks\":%u,\"consumerAssertions\":%u,\"realResolverForwarders\":true,\"uniformReadbackInCache\":false,\"writePlans\":0,\"defaultExportsAbsent\":true,\"runtimeInstalled\":false}\n",checks,worker_checks);return 0;
}
