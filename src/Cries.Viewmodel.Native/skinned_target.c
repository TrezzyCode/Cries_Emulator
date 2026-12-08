#include "skinned_target.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#endif
#include <math.h>
#include <string.h>
struct CvSkinTarget {
 HGLRC context;unsigned width,height,ready;GLuint framebuffer,color,depth;
 PFNGLCREATEFRAMEBUFFERSPROC create_fbos;PFNGLCREATETEXTURESPROC create_textures;PFNGLTEXTURESTORAGE2DPROC storage;
 PFNGLNAMEDFRAMEBUFFERTEXTUREPROC attach;PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC check;
 PFNGLDELETEFRAMEBUFFERSPROC delete_fbos;PFNGLCLEARNAMEDFRAMEBUFFERFVPROC clear;
 PFNGLBINDFRAMEBUFFERPROC bind;PFNGLVIEWPORTINDEXEDFPROC viewport;PFNGLGETFLOATI_VPROC get_float_i;
 PFNGLISENABLEDIPROC enabled_i;PFNGLENABLEIPROC enable_i;PFNGLDISABLEIPROC disable_i;
 PFNGLCOLORMASKIPROC color_mask;PFNGLGETBOOLEANI_VPROC get_bool_i;PFNGLGETQUERYIVPROC query;
};
static int owner(CvSkinTarget *t){return t&&t->context==wglGetCurrentContext();}
int CvSkinTargetDestroy(CvSkinTarget *t){if(!t)return 1;if(!owner(t))return 0;if(t->framebuffer)t->delete_fbos(1,&t->framebuffer);GLuint textures[2]={t->color,t->depth};glDeleteTextures(2,textures);HeapFree(GetProcessHeap(),0,t);return 1;}
CvSkinTarget *CvSkinTargetCreate(CvSkinResolve resolve,unsigned width,unsigned height){
 DWORD error=GetLastError();CvSkinTarget *t=NULL;if(!resolve||!wglGetCurrentContext()||width<64||height<64||width>1920||height>1080)goto done;
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);if(major<4||(major==4&&minor<5))goto done;
 t=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*t));if(!t)goto done;t->context=wglGetCurrentContext();t->width=width;t->height=height;
#define GET(field,type,name) t->field=(type)resolve(name);if(!t->field)goto missing
 GET(create_fbos,PFNGLCREATEFRAMEBUFFERSPROC,"glCreateFramebuffers");GET(create_textures,PFNGLCREATETEXTURESPROC,"glCreateTextures");GET(storage,PFNGLTEXTURESTORAGE2DPROC,"glTextureStorage2D");GET(attach,PFNGLNAMEDFRAMEBUFFERTEXTUREPROC,"glNamedFramebufferTexture");GET(check,PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC,"glCheckNamedFramebufferStatus");GET(delete_fbos,PFNGLDELETEFRAMEBUFFERSPROC,"glDeleteFramebuffers");GET(clear,PFNGLCLEARNAMEDFRAMEBUFFERFVPROC,"glClearNamedFramebufferfv");GET(bind,PFNGLBINDFRAMEBUFFERPROC,"glBindFramebuffer");GET(viewport,PFNGLVIEWPORTINDEXEDFPROC,"glViewportIndexedf");GET(get_float_i,PFNGLGETFLOATI_VPROC,"glGetFloati_v");GET(enabled_i,PFNGLISENABLEDIPROC,"glIsEnabledi");GET(enable_i,PFNGLENABLEIPROC,"glEnablei");GET(disable_i,PFNGLDISABLEIPROC,"glDisablei");GET(color_mask,PFNGLCOLORMASKIPROC,"glColorMaski");GET(get_bool_i,PFNGLGETBOOLEANI_VPROC,"glGetBooleani_v");GET(query,PFNGLGETQUERYIVPROC,"glGetQueryiv");
#undef GET
 t->create_fbos(1,&t->framebuffer);GLuint textures[2]={0};t->create_textures(GL_TEXTURE_2D,2,textures);t->color=textures[0];t->depth=textures[1];
 if(!t->framebuffer||!t->color||!t->depth)goto fail;
 t->storage(t->color,1,GL_RGBA8,(GLsizei)width,(GLsizei)height);t->storage(t->depth,1,GL_DEPTH_COMPONENT32F,(GLsizei)width,(GLsizei)height);
 t->attach(t->framebuffer,GL_COLOR_ATTACHMENT0,t->color,0);t->attach(t->framebuffer,GL_DEPTH_ATTACHMENT,t->depth,0);
 if(t->check(t->framebuffer,GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)goto fail;goto done;
missing:HeapFree(GetProcessHeap(),0,t);t=NULL;goto done;
fail:CvSkinTargetDestroy(t);t=NULL;
done:SetLastError(error);return t;
}
static int supported(CvSkinTarget *t,unsigned flags){
 if(flags!=CV_SKIN_TARGET_SCOPE)return 0;
 GLint feedback=-1;glGetIntegerv(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);if(feedback)return 0;
 /* Exact supported subset. Unknown conditional/statistics/stream-query state
    is the caller's explicit responsibility; this remains fixture-only. */
 const GLenum queries[]={GL_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED_CONSERVATIVE,GL_TIME_ELAPSED,GL_PRIMITIVES_GENERATED,GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN};
 for(unsigned i=0;i<sizeof(queries)/sizeof(*queries);i++){GLint active=-1;t->query(queries[i],GL_CURRENT_QUERY,&active);if(active)return 0;}
 const GLenum refused[]={GL_STENCIL_TEST,GL_CULL_FACE,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE,GL_POLYGON_OFFSET_FILL,GL_POLYGON_OFFSET_LINE,GL_POLYGON_OFFSET_POINT,GL_SAMPLE_ALPHA_TO_COVERAGE,GL_SAMPLE_ALPHA_TO_ONE,GL_SAMPLE_COVERAGE,GL_SAMPLE_SHADING,GL_SAMPLE_MASK,GL_DEPTH_CLAMP,GL_COLOR_LOGIC_OP,GL_PRIMITIVE_RESTART,GL_PRIMITIVE_RESTART_FIXED_INDEX};
 for(unsigned i=0;i<sizeof(refused)/sizeof(*refused);i++)if(glIsEnabled(refused[i]))return 0;
 if(t->enabled_i(GL_BLEND,0))return 0;
 GLint clips=0;glGetIntegerv(GL_MAX_CLIP_DISTANCES,&clips);if(clips<0||clips>32)return 0;for(GLint i=0;i<clips;i++)if(glIsEnabled(GL_CLIP_DISTANCE0+(GLenum)i))return 0;
 GLint polygon[2]={0},origin=0,clip_depth=0;GLdouble range[2]={-1,-1};glGetIntegerv(GL_POLYGON_MODE,polygon);glGetIntegerv(GL_CLIP_ORIGIN,&origin);glGetIntegerv(GL_CLIP_DEPTH_MODE,&clip_depth);glGetDoublev(GL_DEPTH_RANGE,range);
 return polygon[0]==GL_FILL&&polygon[1]==GL_FILL&&origin==GL_LOWER_LEFT&&clip_depth==GL_NEGATIVE_ONE_TO_ONE&&range[0]==0&&range[1]==1;
}
int CvSkinTargetRenderChecked(CvSkinTarget *t,const CvSkinTargetPart *parts,unsigned count,const float projection[16],unsigned flags,CvSkinTargetDrawReport *out){
 DWORD error=GetLastError();CvSkinTargetDrawReport local={0,1,0};CvSkinTargetDrawReport *report=out?out:&local;memset(report,0,sizeof(*report));report->restored=1;int okay=0;if(!owner(t))goto done;t->ready=0;
 if(!parts||!count||count>8||!supported(t,flags))goto done;
 for(unsigned i=0;i<count;i++){if(!parts[i].mesh||parts[i].bones!=CvSkinPreviewBones(parts[i].mesh)||!CvSkinPoseValid(parts[i].palette,parts[i].bones,projection))goto done;for(unsigned k=0;k<3;k++)if(!isfinite(parts[i].color[k])||parts[i].color[k]<0||parts[i].color[k]>1)goto done;}
 GLint draw=-1,depth_func=-1;GLboolean depth_mask=GL_FALSE,mask[4]={0};GLfloat viewport[4]={0};
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_DEPTH_FUNC,&depth_func);glGetBooleanv(GL_DEPTH_WRITEMASK,&depth_mask);t->get_bool_i(GL_COLOR_WRITEMASK,0,mask);t->get_float_i(GL_VIEWPORT,0,viewport);
 GLboolean depth=glIsEnabled(GL_DEPTH_TEST),scissor=t->enabled_i(GL_SCISSOR_TEST,0);if(draw<0||depth_func<GL_NEVER||depth_func>GL_ALWAYS)goto done;
 t->bind(GL_DRAW_FRAMEBUFFER,t->framebuffer);t->viewport(0,0,0,(GLfloat)t->width,(GLfloat)t->height);t->disable_i(GL_SCISSOR_TEST,0);t->color_mask(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
 const GLfloat clear[4]={0,0,0,0},one=1;t->clear(t->framebuffer,GL_COLOR,0,clear);t->clear(t->framebuffer,GL_DEPTH,0,&one);
 okay=1;for(unsigned i=0;i<count;i++){
  CvSkinDrawReport part={0};int result=CvSkinPreviewDrawChecked(parts[i].mesh,parts[i].palette,projection,parts[i].color,&part);
  if(part.drawn)report->drawn_parts|=1u<<i;if(part.drawn&&!part.restored)report->restored=0;
  if(!result||!part.drawn||!part.restored){okay=0;break;}
 }
 if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);glDepthFunc((GLenum)depth_func);glDepthMask(depth_mask);t->color_mask(0,mask[0],mask[1],mask[2],mask[3]);if(scissor)t->enable_i(GL_SCISSOR_TEST,0);else t->disable_i(GL_SCISSOR_TEST,0);t->viewport(0,viewport[0],viewport[1],viewport[2],viewport[3]);t->bind(GL_DRAW_FRAMEBUFFER,(GLuint)draw);
 GLint actual_draw=-1,actual_depth_func=-1;GLboolean actual_depth_mask=GL_FALSE,actual_mask[4]={0};GLfloat actual_viewport[4]={0};
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actual_draw);glGetIntegerv(GL_DEPTH_FUNC,&actual_depth_func);glGetBooleanv(GL_DEPTH_WRITEMASK,&actual_depth_mask);t->get_bool_i(GL_COLOR_WRITEMASK,0,actual_mask);t->get_float_i(GL_VIEWPORT,0,actual_viewport);
 report->restored=report->restored&&actual_draw==draw&&actual_depth_func==depth_func&&actual_depth_mask==depth_mask&&glIsEnabled(GL_DEPTH_TEST)==depth&&t->enabled_i(GL_SCISSOR_TEST,0)==scissor&&!memcmp(actual_mask,mask,sizeof(mask))&&!memcmp(actual_viewport,viewport,sizeof(viewport));
 report->complete=okay&&report->restored&&report->drawn_parts==((1u<<count)-1);t->ready=(unsigned)report->complete;okay=report->complete;
done:SetLastError(error);return okay;
}
int CvSkinTargetRender(CvSkinTarget *t,const CvSkinTargetPart *parts,unsigned count,const float projection[16],unsigned flags){return CvSkinTargetRenderChecked(t,parts,count,projection,flags,NULL);}
unsigned CvSkinTargetTexture(CvSkinTarget *t){return owner(t)&&t->ready?t->color:0;}
int CvSkinTargetCanComposite(CvSkinTarget *t,unsigned flags){return owner(t)&&t->ready&&supported(t,flags);}
