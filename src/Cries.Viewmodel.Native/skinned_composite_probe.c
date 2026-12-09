#define WIN32_LEAN_AND_MEAN
#include "skinned_composite.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#include "knife_mount.h"
#endif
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
typedef struct {State base;GLint values[40];} CompositeState;
static void composite_state(CompositeState *s){
 memset(s,0,sizeof(*s));state(&s->base);
 PFNGLGETINTEGERI_VPROC get=(PFNGLGETINTEGERI_VPROC)resolve("glGetIntegeri_v");PFNGLACTIVETEXTUREPROC active=(PFNGLACTIVETEXTUREPROC)resolve("glActiveTexture");
 const GLenum queries[]={GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA,GL_BLEND_EQUATION_RGB,GL_BLEND_EQUATION_ALPHA};
 for(unsigned index=0;index<2;index++){for(unsigned i=0;i<6;i++)get(queries[i],index,s->values+index*6+i);s->values[12+index]=((PFNGLISENABLEDIPROC)resolve("glIsEnabledi"))(GL_BLEND,index);}
 GLint old=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&old);for(unsigned i=0;i<2;i++){active(GL_TEXTURE6+i);glGetIntegerv(GL_TEXTURE_BINDING_2D,s->values+16+i);get(GL_SAMPLER_BINDING,6+i,s->values+18+i);}active((GLenum)old);glGetIntegerv(GL_PROGRAM_PIPELINE_BINDING,s->values+22);
}
static float component(const unsigned char *image,int x,int y,unsigned channel){if(x<0)x=0;if(x>63)x=63;if(y<0)y=0;if(y>63)y=63;return image[(y*64+x)*4+channel]/255.f;}
static float bilinear(const unsigned char *image,float x,float y,unsigned channel){
 int ix=(int)floorf(x),iy=(int)floorf(y);float a=x-ix,b=y-iy;
 return (1-a)*(1-b)*component(image,ix,iy,channel)+a*(1-b)*component(image,ix+1,iy,channel)+(1-a)*b*component(image,ix,iy+1,channel)+a*b*component(image,ix+1,iy+1,channel);
}
static void check_composite(const unsigned char *source,const unsigned char *before,const unsigned char *after,int x,int y,int w,int h){
 unsigned mixed=0,clear=0,solid=0;
 for(int py=0;py<64;py++)for(int px=0;px<64;px++){
  unsigned at=(py*64+px)*4;CHECK(before[at+3]==after[at+3]);
  if(px<x||px>=x+w||py<y||py>=y+h){CHECK(!memcmp(before+at,after+at,4));continue;}
  float u=(px+.5f-x)*64/w-.5f,v=(py+.5f-y)*64/h-.5f,alpha=bilinear(source,u,v,3);
  if(alpha==0){CHECK(!memcmp(before+at,after+at,4));clear++;}
  else{
   if(alpha>.001f&&alpha<.999f)mixed++;else solid++;
   for(unsigned c=0;c<3;c++){float expected=255*bilinear(source,u,v,c)+(1-alpha)*before[at+c];CHECK(fabsf(after[at+c]-expected)<=1.1f);}
  }
 }
 CHECK(clear>0&&solid>0);if(w!=64)CHECK(mixed>0);
}
typedef struct {uint32_t vertices,indices,bones,color;const CvSkinVertex *v;const uint32_t *i;const float *poses;CvSkinPreview *mesh;} ScenePart;
static void render_private_scene(const char *input,const char *output){
 FILE *file=fopen(input,"rb");CHECK(file);CHECK(!fseek(file,0,SEEK_END));long bytes=ftell(file);CHECK(bytes>=96&&bytes<=64*1024*1024);rewind(file);unsigned char *data=malloc((size_t)bytes);CHECK(data);CHECK(fread(data,1,(size_t)bytes,file)==(size_t)bytes);CHECK(!fclose(file));
 uint32_t h[8];memcpy(h,data,32);CHECK(h[0]==0x31534743&&h[1]==1&&h[2]>=1&&h[2]<=8&&h[3]>=2&&h[3]<=120&&h[4]>=64&&h[4]<=1920&&h[5]>=64&&h[5]<=1080&&!h[6]&&!h[7]);float projection[16];memcpy(projection,data+32,64);ScenePart parts[8]={0};size_t offset=96;
 for(unsigned k=0;k<h[2];k++){
  ScenePart *p=parts+k;CHECK(offset+16<=(size_t)bytes);memcpy(p,data+offset,16);offset+=16;CHECK(p->vertices&&p->vertices<=CV_SKIN_VERTICES&&p->indices>=3&&p->indices<=CV_SKIN_INDICES&&p->indices%3==0&&p->bones&&p->bones<=CV_SKIN_BONES&&p->color<=0xffffff);
  size_t vb=(size_t)p->vertices*sizeof(CvSkinVertex),ib=(size_t)p->indices*4,pb=(size_t)h[3]*p->bones*64;CHECK(offset+vb+ib+pb<=(size_t)bytes);
  p->v=(const CvSkinVertex*)(data+offset);offset+=vb;p->i=(const uint32_t*)(data+offset);offset+=ib;p->poses=(const float*)(data+offset);offset+=pb;
  CHECK(CvSkinMeshValid(p->v,p->vertices,p->i,p->indices,p->bones));for(unsigned frame=0;frame<h[3];frame++)CHECK(CvSkinPoseValid(p->poses+(size_t)frame*p->bones*16,p->bones,projection));
 }
 CHECK(offset==(size_t)bytes);for(unsigned k=0;k<h[2];k++){ScenePart *p=parts+k;p->mesh=CvSkinPreviewCreate(resolve,p->v,p->vertices,p->i,p->indices,p->bones);CHECK(p->mesh);}
 GET(PFNGLCREATEFRAMEBUFFERSPROC,CreateFramebuffers);GET(PFNGLCREATETEXTURESPROC,CreateTextures);GET(PFNGLTEXTURESTORAGE2DPROC,TextureStorage2D);GET(PFNGLNAMEDFRAMEBUFFERTEXTUREPROC,NamedFramebufferTexture);GET(PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC,CheckNamedFramebufferStatus);GET(PFNGLBINDFRAMEBUFFERPROC,BindFramebuffer);GET(PFNGLTEXTURESUBIMAGE2DPROC,TextureSubImage2D);GET(PFNGLGETTEXTUREIMAGEPROC,GetTextureImage);GET(PFNGLVIEWPORTINDEXEDFPROC,ViewportIndexedf);GET(PFNGLDELETEFRAMEBUFFERSPROC,DeleteFramebuffers);
 GLuint framebuffer=0,texture=0;CreateFramebuffers(1,&framebuffer);CreateTextures(GL_TEXTURE_2D,1,&texture);CHECK(framebuffer&&texture);TextureStorage2D(texture,1,GL_RGBA8,(GLsizei)h[4],(GLsizei)h[5]);NamedFramebufferTexture(framebuffer,GL_COLOR_ATTACHMENT0,texture,0);CHECK(CheckNamedFramebufferStatus(framebuffer,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);BindFramebuffer(GL_DRAW_FRAMEBUFFER,framebuffer);ViewportIndexedf(0,0,0,(GLfloat)h[4],(GLfloat)h[5]);
 size_t rgba=(size_t)h[4]*h[5]*4;unsigned char *background=malloc(rgba),*pixels=malloc(rgba);CHECK(background&&pixels);
 for(unsigned y=0;y<h[5];y++)for(unsigned x=0;x<h[4];x++){unsigned char *p=background+((size_t)y*h[4]+x)*4;int grid=((x/24)^(y/24))&1;p[0]=(unsigned char)(grid?37:28);p[1]=(unsigned char)(grid?46:36);p[2]=(unsigned char)(grid?58:46);p[3]=199;}
 CvSkinTarget *target=CvSkinTargetCreate(resolve,h[4],h[5]);CvSkinComposite *compositor=CvSkinCompositeCreate(resolve);CHECK(target&&compositor);
 for(unsigned frame=0;frame<h[3];frame++){
  TextureSubImage2D(texture,0,0,0,(GLsizei)h[4],(GLsizei)h[5],GL_RGBA,GL_UNSIGNED_BYTE,background);
  CompositeState before,after;composite_state(&before);CvSkinTargetPart draw[8]={0};
  for(unsigned k=0;k<h[2];k++){ScenePart *p=parts+k;draw[k].mesh=p->mesh;draw[k].palette=p->poses+(size_t)frame*p->bones*16;draw[k].bones=p->bones;draw[k].color[0]=(float)((p->color>>16)&255)/255;draw[k].color[1]=(float)((p->color>>8)&255)/255;draw[k].color[2]=(float)(p->color&255)/255;}
  CHECK(CvSkinTargetRender(target,draw,h[2],projection,CV_SKIN_TARGET_SCOPE));CHECK(CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));composite_state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
  GetTextureImage(texture,0,GL_RGBA,GL_UNSIGNED_BYTE,(GLsizei)rgba,pixels);for(size_t i=3;i<rgba;i+=4)CHECK(pixels[i]==199);
  char name[2048];CHECK(snprintf(name,sizeof(name),"%s/frame-%03u.rgba",output,frame)>0);FILE *f=fopen(name,"wbx");CHECK(f);CHECK(fwrite(pixels,1,rgba,f)==rgba);CHECK(!fclose(f));CHECK(glGetError()==GL_NO_ERROR);
 }
 CHECK(CvSkinCompositeDestroy(compositor)&&CvSkinTargetDestroy(target));for(unsigned k=0;k<h[2];k++)CHECK(CvSkinPreviewDestroy(parts[k].mesh));BindFramebuffer(GL_DRAW_FRAMEBUFFER,0);DeleteFramebuffers(1,&framebuffer);glDeleteTextures(1,&texture);free(background);free(pixels);free(data);
 printf("{\"privateCompositeFrames\":%u,\"stateRestoredEveryFrame\":true,\"destinationAlphaPreserved\":true,\"runtimeInstalled\":false}\n",h[3]);
}
int main(int argc,char **argv){
 if(argc!=1&&argc!=3)return 2;
#ifdef CV_SKIN_DIRECT_GL
 CHECK(CvSkinDirectGlInit(resolve));
#endif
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
 #ifdef CV_SKIN_DIRECT_GL
 float host_vp[16]={-1,0,0,0,0,1,0,0,0,0,1,0,.11f,.07f,0,1};
 float host_world[16]={0,1,0,0,-1,0,0,0,0,0,1,0,.1f,.1f,0,1};
 float grip[16]={.5f,0,0,0,0,.5f,0,0,0,0,.5f,0,.2f,0,0,1};
 float oracle[16]={0,.5f,0,0,-.5f,0,0,0,0,0,.5f,0,.1f,.3f,0,1},mounted[16],copied_vp[16];
 CHECK(CvKnifeMountBuild(host_vp,host_world,grip,mounted,copied_vp));CHECK(!memcmp(host_vp,copied_vp,64));
 CvSkinTargetPart reference={mesh,oracle,1,{.2f,.7f,.9f}},mounted_part={mesh,mounted,1,{.2f,.7f,.9f}};
 unsigned char mount_reference[64*64*4],mount_actual[64*64*4];State mount_before,mount_after;state(&mount_before);
 CHECK(CvSkinTargetRender(target,&reference,1,host_vp,CV_SKIN_TARGET_SCOPE));GetTextureImage(CvSkinTargetTexture(target),0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(mount_reference),mount_reference);
 CHECK(CvSkinTargetRender(target,&mounted_part,1,copied_vp,CV_SKIN_TARGET_SCOPE));GetTextureImage(CvSkinTargetTexture(target),0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(mount_actual),mount_actual);
 CHECK(!memcmp(mount_reference,mount_actual,sizeof(mount_actual)));state(&mount_after);CHECK(!memcmp(&mount_before,&mount_after,sizeof(mount_before)));
 CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));
#endif
 glEnable(0xdead);CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);
 /* Ready private model -> caller image, with full indexed state restoration. */
 GET(PFNGLACTIVETEXTUREPROC,ActiveTexture);GET(PFNGLCREATESAMPLERSPROC,CreateSamplers);GET(PFNGLBINDSAMPLERPROC,BindSampler);GET(PFNGLBLENDFUNCSEPARATEIPROC,BlendFuncSeparatei);GET(PFNGLBLENDEQUATIONSEPARATEIPROC,BlendEquationSeparatei);
 GLuint old_sampler=0;CreateSamplers(1,&old_sampler);CHECK(old_sampler);ActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,textures[0]);ActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,textures[2]);BindSampler(7,old_sampler);ActiveTexture(GL_TEXTURE5);
 BlendFuncSeparatei(0,GL_SRC_ALPHA,GL_ONE,GL_DST_ALPHA,GL_ONE_MINUS_DST_ALPHA);BlendEquationSeparatei(0,GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_SUBTRACT);Enablei(GL_BLEND,1);BlendFuncSeparatei(1,GL_ZERO,GL_ONE,GL_ONE,GL_ZERO);BlendEquationSeparatei(1,GL_FUNC_SUBTRACT,GL_FUNC_REVERSE_SUBTRACT);
 CompositeState cbefore,cafter;composite_state(&cbefore);CvSkinComposite *compositor=CvSkinCompositeCreate(resolve);CHECK(compositor);composite_state(&cafter);CHECK(!memcmp(&cbefore,&cafter,sizeof(cbefore)));
 for(unsigned pass=0;pass<2;pass++){
  int x=pass?8:0,y=pass?9:0,width=pass?37:64,height=pass?35:64;
  Disablei(GL_SCISSOR_TEST,0);ColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);ClearNamedFramebufferfv(host_fbo,GL_COLOR,0,color);ColorMaski(0,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);Enablei(GL_SCISSOR_TEST,0);ViewportIndexedf(0,(GLfloat)x,(GLfloat)y,(GLfloat)width,(GLfloat)height);
  GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(host_color),host_color);composite_state(&cbefore);
  SetLastError(0x4c525943);CHECK(CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));CHECK(GetLastError()==0x4c525943);composite_state(&cafter);CHECK(!memcmp(&cbefore,&cafter,sizeof(cbefore)));
  GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(later_color),later_color);check_composite(pixels,host_color,later_color,x,y,width,height);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(later_depth),later_depth);CHECK(!memcmp(host_depth,later_depth,sizeof(host_depth)));
 }
 /* Refusals must leave both caller pixels and bindings untouched. */
 for(unsigned flags=0;flags<3;flags++){composite_state(&cbefore);CHECK(!CvSkinCompositeDraw(compositor,target,flags));composite_state(&cafter);CHECK(!memcmp(&cbefore,&cafter,sizeof(cbefore)));}
 GLuint alias=0;CreateFramebuffers(1,&alias);NamedFramebufferTexture(alias,GL_COLOR_ATTACHMENT0,image,0);CHECK(CheckNamedFramebufferStatus(alias,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);BindFramebuffer(GL_DRAW_FRAMEBUFFER,alias);composite_state(&cbefore);CHECK(!CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));composite_state(&cafter);CHECK(!memcmp(&cbefore,&cafter,sizeof(cbefore)));BindFramebuffer(GL_DRAW_FRAMEBUFFER,host_fbo);
 GLuint sample_query=0;GenQueries(1,&sample_query);BeginQuery(GL_SAMPLES_PASSED,sample_query);CHECK(!CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));EndQuery(GL_SAMPLES_PASSED);GLuint composited_samples=1;GetQueryObjectuiv(sample_query,GL_QUERY_RESULT,&composited_samples);CHECK(composited_samples==0);
 glEnable(0xdead);CHECK(CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));CHECK(glGetError()==GL_INVALID_ENUM&&glGetError()==GL_NO_ERROR);
 CHECK(!CvSkinCompositeDraw(NULL,target,CV_SKIN_TARGET_SCOPE));CHECK(!CvSkinCompositeDraw(compositor,NULL,CV_SKIN_TARGET_SCOPE));
 CHECK(!CvSkinTargetRender(target,parts,0,identity,CV_SKIN_TARGET_SCOPE));CHECK(!CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));
 HGLRC composite_foreign=wglCreateContext(dc);CHECK(composite_foreign&&wglMakeCurrent(dc,composite_foreign));CHECK(!CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE)&&!CvSkinCompositeDestroy(compositor));CHECK(wglMakeCurrent(dc,context));CHECK(wglDeleteContext(composite_foreign));
 GET(PFNGLDRAWBUFFERSPROC,DrawBuffers);NamedFramebufferTexture(host_fbo,GL_COLOR_ATTACHMENT1,textures[2],0);GLenum multiple[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};DrawBuffers(2,multiple);composite_state(&cbefore);CHECK(!CvSkinCompositeDraw(compositor,target,CV_SKIN_TARGET_SCOPE));composite_state(&cafter);CHECK(!memcmp(&cbefore,&cafter,sizeof(cbefore)));GLenum single=GL_COLOR_ATTACHMENT0;DrawBuffers(1,&single);NamedFramebufferTexture(host_fbo,GL_COLOR_ATTACHMENT1,0,0);
 CHECK(CvSkinCompositeDestroy(compositor));Disablei(GL_BLEND,1);BlendFuncSeparatei(0,GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);BlendEquationSeparatei(0,GL_FUNC_ADD,GL_FUNC_ADD);ActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,0);BindSampler(7,0);ActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,0);ActiveTexture(GL_TEXTURE0);ViewportIndexedf(0,2.5f,3.25f,49.5f,51.75f);
 /* Restore the fixture's original image for the remaining target-only checks. */
 Disablei(GL_SCISSOR_TEST,0);ColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);ClearNamedFramebufferfv(host_fbo,GL_COLOR,0,color);ColorMaski(0,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);Enablei(GL_SCISSOR_TEST,0);GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(host_color),host_color);state(&before);
 for(unsigned flags=0;flags<3;flags++){CHECK(!CvSkinTargetRender(target,parts,2,identity,flags));CHECK(!CvSkinTargetTexture(target));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));}
 const GLenum modes[]={GL_CULL_FACE,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE,GL_SAMPLE_MASK,GL_PRIMITIVE_RESTART,GL_PRIMITIVE_RESTART_FIXED_INDEX,GL_CLIP_DISTANCE0};
 for(unsigned i=0;i<sizeof(modes)/sizeof(*modes);i++){glEnable(modes[i]);State enabled;state(&enabled);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));state(&after);CHECK(!memcmp(&enabled,&after,sizeof(enabled)));glDisable(modes[i]);CHECK(!CvSkinTargetTexture(target));}
 /* Stencil is captured and restored instead of refused: a live game pass with a
    non-default stencil state must neither change the private image nor leak
    back into the caller's state. */
 glEnable(GL_STENCIL_TEST);glStencilFuncSeparate(GL_FRONT,GL_EQUAL,0x2a,0x0f);glStencilFuncSeparate(GL_BACK,GL_LEQUAL,0x2b,0xf0);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_KEEP,GL_INCR);glStencilOpSeparate(GL_BACK,GL_KEEP,GL_DECR,GL_KEEP);glStencilMaskSeparate(GL_FRONT,0x0f);glStencilMaskSeparate(GL_BACK,0xf0);
 CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(CvSkinTargetTexture(target));
 {GLint sf=-1,sb=-1,rf=-1,rb=-1,vf=-1,vb=-1,wf=-1,wb=-1,ff=-1,fz=-1,fp=-1,bf=-1,bz=-1,bp=-1;
  glGetIntegerv(GL_STENCIL_FUNC,&sf);glGetIntegerv(GL_STENCIL_BACK_FUNC,&sb);glGetIntegerv(GL_STENCIL_REF,&rf);glGetIntegerv(GL_STENCIL_BACK_REF,&rb);
  glGetIntegerv(GL_STENCIL_VALUE_MASK,&vf);glGetIntegerv(GL_STENCIL_BACK_VALUE_MASK,&vb);glGetIntegerv(GL_STENCIL_WRITEMASK,&wf);glGetIntegerv(GL_STENCIL_BACK_WRITEMASK,&wb);
  glGetIntegerv(GL_STENCIL_FAIL,&ff);glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL,&fz);glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&fp);
  glGetIntegerv(GL_STENCIL_BACK_FAIL,&bf);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_FAIL,&bz);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_PASS,&bp);
  CHECK(glIsEnabled(GL_STENCIL_TEST)&&sf==GL_EQUAL&&sb==GL_LEQUAL&&rf==0x2a&&rb==0x2b&&vf==0x0f&&vb==0xf0&&wf==0x0f&&wb==0xf0);
  CHECK(ff==GL_KEEP&&fz==GL_KEEP&&fp==GL_INCR&&bf==GL_KEEP&&bz==GL_DECR&&bp==GL_KEEP);}
 glStencilFuncSeparate(GL_FRONT,GL_ALWAYS,0,0xff);glStencilFuncSeparate(GL_BACK,GL_ALWAYS,0,0xff);glStencilOpSeparate(GL_FRONT,GL_KEEP,GL_KEEP,GL_KEEP);glStencilOpSeparate(GL_BACK,GL_KEEP,GL_KEEP,GL_KEEP);glStencilMaskSeparate(GL_FRONT,0xff);glStencilMaskSeparate(GL_BACK,0xff);glDisable(GL_STENCIL_TEST);CHECK(CvSkinTargetTexture(target));CHECK(glGetError()==GL_NO_ERROR);
 Enablei(GL_BLEND,0);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));Disablei(GL_BLEND,0);
 ClipControl(GL_UPPER_LEFT,GL_NEGATIVE_ONE_TO_ONE);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));ClipControl(GL_LOWER_LEFT,GL_NEGATIVE_ONE_TO_ONE);glDepthRange(.1,.9);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));glDepthRange(0,1);
 GLuint query=0;GenQueries(1,&query);CHECK(query);BeginQuery(GL_SAMPLES_PASSED,query);CHECK(!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));EndQuery(GL_SAMPLES_PASSED);GLuint samples=1;GetQueryObjectuiv(query,GL_QUERY_RESULT,&samples);CHECK(samples==0);
 CvSkinTargetPart invalid[2];memcpy(invalid,parts,sizeof(parts));invalid[1].bones=2;CHECK(!CvSkinTargetRender(target,invalid,2,identity,CV_SKIN_TARGET_SCOPE));CHECK(!CvSkinTargetTexture(target));memcpy(invalid,parts,sizeof(parts));invalid[1].color[0]=NAN;CHECK(!CvSkinTargetRender(target,invalid,2,identity,CV_SKIN_TARGET_SCOPE));float bad[16];memcpy(bad,identity,64);bad[0]=NAN;CHECK(!CvSkinTargetRender(target,parts,2,bad,CV_SKIN_TARGET_SCOPE));
 CHECK(CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE));HGLRC foreign=wglCreateContext(dc);CHECK(foreign&&wglMakeCurrent(dc,foreign));CHECK(!CvSkinTargetTexture(target)&&!CvSkinTargetRender(target,parts,2,identity,CV_SKIN_TARGET_SCOPE)&&!CvSkinTargetDestroy(target));CHECK(!CvSkinPreviewBones(mesh));CHECK(wglMakeCurrent(dc,context));CHECK(wglDeleteContext(foreign));CHECK(CvSkinTargetTexture(target));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 GetTextureImage(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,sizeof(later_color),later_color);GetTextureImage(textures[1],0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,sizeof(later_depth),later_depth);CHECK(!memcmp(host_color,later_color,sizeof(host_color)));CHECK(!memcmp(host_depth,later_depth,sizeof(host_depth)));CHECK(CvSkinTargetDestroy(target)&&CvSkinPreviewDestroy(mesh));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));CHECK(glGetError()==GL_NO_ERROR);
 unsigned common_checks=checks;if(argc==3)render_private_scene(argv[1],argv[2]);
 CHECK(wglMakeCurrent(NULL,NULL));CHECK(wglDeleteContext(context));ReleaseDC(w,dc);DestroyWindow(w);
 printf("{\"skinnedCompositeGpuChecks\":%u,\"privateSceneAssertions\":%u,\"transparentPixelsAndDestinationAlphaPreserved\":true,\"depthStencilUnchanged\":true,\"indexedStateRestored\":true,\"premultipliedScaledEdgesChecked\":true,\"runtimeInstalled\":false}\n",common_checks+2,checks-common_checks-2);return 0;
}
