#define WIN32_LEAN_AND_MEAN
#include "skinned_target.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* GL 2.0 stencil entry points are not exported by opengl32.dll; resolve them
   through the same wglGetProcAddress path the fixture already uses. */
static PFNGLSTENCILFUNCSEPARATEPROC cvStencilFunc;
static PFNGLSTENCILOPSEPARATEPROC cvStencilOp;
static PFNGLSTENCILMASKSEPARATEPROC cvStencilMask;
static void stencil_abi(void){
 cvStencilFunc=(PFNGLSTENCILFUNCSEPARATEPROC)(void*)wglGetProcAddress("glStencilFuncSeparate");
 cvStencilOp=(PFNGLSTENCILOPSEPARATEPROC)(void*)wglGetProcAddress("glStencilOpSeparate");
 cvStencilMask=(PFNGLSTENCILMASKSEPARATEPROC)(void*)wglGetProcAddress("glStencilMaskSeparate");
 if(!cvStencilFunc||!cvStencilOp||!cvStencilMask){fprintf(stderr,"missing stencil entry points\n");exit(1);}
}
#define glStencilFuncSeparate cvStencilFunc
#define glStencilOpSeparate cvStencilOp
#define glStencilMaskSeparate cvStencilMask
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static void *resolve(const char *name){PROC p=wglGetProcAddress(name);if(!p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1)p=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);return (void*)p;}
#define GET(type,name) type name=(type)resolve("gl" #name);CHECK(name)
typedef struct {GLint values[72];GLint64 start,size;GLboolean enables[8];GLfloat viewport[4];} State;
static void state(State *s){
 memset(s,0,sizeof(*s));const GLenum queries[]={GL_CURRENT_PROGRAM,GL_VERTEX_ARRAY_BINDING,GL_UNIFORM_BUFFER_BINDING,GL_ARRAY_BUFFER_BINDING,GL_ELEMENT_ARRAY_BUFFER_BINDING,GL_DRAW_FRAMEBUFFER_BINDING,GL_READ_FRAMEBUFFER_BINDING,GL_ACTIVE_TEXTURE,GL_DEPTH_FUNC,GL_DEPTH_WRITEMASK,GL_CULL_FACE_MODE,GL_FRONT_FACE,GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA,GL_PACK_ALIGNMENT,GL_UNPACK_ALIGNMENT,GL_PIXEL_PACK_BUFFER_BINDING,GL_PIXEL_UNPACK_BUFFER_BINDING};
 for(unsigned i=0;i<sizeof(queries)/sizeof(*queries);i++)glGetIntegerv(queries[i],s->values+i);
 glGetIntegerv(GL_VIEWPORT,s->values+24);glGetIntegerv(GL_SCISSOR_BOX,s->values+28);glGetIntegerv(GL_COLOR_WRITEMASK,s->values+32);glGetIntegerv(GL_POLYGON_MODE,s->values+36);
 PFNGLGETINTEGERI_VPROC gi=(PFNGLGETINTEGERI_VPROC)resolve("glGetIntegeri_v");gi(GL_UNIFORM_BUFFER_BINDING,7,s->values+40);gi(GL_SCISSOR_BOX,1,s->values+44);
 PFNGLGETINTEGER64I_VPROC g64=(PFNGLGETINTEGER64I_VPROC)resolve("glGetInteger64i_v");g64(GL_UNIFORM_BUFFER_START,7,&s->start);g64(GL_UNIFORM_BUFFER_SIZE,7,&s->size);
 const GLenum modes[]={GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE};for(unsigned i=0;i<8;i++)s->enables[i]=glIsEnabled(modes[i]);
 ((PFNGLGETFLOATI_VPROC)resolve("glGetFloati_v"))(GL_VIEWPORT,0,s->viewport);
 ((PFNGLGETFLOATI_VPROC)resolve("glGetFloati_v"))(GL_VIEWPORT,1,(GLfloat*)(s->values+52));
 ((PFNGLGETBOOLEANI_VPROC)resolve("glGetBooleani_v"))(GL_COLOR_WRITEMASK,1,(GLboolean*)(s->values+60));
 s->values[64]=((PFNGLISENABLEDIPROC)resolve("glIsEnabledi"))(GL_SCISSOR_TEST,1);
}
static float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static CvSkinVertex vertices[3]={{{-.6f,-.6f,0},{0,0,1},{1,0,0,0},{0,0,0,0}},{{.6f,-.6f,0},{0,0,1},{1,0,0,0},{0,0,0,0}},{{0,.6f,0},{0,0,1},{1,0,0,0},{0,0,0,0}}};
static uint32_t indices[3]={0,1,2};
int main(void){
 WNDCLASSA wc={0};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleA(NULL);wc.lpszClassName="CriesOwnedModelTarget";CHECK(RegisterClassA(&wc));HWND w=CreateWindowExA(0,wc.lpszClassName,"Owned model target",WS_POPUP,-32000,-32000,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(w);HDC dc=GetDC(w);CHECK(dc);PIXELFORMATDESCRIPTOR pf={0};pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;int pixel=ChoosePixelFormat(dc,&pf);CHECK(pixel&&SetPixelFormat(dc,pixel,&pf));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));stencil_abi();
 GET(PFNGLCREATEFRAMEBUFFERSPROC,CreateFramebuffers);GET(PFNGLCREATETEXTURESPROC,CreateTextures);GET(PFNGLTEXTURESTORAGE2DPROC,TextureStorage2D);GET(PFNGLNAMEDFRAMEBUFFERTEXTUREPROC,NamedFramebufferTexture);GET(PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC,CheckNamedFramebufferStatus);GET(PFNGLBINDFRAMEBUFFERPROC,BindFramebuffer);GET(PFNGLCLEARNAMEDFRAMEBUFFERFVPROC,ClearNamedFramebufferfv);GET(PFNGLCLEARNAMEDFRAMEBUFFERFIPROC,ClearNamedFramebufferfi);GET(PFNGLGETTEXTUREIMAGEPROC,GetTextureImage);GET(PFNGLVIEWPORTINDEXEDFPROC,ViewportIndexedf);GET(PFNGLSCISSORINDEXEDPROC,ScissorIndexed);GET(PFNGLENABLEIPROC,Enablei);GET(PFNGLDISABLEIPROC,Disablei);GET(PFNGLCOLORMASKIPROC,ColorMaski);GET(PFNGLCREATEBUFFERSPROC,CreateBuffers);GET(PFNGLNAMEDBUFFERDATAPROC,NamedBufferData);GET(PFNGLBINDBUFFERRANGEPROC,BindBufferRange);GET(PFNGLBINDBUFFERPROC,BindBuffer);GET(PFNGLCREATEVERTEXARRAYSPROC,CreateVertexArrays);GET(PFNGLBINDVERTEXARRAYPROC,BindVertexArray);GET(PFNGLGENQUERIESPROC,GenQueries);GET(PFNGLBEGINQUERYPROC,BeginQuery);GET(PFNGLENDQUERYPROC,EndQuery);GET(PFNGLGETQUERYOBJECTUIVPROC,GetQueryObjectuiv);GET(PFNGLCLIPCONTROLPROC,ClipControl);
 GLuint host_fbo=0,read_fbo=0,textures[3]={0};CreateFramebuffers(1,&host_fbo);CreateFramebuffers(1,&read_fbo);CreateTextures(GL_TEXTURE_2D,3,textures);CHECK(host_fbo&&read_fbo&&textures[0]&&textures[1]&&textures[2]);TextureStorage2D(textures[0],1,GL_RGBA8,64,64);TextureStorage2D(textures[1],1,GL_DEPTH24_STENCIL8,64,64);TextureStorage2D(textures[2],1,GL_RGBA8,64,64);NamedFramebufferTexture(host_fbo,GL_COLOR_ATTACHMENT0,textures[0],0);NamedFramebufferTexture(host_fbo,GL_DEPTH_STENCIL_ATTACHMENT,textures[1],0);NamedFramebufferTexture(read_fbo,GL_COLOR_ATTACHMENT0,textures[2],0);CHECK(CheckNamedFramebufferStatus(host_fbo,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&CheckNamedFramebufferStatus(read_fbo,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 glDisable(GL_MULTISAMPLE);glDisable(GL_DITHER);const GLfloat color[4]={.12f,.34f,.56f,.78f};ClearNamedFramebufferfv(host_fbo,GL_COLOR,0,color);ClearNamedFramebufferfi(host_fbo,GL_DEPTH_STENCIL,0,.375f,0x35);BindFramebuffer(GL_DRAW_FRAMEBUFFER,host_fbo);BindFramebuffer(GL_READ_FRAMEBUFFER,read_fbo);
 unsigned char host_color[64*64*4],later_color[64*64*4];uint32_t host_depth[64*64],later_depth[64*64];GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(host_color),host_color);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(host_depth),host_depth);
 GLuint buffer[2]={0},vao=0;CreateBuffers(2,buffer);CreateVertexArrays(1,&vao);unsigned char sentinel[2048];memset(sentinel,0x69,sizeof(sentinel));NamedBufferData(buffer[0],sizeof(sentinel),sentinel,GL_STATIC_DRAW);NamedBufferData(buffer[1],sizeof(sentinel),sentinel,GL_STATIC_DRAW);GLint alignment=0;glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT,&alignment);CHECK(alignment>0&&alignment<=512);BindBufferRange(GL_UNIFORM_BUFFER,7,buffer[0],alignment,512);BindBuffer(GL_UNIFORM_BUFFER,buffer[1]);BindVertexArray(vao);
 ViewportIndexedf(0,2.5f,3.25f,49.5f,51.75f);ViewportIndexedf(1,4,7,24,28);ScissorIndexed(0,3,4,5,6);ScissorIndexed(1,9,10,11,12);Enablei(GL_SCISSOR_TEST,0);Enablei(GL_SCISSOR_TEST,1);ColorMaski(0,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);ColorMaski(1,GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);glDisable(GL_DEPTH_TEST);glDepthFunc(GL_GREATER);glDepthMask(GL_FALSE);
 State before,after;state(&before);CHECK(!CvSkinTargetCreate(resolve,0,64));CvSkinTarget *target=CvSkinTargetCreate(resolve,64,64);CHECK(target);CHECK(!CvSkinTargetTexture(target));CvSkinPreview *mesh=CvSkinPreviewCreate(resolve,vertices,3,indices,3,1);CHECK(mesh&&CvSkinPreviewBones(mesh)==1);state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 float back[16],front[16];memcpy(back,identity,64);memcpy(front,identity,64);back[14]=.5f;front[14]=-.5f;CvSkinTargetPart parts[2]={{mesh,back,1,{1,0,0}},{mesh,front,1,{0,1,0}}};
 SetLastError(0x4c525943);CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(GetLastError()==0x4c525943);state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));GLuint image=CvSkinTargetTexture(target);CHECK(image);unsigned char pixels[64*64*4];GetTextureImage(image,0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(pixels),pixels);CHECK(pixels[(32*64+32)*4+1]>100&&pixels[(32*64+32)*4]==0&&pixels[3]==0);
 GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(later_color),later_color);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(later_depth),later_depth);CHECK(!memcmp(host_color,later_color,sizeof(host_color)));CHECK(!memcmp(host_depth,later_depth,sizeof(host_depth)));
 for(unsigned i=0;i<20;i++){CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));}
 glEnable(0xdead);CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);
 for(unsigned flags=0;flags<3;flags++){CHECK(!CvSkinTargetRender(target,parts,2,identity,flags));CHECK(!CvSkinTargetTexture(target));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));}
 const GLenum modes[]={GL_CULL_FACE,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE,GL_SAMPLE_MASK,GL_PRIMITIVE_RESTART,GL_PRIMITIVE_RESTART_FIXED_INDEX,GL_CLIP_DISTANCE0};
 for(unsigned i=0;i<sizeof(modes)/sizeof(*modes);i++){glEnable(modes[i]);State enabled;state(&enabled);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));state(&after);CHECK(!memcmp(&enabled,&after,sizeof(enabled)));glDisable(modes[i]);CHECK(!CvSkinTargetTexture(target));}
 /* Stencil is captured and restored, not refused: the caller keeps its exact
    per-face state and the private image is produced as usual. */
 glEnable(GL_STENCIL_TEST);glStencilFuncSeparate(GL_FRONT,GL_EQUAL,0x2a,0x0f);glStencilFuncSeparate(GL_BACK,GL_LEQUAL,0x2b,0xf0);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_INCR,GL_KEEP);glStencilOpSeparate(GL_BACK,GL_DECR,GL_KEEP,GL_INCR);glStencilMaskSeparate(GL_FRONT,0x0f);glStencilMaskSeparate(GL_BACK,0xf0);
 CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(CvSkinTargetTexture(target));
 {GLint sf=-1,sb=-1,rf=-1,rb=-1,vf=-1,vb=-1,wf=-1,wb=-1,ff=-1,fz=-1,fp=-1,bf=-1,bz=-1,bp=-1;
  glGetIntegerv(GL_STENCIL_FUNC,&sf);glGetIntegerv(GL_STENCIL_BACK_FUNC,&sb);glGetIntegerv(GL_STENCIL_REF,&rf);glGetIntegerv(GL_STENCIL_BACK_REF,&rb);
  glGetIntegerv(GL_STENCIL_VALUE_MASK,&vf);glGetIntegerv(GL_STENCIL_BACK_VALUE_MASK,&vb);glGetIntegerv(GL_STENCIL_WRITEMASK,&wf);glGetIntegerv(GL_STENCIL_BACK_WRITEMASK,&wb);
  glGetIntegerv(GL_STENCIL_FAIL,&ff);glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL,&fz);glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&fp);
  glGetIntegerv(GL_STENCIL_BACK_FAIL,&bf);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_FAIL,&bz);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_PASS,&bp);
  CHECK(glIsEnabled(GL_STENCIL_TEST)&&sf==GL_EQUAL&&sb==GL_LEQUAL&&rf==0x2a&&rb==0x2b&&vf==0x0f&&vb==0xf0&&wf==0x0f&&wb==0xf0);
  CHECK(ff==GL_KEEP&&fz==GL_INCR&&fp==GL_KEEP&&bf==GL_DECR&&bz==GL_KEEP&&bp==GL_INCR);}
 GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(later_color),later_color);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(later_depth),later_depth);CHECK(!memcmp(host_color,later_color,sizeof(host_color)));CHECK(!memcmp(host_depth,later_depth,sizeof(host_depth)));
 glStencilFuncSeparate(GL_FRONT,GL_ALWAYS,0,0xff);glStencilFuncSeparate(GL_BACK,GL_ALWAYS,0,0xff);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_KEEP,GL_KEEP);glStencilOpSeparate(GL_BACK,GL_KEEP,GL_KEEP,GL_KEEP);glStencilMaskSeparate(GL_FRONT,0xff);glStencilMaskSeparate(GL_BACK,0xff);glDisable(GL_STENCIL_TEST);
 Enablei(GL_BLEND,0);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));Disablei(GL_BLEND,0);
 ClipControl(GL_UPPER_LEFT,GL_NEGATIVE_ONE_TO_ONE);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));ClipControl(GL_LOWER_LEFT,GL_NEGATIVE_ONE_TO_ONE);glDepthRange(.1,.9);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));glDepthRange(0,1);
 GLuint query=0;GenQueries(1,&query);CHECK(query);BeginQuery(GL_SAMPLES_PASSED,query);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));EndQuery(GL_SAMPLES_PASSED);GLuint samples=1;GetQueryObjectuiv(query,GL_QUERY_RESULT,&samples);CHECK(samples==0);
 CvSkinTargetPart invalid[2];memcpy(invalid,parts,sizeof(parts));invalid[1].bones=2;CHECK(!CvSkinTargetRender(target,invalid,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(!CvSkinTargetTexture(target));memcpy(invalid,parts,sizeof(parts));invalid[1].color[0]=NAN;CHECK(!CvSkinTargetRender(target,invalid,2,identity,CV_SKIN_TARGET_SCOPE));float bad[16];memcpy(bad,identity,64);bad[0]=NAN;CHECK(!CvSkinTargetRender(target,parts,2,bad,CV_SKIN_TARGET_SCOPE));
 CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));HGLRC foreign=wglCreateContext(dc);CHECK(foreign&&wglMakeCurrent(dc,foreign));CHECK(!CvSkinTargetTexture(target)&&!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE)&&!CvSkinTargetDestroy(target));CHECK(!CvSkinPreviewBones(mesh));CHECK(wglMakeCurrent(dc,context));CHECK(wglDeleteContext(foreign));CHECK(CvSkinTargetTexture(target));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(later_color),later_color);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(later_depth),later_depth);CHECK(!memcmp(host_color,later_color,sizeof(host_color)));CHECK(!memcmp(host_depth,later_depth,sizeof(host_depth)));CHECK(CvSkinTargetDestroy(target)&&CvSkinPreviewDestroy(mesh));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));CHECK(glGetError()==GL_NO_ERROR);
 CHECK(wglMakeCurrent(NULL,NULL));CHECK(wglDeleteContext(context));ReleaseDC(w,dc);DestroyWindow(w);
 printf("{\"skinnedTargetGpuChecks\":%u,\"callerColorDepthStencilUnchanged\":true,\"stateRestored\":true,\"compositingEnabled\":false,\"runtimeInstalled\":false}\n",checks);return 0;
}
