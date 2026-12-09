#include "skinned_target.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#endif
#include <math.h>
#include <string.h>
struct CvSkinTarget {
 HGLRC context;unsigned width,height,ready,refusal;GLuint framebuffer,color,depth;
 PFNGLCREATEFRAMEBUFFERSPROC create_fbos;PFNGLCREATETEXTURESPROC create_textures;PFNGLTEXTURESTORAGE2DPROC storage;
 PFNGLNAMEDFRAMEBUFFERTEXTUREPROC attach;PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC check;
 PFNGLDELETEFRAMEBUFFERSPROC delete_fbos;PFNGLCLEARNAMEDFRAMEBUFFERFVPROC clear;
 PFNGLBINDFRAMEBUFFERPROC bind;PFNGLVIEWPORTINDEXEDFPROC viewport;PFNGLGETFLOATI_VPROC get_float_i;
 PFNGLISENABLEDIPROC enabled_i;PFNGLENABLEIPROC enable_i;PFNGLDISABLEIPROC disable_i;
 PFNGLSTENCILFUNCSEPARATEPROC stencil_func;PFNGLSTENCILOPSEPARATEPROC stencil_op;PFNGLSTENCILMASKSEPARATEPROC stencil_mask;
 PFNGLCOLORMASKIPROC color_mask;PFNGLGETBOOLEANI_VPROC get_bool_i;PFNGLGETQUERYIVPROC query;
};
static int owner(CvSkinTarget *t){return t&&t->context==wglGetCurrentContext();}
int CvSkinTargetDestroy(CvSkinTarget *t){if(!t)return 1;if(!owner(t))return 0;if(t->framebuffer)t->delete_fbos(1,&t->framebuffer);GLuint textures[2]={t->color,t->depth};glDeleteTextures(2,textures);HeapFree(GetProcessHeap(),0,t);return 1;}
CvSkinTarget *CvSkinTargetCreate(CvSkinResolve resolve,unsigned width,unsigned height){
 DWORD error=GetLastError();CvSkinTarget *t=NULL;if(!resolve||!wglGetCurrentContext()||width<64||height<64||width>1920||height>1080)goto done;
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);if(major<4||(major==4&&minor<5))goto done;
 t=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*t));if(!t)goto done;t->context=wglGetCurrentContext();t->width=width;t->height=height;
#define GET(field,type,name) t->field=(type)resolve(name);if(!t->field)goto missing
 GET(create_fbos,PFNGLCREATEFRAMEBUFFERSPROC,"glCreateFramebuffers");GET(create_textures,PFNGLCREATETEXTURESPROC,"glCreateTextures");GET(storage,PFNGLTEXTURESTORAGE2DPROC,"glTextureStorage2D");GET(attach,PFNGLNAMEDFRAMEBUFFERTEXTUREPROC,"glNamedFramebufferTexture");GET(check,PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC,"glCheckNamedFramebufferStatus");GET(delete_fbos,PFNGLDELETEFRAMEBUFFERSPROC,"glDeleteFramebuffers");GET(clear,PFNGLCLEARNAMEDFRAMEBUFFERFVPROC,"glClearNamedFramebufferfv");GET(bind,PFNGLBINDFRAMEBUFFERPROC,"glBindFramebuffer");GET(viewport,PFNGLVIEWPORTINDEXEDFPROC,"glViewportIndexedf");GET(get_float_i,PFNGLGETFLOATI_VPROC,"glGetFloati_v");GET(enabled_i,PFNGLISENABLEDIPROC,"glIsEnabledi");GET(enable_i,PFNGLENABLEIPROC,"glEnablei");GET(disable_i,PFNGLDISABLEIPROC,"glDisablei");GET(color_mask,PFNGLCOLORMASKIPROC,"glColorMaski");GET(get_bool_i,PFNGLGETBOOLEANI_VPROC,"glGetBooleani_v");GET(query,PFNGLGETQUERYIVPROC,"glGetQueryiv");GET(stencil_func,PFNGLSTENCILFUNCSEPARATEPROC,"glStencilFuncSeparate");GET(stencil_op,PFNGLSTENCILOPSEPARATEPROC,"glStencilOpSeparate");GET(stencil_mask,PFNGLSTENCILMASKSEPARATEPROC,"glStencilMaskSeparate");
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
static int refused(CvSkinTarget *t,unsigned reason){t->refusal=reason;return 0;}
/* Complete per-face stencil state. The private FBO carries no stencil storage,
   so the private pass runs with the test disabled and the caller's state is put
   back byte for byte afterwards. */
typedef struct {GLint func,ref,vmask,wmask,fail,zfail,zpass;} CvStencil;
static void stencil_read(CvStencil s[2]){
 memset(s,0,2*sizeof(*s));
 glGetIntegerv(GL_STENCIL_FUNC,&s[0].func);glGetIntegerv(GL_STENCIL_BACK_FUNC,&s[1].func);
 glGetIntegerv(GL_STENCIL_REF,&s[0].ref);glGetIntegerv(GL_STENCIL_BACK_REF,&s[1].ref);
 glGetIntegerv(GL_STENCIL_VALUE_MASK,&s[0].vmask);glGetIntegerv(GL_STENCIL_BACK_VALUE_MASK,&s[1].vmask);
 glGetIntegerv(GL_STENCIL_WRITEMASK,&s[0].wmask);glGetIntegerv(GL_STENCIL_BACK_WRITEMASK,&s[1].wmask);
 glGetIntegerv(GL_STENCIL_FAIL,&s[0].fail);glGetIntegerv(GL_STENCIL_BACK_FAIL,&s[1].fail);
 glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL,&s[0].zfail);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_FAIL,&s[1].zfail);
 glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&s[0].zpass);glGetIntegerv(GL_STENCIL_BACK_PASS_DEPTH_PASS,&s[1].zpass);
}
static int stencil_sane(const CvStencil s[2]){
 for(unsigned k=0;k<2;k++){const CvStencil *v=s+k;
  if(v->func<GL_NEVER||v->func>GL_ALWAYS)return 0;
  const GLint ops[3]={v->fail,v->zfail,v->zpass};for(unsigned i=0;i<3;i++)if(ops[i]<GL_ZERO||ops[i]>GL_INCR_WRAP)return 0;
  if(v->ref<0||v->ref>255||(v->vmask&~0xff)||(v->wmask&~0xff))return 0;}
 return 1;
}
static void stencil_write(CvSkinTarget *t,const CvStencil s[2],GLboolean enabled){
 for(unsigned k=0;k<2;k++){GLenum face=k?GL_BACK:GL_FRONT;
  t->stencil_func(face,(GLenum)s[k].func,s[k].ref,(GLuint)s[k].vmask);
  t->stencil_op(face,(GLenum)s[k].fail,(GLenum)s[k].zfail,(GLenum)s[k].zpass);
  t->stencil_mask(face,(GLuint)s[k].wmask);}
 if(enabled)glEnable(GL_STENCIL_TEST);else glDisable(GL_STENCIL_TEST);
}
static int stencil_equal(const CvStencil a[2],const CvStencil b[2]){return !memcmp(a,b,2*sizeof(*a));}
static int supported(CvSkinTarget *t,unsigned flags){
 t->refusal=0;if(flags!=CV_SKIN_TARGET_SCOPE)return refused(t,1);
 GLint feedback=-1;glGetIntegerv(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);if(feedback)return refused(t,2);
 const GLenum queries[]={GL_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED_CONSERVATIVE,GL_TIME_ELAPSED,GL_PRIMITIVES_GENERATED,GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN};
 for(unsigned i=0;i<sizeof(queries)/sizeof(*queries);i++){GLint active=-1;t->query(queries[i],GL_CURRENT_QUERY,&active);if(active)return refused(t,0x10+i);}
 /* GL_STENCIL_TEST is captured and restored instead of being refused: the live
    blocker behind the knife reverting to the original skin was exactly this
    capability being enabled during game passes. Every other capability below
    still refuses outright. */
 const GLenum caps[]={GL_CULL_FACE,GL_RASTERIZER_DISCARD,GL_FRAMEBUFFER_SRGB,GL_MULTISAMPLE,GL_POLYGON_OFFSET_FILL,GL_POLYGON_OFFSET_LINE,GL_POLYGON_OFFSET_POINT,GL_SAMPLE_ALPHA_TO_COVERAGE,GL_SAMPLE_ALPHA_TO_ONE,GL_SAMPLE_COVERAGE,GL_SAMPLE_SHADING,GL_SAMPLE_MASK,GL_DEPTH_CLAMP,GL_COLOR_LOGIC_OP,GL_PRIMITIVE_RESTART,GL_PRIMITIVE_RESTART_FIXED_INDEX};
 for(unsigned i=0;i<sizeof(caps)/sizeof(*caps);i++)if(glIsEnabled(caps[i]))return refused(t,0x30+i);
 if(t->enabled_i(GL_BLEND,0))return refused(t,0x60);
 GLint clips=0;glGetIntegerv(GL_MAX_CLIP_DISTANCES,&clips);if(clips<0||clips>32)return refused(t,0x61);for(GLint i=0;i<clips;i++)if(glIsEnabled(GL_CLIP_DISTANCE0+(GLenum)i))return refused(t,0x80+(unsigned)i);
 GLint polygon[2]={0},origin=0,clip_depth=0;GLdouble range[2]={-1,-1};glGetIntegerv(GL_POLYGON_MODE,polygon);glGetIntegerv(GL_CLIP_ORIGIN,&origin);glGetIntegerv(GL_CLIP_DEPTH_MODE,&clip_depth);glGetDoublev(GL_DEPTH_RANGE,range);
 if(polygon[0]!=GL_FILL||polygon[1]!=GL_FILL)return refused(t,0xb0);if(origin!=GL_LOWER_LEFT)return refused(t,0xb1);if(clip_depth!=GL_NEGATIVE_ONE_TO_ONE)return refused(t,0xb2);if(range[0]!=0||range[1]!=1)return refused(t,0xb3);return 1;
}

int CvSkinTargetRenderChecked(CvSkinTarget *t,const CvSkinTargetPart *parts,unsigned count,const float projection[16],unsigned flags,CvSkinTargetDrawReport *out){
 DWORD error=GetLastError();CvSkinTargetDrawReport local={0,1,0};CvSkinTargetDrawReport *report=out?out:&local;memset(report,0,sizeof(*report));report->restored=1;int okay=0;if(!owner(t))goto done;t->ready=0;
 if(!parts||!count||count>8){t->refusal=0x100;goto done;}if(!supported(t,flags))goto done;
 for(unsigned i=0;i<count;i++){if(!parts[i].mesh||parts[i].bones!=CvSkinPreviewBones(parts[i].mesh)||!CvSkinPoseValid(parts[i].palette,parts[i].bones,projection))goto done;for(unsigned k=0;k<3;k++)if(!isfinite(parts[i].color[k])||parts[i].color[k]<0||parts[i].color[k]>1)goto done;}
 GLint draw=-1,depth_func=-1;GLboolean depth_mask=GL_FALSE,mask[4]={0};GLfloat viewport[4]={0};
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_DEPTH_FUNC,&depth_func);glGetBooleanv(GL_DEPTH_WRITEMASK,&depth_mask);t->get_bool_i(GL_COLOR_WRITEMASK,0,mask);t->get_float_i(GL_VIEWPORT,0,viewport);
 GLboolean depth=glIsEnabled(GL_DEPTH_TEST),scissor=t->enabled_i(GL_SCISSOR_TEST,0);if(draw<0||depth_func<GL_NEVER||depth_func>GL_ALWAYS)goto done;
 CvStencil stencil_state[2];GLboolean stencil=glIsEnabled(GL_STENCIL_TEST);
 if(stencil){stencil_read(stencil_state);if(!stencil_sane(stencil_state)){t->refusal=0x70;goto done;}}
 t->bind(GL_DRAW_FRAMEBUFFER,t->framebuffer);t->viewport(0,0,0,(GLfloat)t->width,(GLfloat)t->height);t->disable_i(GL_SCISSOR_TEST,0);t->color_mask(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
 if(stencil)glDisable(GL_STENCIL_TEST);
 const GLfloat clear[4]={0,0,0,0},one=1;t->clear(t->framebuffer,GL_COLOR,0,clear);t->clear(t->framebuffer,GL_DEPTH,0,&one);
 okay=1;for(unsigned i=0;i<count;i++){
  CvSkinDrawReport part={0};int result=CvSkinPreviewDrawChecked(parts[i].mesh,parts[i].palette,projection,parts[i].color,&part);
  if(part.drawn)report->drawn_parts|=1u<<i;if(part.drawn&&!part.restored)report->restored=0;
  if(!result||!part.drawn||!part.restored){t->refusal=0x200+i;okay=0;break;}
 }
 if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);glDepthFunc((GLenum)depth_func);glDepthMask(depth_mask);t->color_mask(0,mask[0],mask[1],mask[2],mask[3]);if(scissor)t->enable_i(GL_SCISSOR_TEST,0);else t->disable_i(GL_SCISSOR_TEST,0);t->viewport(0,viewport[0],viewport[1],viewport[2],viewport[3]);t->bind(GL_DRAW_FRAMEBUFFER,(GLuint)draw);
 if(stencil)stencil_write(t,stencil_state,stencil);
 GLint actual_draw=-1,actual_depth_func=-1;GLboolean actual_depth_mask=GL_FALSE,actual_mask[4]={0};GLfloat actual_viewport[4]={0};
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actual_draw);glGetIntegerv(GL_DEPTH_FUNC,&actual_depth_func);glGetBooleanv(GL_DEPTH_WRITEMASK,&actual_depth_mask);t->get_bool_i(GL_COLOR_WRITEMASK,0,actual_mask);t->get_float_i(GL_VIEWPORT,0,actual_viewport);
 int stencil_ok=glIsEnabled(GL_STENCIL_TEST)==stencil;
 if(stencil&&stencil_ok){CvStencil actual[2];stencil_read(actual);stencil_ok=stencil_equal(stencil_state,actual);}
 report->restored=report->restored&&actual_draw==draw&&actual_depth_func==depth_func&&actual_depth_mask==depth_mask&&glIsEnabled(GL_DEPTH_TEST)==depth&&t->enabled_i(GL_SCISSOR_TEST,0)==scissor&&!memcmp(actual_mask,mask,sizeof(mask))&&!memcmp(actual_viewport,viewport,sizeof(viewport))&&stencil_ok;
 report->complete=okay&&report->restored&&report->drawn_parts==((1u<<count)-1);t->ready=(unsigned)report->complete;okay=report->complete;
done:SetLastError(error);return okay;
}
int CvSkinTargetRender(CvSkinTarget *t,const CvSkinTargetPart *parts,unsigned count,const float projection[16],unsigned flags){return CvSkinTargetRenderChecked(t,parts,count,projection,flags,NULL);}
unsigned CvSkinTargetTexture(CvSkinTarget *t){return owner(t)&&t->ready?t->color:0;}
int CvSkinTargetCanComposite(CvSkinTarget *t,unsigned flags){return owner(t)&&t->ready&&supported(t,flags);}

unsigned CvSkinTargetLastRefusal(CvSkinTarget *t){return owner(t)?t->refusal:0xffff;}
