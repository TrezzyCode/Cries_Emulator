/* Dedicated invisible owned GL context. Never loads into the emulator. */
#include "skinned_preview.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void *resolve(const char *name){PROC p=wglGetProcAddress(name);if(!p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1)p=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);return (void*)p;}
#define GET(type,name) type name=(type)resolve("gl" #name);CHECK(name)
static float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static CvSkinVertex triangle[3]={
 {{-.5f,-.5f,0},{0,0,1},{.25f,.75f,0,0},{0,1,0,0}},
 {{.5f,-.5f,0},{0,0,1},{.5f,.5f,0,0},{0,1,0,0}},
 {{0,.5f,0},{0,0,1},{.75f,.25f,0,0},{0,1,0,0}}
};
static uint32_t tri_indices[3]={0,1,2};
static int logic(void){
 CHECK(sizeof(CvSkinVertex)==56);CHECK(CvSkinMeshValid(triangle,3,tri_indices,3,2));
 CvSkinVertex bad[3];memcpy(bad,triangle,sizeof(bad));bad[0].weights[0]=NAN;CHECK(!CvSkinMeshValid(bad,3,tri_indices,3,2));memcpy(bad,triangle,sizeof(bad));bad[0].joints[3]=2;CHECK(!CvSkinMeshValid(bad,3,tri_indices,3,2));memcpy(bad,triangle,sizeof(bad));bad[1].weights[1]=0;CHECK(!CvSkinMeshValid(bad,3,tri_indices,3,2));
 CHECK(!CvSkinMeshValid(triangle,3,tri_indices,3,129));CHECK(!CvSkinMeshValid(triangle,3,tri_indices,4,2));uint32_t bad_index[3]={0,1,3};CHECK(!CvSkinMeshValid(triangle,3,bad_index,3,2));
 CHECK(CvSkinPoseValid(identity,1,identity));float p[16];memcpy(p,identity,sizeof(p));p[15]=0;CHECK(!CvSkinPoseValid(p,1,identity));p[15]=1;p[3]=1;CHECK(!CvSkinPoseValid(p,1,identity));p[3]=0;p[0]=INFINITY;CHECK(!CvSkinPoseValid(p,1,identity));return 0;
}
typedef struct {GLint values[64];GLint64 start,size;GLboolean enables[8];} State;
static void state(State *s){
 memset(s,0,sizeof(*s));const GLenum queries[]={GL_CURRENT_PROGRAM,GL_VERTEX_ARRAY_BINDING,GL_UNIFORM_BUFFER_BINDING,GL_ARRAY_BUFFER_BINDING,GL_ELEMENT_ARRAY_BUFFER_BINDING,GL_DRAW_FRAMEBUFFER_BINDING,GL_READ_FRAMEBUFFER_BINDING,GL_ACTIVE_TEXTURE,GL_DEPTH_FUNC,GL_DEPTH_WRITEMASK,GL_CULL_FACE_MODE,GL_FRONT_FACE,GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA,GL_PACK_ALIGNMENT,GL_UNPACK_ALIGNMENT,GL_PIXEL_PACK_BUFFER_BINDING,GL_PIXEL_UNPACK_BUFFER_BINDING};
 for(unsigned i=0;i<sizeof(queries)/sizeof(*queries);i++)glGetIntegerv(queries[i],s->values+i);
 glGetIntegerv(GL_VIEWPORT,s->values+24);glGetIntegerv(GL_SCISSOR_BOX,s->values+28);glGetIntegerv(GL_COLOR_WRITEMASK,s->values+32);glGetIntegerv(GL_POLYGON_MODE,s->values+36);
 ((PFNGLGETINTEGERI_VPROC)resolve("glGetIntegeri_v"))(GL_UNIFORM_BUFFER_BINDING,7,s->values+40);
 PFNGLGETINTEGER64I_VPROC get=(PFNGLGETINTEGER64I_VPROC)resolve("glGetInteger64i_v");get(GL_UNIFORM_BUFFER_START,7,&s->start);get(GL_UNIFORM_BUFFER_SIZE,7,&s->size);
 const GLenum modes[]={GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE};for(unsigned i=0;i<8;i++)s->enables[i]=glIsEnabled(modes[i]);
}
static GLuint sentinel_program(void){
 PFNGLCREATESHADERPROC create=(PFNGLCREATESHADERPROC)resolve("glCreateShader");PFNGLSHADERSOURCEPROC source=(PFNGLSHADERSOURCEPROC)resolve("glShaderSource");PFNGLCOMPILESHADERPROC compile=(PFNGLCOMPILESHADERPROC)resolve("glCompileShader");PFNGLCREATEPROGRAMPROC program=(PFNGLCREATEPROGRAMPROC)resolve("glCreateProgram");PFNGLATTACHSHADERPROC attach=(PFNGLATTACHSHADERPROC)resolve("glAttachShader");PFNGLLINKPROGRAMPROC link=(PFNGLLINKPROGRAMPROC)resolve("glLinkProgram");PFNGLDELETESHADERPROC destroy=(PFNGLDELETESHADERPROC)resolve("glDeleteShader");
 const char *vs="#version 450\nvoid main(){gl_Position=vec4(0);}";const char *fs="#version 450\nout vec4 c;void main(){c=vec4(1);}";GLuint v=create(GL_VERTEX_SHADER),f=create(GL_FRAGMENT_SHADER),p=program();source(v,1,&vs,NULL);source(f,1,&fs,NULL);compile(v);compile(f);attach(p,v);attach(p,f);link(p);destroy(v);destroy(f);return p;
}
static int gpu_fixture(void){
 GET(PFNGLCREATEBUFFERSPROC,CreateBuffers);GET(PFNGLNAMEDBUFFERDATAPROC,NamedBufferData);GET(PFNGLBINDBUFFERRANGEPROC,BindBufferRange);GET(PFNGLBINDBUFFERPROC,BindBuffer);GET(PFNGLCREATEVERTEXARRAYSPROC,CreateVertexArrays);GET(PFNGLBINDVERTEXARRAYPROC,BindVertexArray);GET(PFNGLUSEPROGRAMPROC,UseProgram);GET(PFNGLGETNAMEDBUFFERSUBDATAPROC,GetNamedBufferSubData);GET(PFNGLDELETEBUFFERSPROC,DeleteBuffers);GET(PFNGLDELETEVERTEXARRAYSPROC,DeleteVertexArrays);GET(PFNGLDELETEPROGRAMPROC,DeleteProgram);
 GLuint buffers[2]={0},vao=0;CreateBuffers(2,buffers);CreateVertexArrays(1,&vao);unsigned char sentinel[2048],readback[2048];memset(sentinel,0x69,sizeof(sentinel));NamedBufferData(buffers[0],sizeof(sentinel),sentinel,GL_STATIC_DRAW);NamedBufferData(buffers[1],sizeof(sentinel),sentinel,GL_STATIC_DRAW);
 GLint alignment=0;glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT,&alignment);CHECK(alignment>0&&alignment<=512);BindBufferRange(GL_UNIFORM_BUFFER,7,buffers[0],alignment,512);BindBuffer(GL_UNIFORM_BUFFER,buffers[1]);BindVertexArray(vao);GLuint original=sentinel_program();UseProgram(original);
 glViewport(0,0,64,64);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);glDisable(GL_DITHER);glDrawBuffer(GL_BACK);glReadBuffer(GL_BACK);glClearColor(.01f,.02f,.03f,1);State before,after;state(&before);
 SetLastError(4217);CvSkinPreview *gpu=CvSkinPreviewCreate(resolve,triangle,3,tri_indices,3,2);CHECK(gpu&&GetLastError()==4217);state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 float palette[32];memcpy(palette,identity,64);memcpy(palette+16,identity,64);palette[16]=0;palette[17]=1;palette[20]=-1;palette[21]=0;palette[28]=.25f;palette[29]=.125f;float color[3]={.25f,.75f,1};
 glClear(GL_COLOR_BUFFER_BIT);SetLastError(813);CHECK(CvSkinPreviewDraw(gpu,palette,identity,color)&&GetLastError()==813);state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));unsigned char gpu_pixels[64*64*4],cpu_pixels[64*64*4];glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,gpu_pixels);
 CvSkinVertex cpu[3];memcpy(cpu,triangle,sizeof(cpu));for(unsigned i=0;i<3;i++){for(unsigned row=0;row<3;row++){float value=0;for(unsigned bone=0;bone<2;bone++){const float *m=palette+bone*16;float transformed=m[row+12];for(unsigned col=0;col<3;col++)transformed+=m[col*4+row]*triangle[i].position[col];value+=triangle[i].weights[bone]*transformed;}cpu[i].position[row]=value;}for(unsigned j=0;j<4;j++){cpu[i].weights[j]=j==0?1:0;cpu[i].joints[j]=0;}}
 CvSkinPreview *reference=CvSkinPreviewCreate(resolve,cpu,3,tri_indices,3,1);CHECK(reference);glClear(GL_COLOR_BUFFER_BIT);CHECK(CvSkinPreviewDraw(reference,identity,identity,color));glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,cpu_pixels);CHECK(!memcmp(gpu_pixels,cpu_pixels,sizeof(gpu_pixels)));
 unsigned lit=0;for(unsigned i=0;i<64*64;i++)if(gpu_pixels[i*4+2]>100)lit++;CHECK(lit>100&&lit<2000);
 float bad[32];memcpy(bad,palette,sizeof(bad));bad[0]=NAN;CHECK(!CvSkinPreviewDraw(gpu,bad,identity,color));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,gpu_pixels);CHECK(!memcmp(gpu_pixels,cpu_pixels,sizeof(gpu_pixels)));
 GetNamedBufferSubData(buffers[0],0,sizeof(readback),readback);CHECK(!memcmp(sentinel,readback,sizeof(sentinel)));GetNamedBufferSubData(buffers[1],0,sizeof(readback),readback);CHECK(!memcmp(sentinel,readback,sizeof(sentinel)));
 glEnable(0xdead);CHECK(CvSkinPreviewDraw(gpu,palette,identity,color));CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));

 PFNGLBINDBUFFERBASEPROC BindBufferBase=(PFNGLBINDBUFFERBASEPROC)resolve("glBindBufferBase");CHECK(BindBufferBase);
 for(unsigned mode=0;mode<2;mode++){BindBufferBase(GL_UNIFORM_BUFFER,7,mode?buffers[0]:0);BindBuffer(GL_UNIFORM_BUFFER,buffers[1]);state(&before);CHECK(CvSkinPreviewDraw(gpu,palette,identity,color));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));}
 HDC original_dc=wglGetCurrentDC();HGLRC original_context=wglGetCurrentContext();CHECK(wglMakeCurrent(NULL,NULL));CHECK(!CvSkinPreviewDraw(gpu,palette,identity,color)&&!CvSkinPreviewDestroy(gpu));CHECK(wglMakeCurrent(original_dc,original_context));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 for(unsigned i=0;i<20;i++)CHECK(CvSkinPreviewDraw(gpu,palette,identity,color));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));CHECK(CvSkinPreviewDestroy(reference)&&CvSkinPreviewDestroy(gpu));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 UseProgram(0);BindVertexArray(0);((PFNGLBINDBUFFERBASEPROC)resolve("glBindBufferBase"))(GL_UNIFORM_BUFFER,7,0);BindBuffer(GL_UNIFORM_BUFFER,0);DeleteProgram(original);DeleteVertexArrays(1,&vao);DeleteBuffers(2,buffers);CHECK(glGetError()==GL_NO_ERROR);return 0;
}
typedef struct {uint32_t vertices,indices,bones,color;const CvSkinVertex *v;const uint32_t *i;const float *poses;CvSkinPreview *gpu;} Part;
static int scene(const char *input,const char *output){
 FILE *f=fopen(input,"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long bytes=ftell(f);CHECK(bytes>=96&&bytes<=64*1024*1024);rewind(f);unsigned char *data=malloc((size_t)bytes);CHECK(data);CHECK(fread(data,1,(size_t)bytes,f)==(size_t)bytes);fclose(f);
 uint32_t h[8];memcpy(h,data,32);CHECK(h[0]==0x31534743&&((h[1]==1&&!h[6]&&h[3]<=120)||(h[1]==2&&h[6]==1&&h[3]<=600))&&h[2]>0&&h[2]<=8&&h[3]>=2&&h[4]>=64&&h[4]<=1920&&h[5]>=64&&h[5]<=1080&&!h[7]);float projection[16];memcpy(projection,data+32,64);Part parts[8]={0};size_t offset=96;uint32_t visibility[600];for(unsigned frame=0;frame<h[3];frame++)visibility[frame]=(1u<<h[2])-1;
 if(h[1]==2){CHECK(offset+(size_t)h[3]*4<=(size_t)bytes);memcpy(visibility,data+offset,(size_t)h[3]*4);offset+=(size_t)h[3]*4;for(unsigned frame=0;frame<h[3];frame++)CHECK(!(visibility[frame]&~((1u<<h[2])-1)));}
 for(unsigned k=0;k<h[2];k++){CHECK(offset+16<=(size_t)bytes);Part *p=parts+k;memcpy(p,data+offset,16);offset+=16;CHECK(p->vertices&&p->vertices<=CV_SKIN_VERTICES&&p->indices>=3&&p->indices<=CV_SKIN_INDICES&&p->indices%3==0&&p->bones&&p->bones<=CV_SKIN_BONES&&p->color<=0xffffff);size_t vb=(size_t)p->vertices*sizeof(CvSkinVertex),ib=(size_t)p->indices*4,pb=(size_t)h[3]*p->bones*64;CHECK(offset+vb+ib+pb<=(size_t)bytes);p->v=(const CvSkinVertex*)(data+offset);offset+=vb;p->i=(const uint32_t*)(data+offset);offset+=ib;p->poses=(const float*)(data+offset);offset+=pb;CHECK(CvSkinMeshValid(p->v,p->vertices,p->i,p->indices,p->bones));for(unsigned frame=0;frame<h[3];frame++)CHECK(CvSkinPoseValid(p->poses+(size_t)frame*p->bones*16,p->bones,projection));}
 CHECK(offset==(size_t)bytes);for(unsigned k=0;k<h[2];k++){Part *p=parts+k;p->gpu=CvSkinPreviewCreate(resolve,p->v,p->vertices,p->i,p->indices,p->bones);CHECK(p->gpu);}
 glViewport(0,0,(GLsizei)h[4],(GLsizei)h[5]);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_DITHER);glDrawBuffer(GL_BACK);glReadBuffer(GL_BACK);glClearColor(16.f/255,21.f/255,28.f/255,1);glClearDepth(1);size_t rgba=(size_t)h[4]*h[5]*4;unsigned char *pixels=malloc(rgba);CHECK(pixels);State before,after;
 for(unsigned frame=0;frame<h[3];frame++){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);state(&before);for(unsigned k=0;k<h[2];k++){if(!(visibility[frame]&(1u<<k)))continue;Part *p=parts+k;float color[3]={(float)((p->color>>16)&255)/255,(float)((p->color>>8)&255)/255,(float)(p->color&255)/255};CHECK(CvSkinPreviewDraw(p->gpu,p->poses+(size_t)frame*p->bones*16,projection,color));}state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));glReadPixels(0,0,(GLsizei)h[4],(GLsizei)h[5],GL_RGBA,GL_UNSIGNED_BYTE,pixels);char path[2048];CHECK(snprintf(path,sizeof(path),"%s/frame-%03u.rgba",output,frame)>0);FILE *file=fopen(path,"wbx");CHECK(file);CHECK(fwrite(pixels,1,rgba,file)==rgba);CHECK(!fclose(file));CHECK(glGetError()==GL_NO_ERROR);}
 for(unsigned k=0;k<h[2];k++)CHECK(CvSkinPreviewDestroy(parts[k].gpu));free(pixels);free(data);printf("{\"frames\":%u,\"parts\":%u,\"gpuSkinned\":true,\"perFrameGeometryUpload\":false,\"bindingRestoreEveryFrame\":true,\"gameRuntimeChanged\":false}\n",h[3],h[2]);return 0;
}
int main(int argc,char **argv){
 if(logic())return 1;if(argc==2&&!strcmp(argv[1],"--logic")){printf("{\"checks\":%u,\"gpuExecution\":\"not-run\"}\n",checks);return 0;}if(argc!=1&&argc!=3)return 2;
 WNDCLASSW wc={0};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"CriesOwnedSkinnedPreview";wc.hInstance=GetModuleHandleW(NULL);CHECK(RegisterClassW(&wc));HWND w=CreateWindowW(wc.lpszClassName,L"Owned invisible skinning diagnostic",WS_POPUP,0,0,1920,1080,NULL,NULL,wc.hInstance,NULL);CHECK(w);HDC dc=GetDC(w);PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;int pf=ChoosePixelFormat(dc,&p);CHECK(pf&&SetPixelFormat(dc,pf,&p));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);CHECK(major>4||(major==4&&minor>=5));
 int result=argc==3?scene(argv[1],argv[2]):gpu_fixture();CHECK(!result);CHECK(wglMakeCurrent(NULL,NULL));CHECK(wglDeleteContext(context));ReleaseDC(w,dc);DestroyWindow(w);printf("{\"checks\":%u,\"ownedGpuSkinning\":true,\"gameRuntimeChanged\":false}\n",checks);return 0;
}
