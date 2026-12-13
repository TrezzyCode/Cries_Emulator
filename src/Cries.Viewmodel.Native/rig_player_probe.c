#define WIN32_LEAN_AND_MEAN
#include "rig_player.h"
#include "observer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

static void put32(unsigned char *p,uint32_t v){memcpy(p,&v,4);}static void put64(unsigned char *p,uint64_t v){memcpy(p,&v,8);}
static size_t own_scene(unsigned char *s,unsigned action){
 uint32_t h[8]={0x31534743,1,2,3,64,64,0,0};memcpy(s,h,32);memcpy(s+32,identity,64);size_t at=96;
 for(unsigned part=0;part<2;part++){
  uint32_t p[4]={3,3,1,part?0xff8844:0x66ddff};memcpy(s+at,p,16);at+=16;
  CvSkinVertex v[3];memcpy(v,vertices,sizeof(v));for(unsigned j=0;j<3;j++){v[j].position[0]*=.45f;v[j].position[1]*=.45f;v[j].position[0]+=part?.3f:-.3f;}
  memcpy(s+at,v,sizeof(v));at+=sizeof(v);memcpy(s+at,indices,sizeof(indices));at+=sizeof(indices);
  for(unsigned f=0;f<3;f++){float palette[16];memcpy(palette,identity,64);palette[13]=(action?-.12f:.12f)*(float)f;memcpy(s+at,palette,64);at+=64;}
 }return at;
}
static unsigned char *resource(int argc,char **argv,size_t *bytes){
 if(argc>1){FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long n=ftell(f);CHECK(n>0&&(unsigned long)n<=CV_RIG_BYTES);rewind(f);unsigned char *p=malloc((size_t)n);CHECK(p);CHECK(fread(p,1,(size_t)n,f)==(size_t)n);CHECK(!fclose(f));*bytes=(size_t)n;return p;}
 unsigned char *p=calloc(1,8192);CHECK(p);size_t first=160,n=own_scene(p+first,0),second=(first+n+15)&~(size_t)15;CHECK(own_scene(p+second,1)==n);*bytes=second+n;
 put32(p,0x31504b43);put32(p+4,1);put32(p+8,2);put32(p+12,64);put64(p+16,*bytes);
 for(unsigned i=0;i<2;i++){unsigned char *r=p+32+i*64;put32(r,i+1);put32(r+4,1000);put64(r+8,i?second:first);put32(r+16,(uint32_t)n);put32(r+20,!i);CHECK(CvObserverHash(p+(i?second:first),n,r+24));}return p;
}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);if(argc>3)return 2;
 size_t bytes=0;unsigned char *raw=resource(argc,argv,&bytes);CvRigActionPack pack;CHECK(CvRigActionPackDecode(raw,bytes,&pack));
 WNDCLASSA wc={0};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleW(NULL);wc.lpszClassName="CriesRigPlayerOwned";CHECK(RegisterClassA(&wc));HWND window=CreateWindowA(wc.lpszClassName,"",WS_POPUP,0,0,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);HDC dc=GetDC(window);CHECK(dc);
 PIXELFORMATDESCRIPTOR pf={0};pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;int format=ChoosePixelFormat(dc,&pf);CHECK(format&&SetPixelFormat(dc,format,&pf));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 GET(PFNGLGETTEXTUREIMAGEPROC,GetTextureImage);GET(PFNGLVIEWPORTINDEXEDFPROC,ViewportIndexedf);GET(PFNGLSCISSORINDEXEDPROC,ScissorIndexed);GET(PFNGLENABLEIPROC,Enablei);GET(PFNGLCOLORMASKIPROC,ColorMaski);
 glDisable(GL_MULTISAMPLE);glDisable(GL_DITHER);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDepthFunc(GL_GREATER);glDepthMask(GL_FALSE);ViewportIndexedf(0,2.5f,3.25f,49.5f,51.75f);ScissorIndexed(0,3,4,5,6);Enablei(GL_SCISSOR_TEST,0);ColorMaski(0,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);
 unsigned width=argc>1?720:64,height=argc>1?480:64;size_t pixel_bytes=(size_t)width*height*4;unsigned char *actual=malloc(pixel_bytes),*expected=malloc(pixel_bytes),*prior=malloc(pixel_bytes);CHECK(actual&&expected&&prior);
 State before,after;state(&before);CvRigPlayer *player=CvRigPlayerCreate(resolve,raw,bytes,width,height);CHECK(player&&!CvRigPlayerTexture(player));CvSkinTarget *target=CvSkinTargetCreate(resolve,width,height);CHECK(target);
 CvSkinPreview *meshes[CV_RIG_PARTS]={0};const CvRigScene *base=&pack.actions[0].scene;
 for(unsigned i=0;i<base->count;i++){const CvRigPart *p=base->parts+i;meshes[i]=CvSkinPreviewCreate(resolve,p->vertices,p->vertex_count,p->indices,p->index_count,p->bones);CHECK(meshes[i]);}state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 unsigned different_images=0,total_images=0;
 for(unsigned a=0;a<pack.count;a++){
  const CvRigAction *action=pack.actions+a;size_t visible=0;
  uint64_t times[4]={0,action->duration_ms/2,action->duration_ms-1,action->duration_ms};
  for(unsigned sample=0;sample<4;sample++){
   uint64_t time=action->loop?times[sample]%action->duration_ms:(times[sample]>=action->duration_ms?action->duration_ms:times[sample]);uint32_t frame=(uint32_t)(time*(action->scene.frames-1)/action->duration_ms);
   float projection[16];memcpy(projection,action->scene.projection,64);if(sample==2)projection[0]=-projection[0];
   state(&before);CvRigPlaybackReport report={0};CHECK(CvRigPlayerRender(player,action->id,times[sample],projection,CV_SKIN_TARGET_SCOPE,&report));CHECK(report.action==action->id&&report.frame==frame&&report.visibility==((1u<<base->count)-1)&&report.render.complete&&report.render.restored&&report.render.drawn_parts==((1u<<base->count)-1));CHECK(report.finished==(!action->loop&&times[sample]>=action->duration_ms));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
   CvSkinTargetPart parts[CV_RIG_PARTS]={0};
   /* The player blends the two neighbouring baked frames; the expectation computes the same pose on its own. */
   static float blended[CV_RIG_PARTS][CV_SKIN_BONES*16];uint32_t next=frame+1<action->scene.frames?frame+1:frame;double position=(double)time*(action->scene.frames-1)/action->duration_ms;float alpha=next==frame?0.0f:(float)(position-frame);
   for(unsigned i=0;i<base->count;i++){const float *first=CvRigScenePalette(&action->scene,i,frame),*second=CvRigScenePalette(&action->scene,i,next);parts[i].mesh=meshes[i];parts[i].bones=base->parts[i].bones;for(unsigned k=0;k<base->parts[i].bones*16;k++)blended[i][k]=alpha>0?first[k]+(second[k]-first[k])*alpha:first[k];parts[i].palette=blended[i];memcpy(parts[i].color,base->parts[i].color,sizeof(parts[i].color));}
   CvSkinTargetDrawReport direct={0};CHECK(CvSkinTargetRenderChecked(target,parts,base->count,projection,CV_SKIN_TARGET_SCOPE,&direct)&&direct.complete&&direct.restored);CHECK(CvRigPlayerTexture(player)&&CvSkinTargetTexture(target));GetTextureImage(CvRigPlayerTexture(player),0,GL_RGBA,GL_UNSIGNED_BYTE,(GLsizei)pixel_bytes,actual);GetTextureImage(CvSkinTargetTexture(target),0,GL_RGBA,GL_UNSIGNED_BYTE,(GLsizei)pixel_bytes,expected);CHECK(!memcmp(actual,expected,pixel_bytes));
   for(size_t i=3;i<pixel_bytes;i+=4)if(actual[i])visible++;
   if(sample&&memcmp(prior,actual,pixel_bytes))different_images++;memcpy(prior,actual,pixel_bytes);total_images++;
   if(argc==3&&action->id==CV_RIG_INSPECT&&sample==1){FILE *f=fopen(argv[2],"wb");CHECK(f);CHECK(fwrite(actual,1,pixel_bytes,f)==pixel_bytes);CHECK(!fclose(f));}
  }CHECK(visible>0);
 }
 CHECK(different_images>0);CvRigPlaybackReport report={0};const float *projection=base->projection;state(&before);CHECK(!CvRigPlayerRender(player,99,0,projection,CV_SKIN_TARGET_SCOPE,&report)&&!CvRigPlayerTexture(player));CHECK(!CvRigPlayerRender(player,1,0,projection,0,&report)&&!CvRigPlayerTexture(player));float invalid[16];memcpy(invalid,projection,64);invalid[0]=NAN;CHECK(!CvRigPlayerRender(player,1,0,invalid,CV_SKIN_TARGET_SCOPE,&report)&&report.render.drawn_parts==0&&report.render.restored&&!CvRigPlayerTexture(player));state(&after);CHECK(!memcmp(&before,&after,sizeof(before)));
 raw[0]^=1;CHECK(!CvRigPlayerCreate(resolve,raw,bytes,width,height));CHECK(CvRigPlayerRender(player,1,0,projection,CV_SKIN_TARGET_SCOPE,&report)&&report.render.complete);raw[0]^=1;
 CHECK(CvRigPlayerDestroy(player));for(unsigned i=0;i<base->count;i++)CHECK(CvSkinPreviewDestroy(meshes[i]));CHECK(CvSkinTargetDestroy(target));CHECK(glGetError()==GL_NO_ERROR);free(raw);free(actual);free(expected);free(prior);CHECK(wglMakeCurrent(NULL,NULL)&&wglDeleteContext(context));ReleaseDC(window,dc);DestroyWindow(window);
 printf("{\"rigPlayerGpuChecks\":%u,\"privateResource\":%s,\"imagesCompared\":%u,\"differingSampleImages\":%u,\"width\":%u,\"height\":%u,\"commonClipFrameVerified\":true,\"stateRestored\":true,\"runtimeInstalled\":false,\"gameActionSynchronization\":false}\n",checks,argc>1?"true":"false",total_images,different_images,width,height);return 0;
}

