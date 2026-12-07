#include "mesh_capture.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,calls,fail_after,read_calls;
static PFNGLGETNAMEDBUFFERSUBDATAPROC raw_read;static GLuint omit_buffer;
static void APIENTRY maybe_read(GLuint buffer,GLintptr offset,GLsizeiptr size,void *out){read_calls++;if(buffer!=omit_buffer)raw_read(buffer,offset,size,out);}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void *get(const char *n){PROC p=wglGetProcAddress(n);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
static int valid(void *p){calls++;return p==(void*)123&&(!fail_after||calls<fail_after);}
#define GET(type,var,name) type var=(type)get(name);CHECK(var)
int main(void){
 WNDCLASSW wc={0};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"CriesOwnedMeshRead";wc.hInstance=GetModuleHandleW(NULL);CHECK(RegisterClassW(&wc));
 HWND w=CreateWindowW(wc.lpszClassName,L"Owned mesh read",WS_POPUP,0,0,32,32,NULL,NULL,wc.hInstance,NULL);CHECK(w);HDC dc=GetDC(w);PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;
 int pf=ChoosePixelFormat(dc,&p);CHECK(pf&&SetPixelFormat(dc,pf,&p));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);CHECK(major>4||(major==4&&minor>=5));
 GET(PFNGLCREATEVERTEXARRAYSPROC,create_vao,"glCreateVertexArrays");GET(PFNGLBINDVERTEXARRAYPROC,bind_vao,"glBindVertexArray");GET(PFNGLCREATEBUFFERSPROC,create_buffer,"glCreateBuffers");GET(PFNGLNAMEDBUFFERDATAPROC,data,"glNamedBufferData");
 GET(PFNGLVERTEXARRAYVERTEXBUFFERPROC,vertex_buffer,"glVertexArrayVertexBuffer");GET(PFNGLVERTEXARRAYELEMENTBUFFERPROC,element_buffer,"glVertexArrayElementBuffer");GET(PFNGLENABLEVERTEXARRAYATTRIBPROC,enable,"glEnableVertexArrayAttrib");GET(PFNGLVERTEXARRAYATTRIBFORMATPROC,format,"glVertexArrayAttribFormat");GET(PFNGLVERTEXARRAYATTRIBBINDINGPROC,binding,"glVertexArrayAttribBinding");GET(PFNGLVERTEXARRAYBINDINGDIVISORPROC,divisor,"glVertexArrayBindingDivisor");
 GET(PFNGLCREATESHADERPROC,shader,"glCreateShader");GET(PFNGLSHADERSOURCEPROC,source,"glShaderSource");GET(PFNGLCOMPILESHADERPROC,compile,"glCompileShader");GET(PFNGLCREATEPROGRAMPROC,program_create,"glCreateProgram");GET(PFNGLATTACHSHADERPROC,attach,"glAttachShader");GET(PFNGLLINKPROGRAMPROC,link,"glLinkProgram");GET(PFNGLUSEPROGRAMPROC,use,"glUseProgram");GET(PFNGLGETPROGRAMIVPROC,program_i,"glGetProgramiv");
 const char *vs="#version 330\nlayout(location=0)in vec3 p;layout(location=1)in vec2 uv;out vec2 t;void main(){gl_Position=vec4(p,1);t=uv;}";
 const char *fs="#version 330\nin vec2 t;out vec4 c;void main(){c=vec4(t,0,1);}";
 GLuint v=shader(GL_VERTEX_SHADER),f=shader(GL_FRAGMENT_SHADER),prog=program_create();source(v,1,&vs,NULL);compile(v);source(f,1,&fs,NULL);compile(f);attach(prog,v);attach(prog,f);link(prog);GLint linked=0;program_i(prog,GL_LINK_STATUS,&linked);CHECK(linked);use(prog);
 float vertices[20]={99,99,99,0,0,-1,-1,0,0,0,1,-1,0,1,0,0,1,0,.5f,1};unsigned short indices[3]={3,1,2};GLuint vao=0,buffers[2]={0};create_vao(1,&vao);create_buffer(2,buffers);data(buffers[0],sizeof(vertices),vertices,GL_STATIC_DRAW);data(buffers[1],sizeof(indices),indices,GL_STATIC_DRAW);
 vertex_buffer(vao,0,buffers[0],0,20);for(unsigned i=0;i<2;i++){enable(vao,i);format(vao,i,i?2:3,GL_FLOAT,GL_FALSE,i?12:0);binding(vao,i,0);}element_buffer(vao,buffers[1]);bind_vao(vao);
 CvMeshGl g={wglGetCurrentContext,glGetIntegerv,glIsEnabled,(PFNGLGETVERTEXATTRIBIVPROC)get("glGetVertexAttribiv"),(PFNGLGETINTEGERI_VPROC)get("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)get("glGetInteger64i_v"),(PFNGLGETNAMEDBUFFERPARAMETERIVPROC)get("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)get("glGetNamedBufferParameteri64v"),(PFNGLGETNAMEDBUFFERSUBDATAPROC)get("glGetNamedBufferSubData")};CHECK(g.attribute&&g.indexed&&g.indexed64&&g.buffer_i&&g.buffer_i64&&g.read);
 CvMeshRequest r={(uint64_t)(uintptr_t)context,prog,GL_TRIANGLES,3,GL_UNSIGNED_SHORT,0,0,0,1,valid,(void*)123,1};CvMeshSnapshot s={0};
 glViewport(0,0,32,32);glDrawBuffer(GL_BACK);glReadBuffer(GL_BACK);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,NULL);unsigned char before[4],after[4];glReadPixels(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,before);CHECK(glGetError()==GL_NO_ERROR);
 SetLastError(12345);int captured=CvMeshRead(&g,&r,&s);DWORD error=GetLastError();if(!captured)fprintf(stderr,"mesh reason=%u vao=%u ebo=%u position=%u/%u/%u uv=%u/%u/%u GL=%x\n",s.reason,s.vao,s.ebo,s.position.buffer,s.position.size,s.position.stride,s.uv.buffer,s.uv.size,s.uv.stride,glGetError());CHECK(captured&&error==12345&&s.reason==0&&s.vertex_count==3&&s.index_count==3&&s.source_first==1&&s.ebo==buffers[1]);CHECK(!memcmp(s.payload,vertices+5,60));uint32_t expected[3]={2,0,1};CHECK(!memcmp(s.payload+60,expected,12));CvMeshFree(&s);
 glReadPixels(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,after);CHECK(!memcmp(before,after,4));GLint state=-1;glGetIntegerv(GL_CURRENT_PROGRAM,&state);CHECK(state==(GLint)prog);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&state);CHECK(state==(GLint)vao);glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&state);CHECK(state==(GLint)buffers[1]);float unchanged[20];g.read(buffers[0],0,sizeof(unchanged),unchanged);CHECK(!memcmp(unchanged,vertices,sizeof(vertices)));
 /* Describe and request-local dedup perform NO buffer transfer. */
 raw_read=g.read;g.read=maybe_read;read_calls=0;CvMeshSnapshot layout={0};CHECK(CvMeshDescribe(&g,&r,&layout)&&!layout.payload&&read_calls==0);
 CvMeshKey key={0};key.context=r.context;key.program=r.program;key.vao=layout.vao;key.ebo=layout.ebo;key.count=r.count;key.type=r.type;key.position=layout.position;key.uv=layout.uv;
 CvMeshSet set={0};CHECK(!CvMeshSetContains(&set,&key));CHECK(CvMeshSetAdd(&set,&key,CV_MESH_CAPACITY));CHECK(CvMeshSetContains(&set,&key)&&!CvMeshSetAdd(&set,&key,1));
 for(unsigned i=1;i<CV_MESH_PARTS;i++){key.offset=i*2;CHECK(!CvMeshSetContains(&set,&key)&&CvMeshSetAdd(&set,&key,CV_MESH_CAPACITY));}
 key.offset=99;CHECK(!CvMeshSetAdd(&set,&key,1)&&set.count==CV_MESH_PARTS&&set.bytes==(uint64_t)CV_MESH_PARTS*CV_MESH_CAPACITY);
 memset(&set,0,sizeof(set));CHECK(!CvMeshSetAdd(&set,&key,CV_MESH_CAPACITY+1)&&!CvMeshSetContains(&set,&key));CHECK(CvMeshSetAdd(&set,&key,0));key.position.offset++;CHECK(!CvMeshSetContains(&set,&key));key.position.offset--;key.context_generation++;CHECK(!CvMeshSetContains(&set,&key));g.read=raw_read;
 glEnable(0xdead);CHECK(CvMeshRead(&g,&r,&s));CvMeshFree(&s);CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);
 r.type=0;r.first=1;CHECK(CvMeshRead(&g,&r,&s)&&s.source_first==1&&s.ebo==0);uint32_t arrays[3]={0,1,2};CHECK(!memcmp(s.payload+60,arrays,12));CvMeshFree(&s);r.type=GL_UNSIGNED_SHORT;r.first=0;
 divisor(vao,0,1);CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_LAYOUT&&!s.payload);divisor(vao,0,0);
 element_buffer(vao,0);CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_BUFFER);element_buffer(vao,buffers[1]);
 r.offset=2;CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_BUFFER);r.offset=0;
 r.count=196611;CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_REQUEST);r.count=3;
 r.offset=UINT64_MAX;CHECK(!CvMeshRead(&g,&r,&s)&&!s.payload);r.offset=0;
 r.program=prog+100;CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_STATE);r.program=prog;
 format(vao,1,2,GL_DOUBLE,GL_TRUE,12);CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_LAYOUT);format(vao,1,2,GL_FLOAT,GL_FALSE,12);
 raw_read=g.read;g.read=maybe_read;omit_buffer=buffers[0];CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_BUFFER&&!s.payload);omit_buffer=buffers[1];CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_BUFFER&&!s.payload);g.read=raw_read;omit_buffer=0;
 unsigned char i8[3]={3,1,2};data(buffers[1],sizeof(i8),i8,GL_STATIC_DRAW);r.type=GL_UNSIGNED_BYTE;CHECK(CvMeshRead(&g,&r,&s)&&!memcmp(s.payload+60,expected,12));CvMeshFree(&s);
 uint32_t i32[3]={3,1,2};data(buffers[1],sizeof(i32),i32,GL_STATIC_DRAW);r.type=GL_UNSIGNED_INT;CHECK(CvMeshRead(&g,&r,&s)&&!memcmp(s.payload+60,expected,12));CvMeshFree(&s);data(buffers[1],sizeof(indices),indices,GL_STATIC_DRAW);r.type=GL_UNSIGNED_SHORT;
 calls=0;fail_after=2;CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_OWNER&&!s.payload);fail_after=0;
 GET(PFNGLMAPNAMEDBUFFERPROC,map,"glMapNamedBuffer");GET(PFNGLUNMAPNAMEDBUFFERPROC,unmap,"glUnmapNamedBuffer");CHECK(map(buffers[0],GL_READ_ONLY));CHECK(!CvMeshRead(&g,&r,&s)&&!s.payload);CHECK(unmap(buffers[0]));
 GLint profile=0;glGetIntegerv(GL_CONTEXT_PROFILE_MASK,&profile);CHECK(profile==0||profile==GL_CONTEXT_COMPATIBILITY_PROFILE_BIT);
 GET(PFNGLBINDBUFFERPROC,bind_buffer,"glBindBuffer");GET(PFNGLVERTEXATTRIBPOINTERPROC,pointer,"glVertexAttribPointer");GET(PFNGLENABLEVERTEXATTRIBARRAYPROC,enable_attribute,"glEnableVertexAttribArray");
 bind_vao(0);bind_buffer(GL_ARRAY_BUFFER,buffers[0]);pointer(0,3,GL_FLOAT,GL_FALSE,20,NULL);pointer(1,2,GL_FLOAT,GL_FALSE,20,(void*)12);enable_attribute(0);enable_attribute(1);bind_buffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);
 CHECK(CvMeshRead(&g,&r,&s)&&s.vao==0&&s.state[1]==0&&s.state[5]==1&&!memcmp(s.payload,vertices+5,60)&&!memcmp(s.payload+60,expected,12));CvMeshFree(&s);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&state);CHECK(state==0);if(profile==0){r.legacy_creation=0;CHECK(!CvMeshRead(&g,&r,&s)&&s.reason==CV_MESH_STATE);r.legacy_creation=1;}
 GLuint uv_buffer=0;create_buffer(1,&uv_buffer);uint16_t half_uv[8]={0,0,0,0,0x3c00,0,0x3800,0x3c00};data(uv_buffer,sizeof(half_uv),half_uv,GL_STATIC_DRAW);bind_buffer(GL_ARRAY_BUFFER,uv_buffer);pointer(1,2,GL_HALF_FLOAT,GL_FALSE,4,NULL);
 CHECK(CvMeshRead(&g,&r,&s)&&(s.uv.type&65535)==GL_HALF_FLOAT&&!memcmp(s.payload,vertices+5,60));CvMeshFree(&s);
 uint16_t normalized_uv[8]={0,0,0,0,65535,0,32768,65535};data(uv_buffer,sizeof(normalized_uv),normalized_uv,GL_STATIC_DRAW);pointer(1,2,GL_UNSIGNED_SHORT,GL_TRUE,4,NULL);
 CHECK(CvMeshRead(&g,&r,&s)&&s.uv.type==(GL_UNSIGNED_SHORT|0x10000));float decoded[15];memcpy(decoded,s.payload,60);CHECK(decoded[8]==1&&decoded[14]==1&&decoded[13]>.4999f&&decoded[13]<.5001f);CvMeshFree(&s);
 CHECK(glGetError()==GL_NO_ERROR);CHECK(wglMakeCurrent(NULL,NULL));CHECK(wglDeleteContext(context));ReleaseDC(w,dc);DestroyWindow(w);
 printf("{\"checks\":%u,\"gpuReadOnlyMesh\":true,\"gameCapture\":false}\n",checks);return 0;
}
