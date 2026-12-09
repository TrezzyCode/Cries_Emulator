#include "skinned_composite.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#endif
#include <math.h>
#include <string.h>
typedef void(APIENTRY *CvSkinDrawArrays)(GLenum,GLint,GLsizei);
struct CvSkinComposite {
 HGLRC context;GLuint program,vao,sampler;
 PFNGLCREATESHADERPROC create_shader;PFNGLSHADERSOURCEPROC shader_source;PFNGLCOMPILESHADERPROC compile_shader;PFNGLGETSHADERIVPROC shader_i;PFNGLDELETESHADERPROC delete_shader;
 PFNGLCREATEPROGRAMPROC create_program;PFNGLATTACHSHADERPROC attach;PFNGLLINKPROGRAMPROC link;PFNGLGETPROGRAMIVPROC program_i;PFNGLDELETEPROGRAMPROC delete_program;
 PFNGLCREATEVERTEXARRAYSPROC create_vaos;PFNGLDELETEVERTEXARRAYSPROC delete_vaos;PFNGLBINDVERTEXARRAYPROC bind_vao;
 PFNGLCREATESAMPLERSPROC create_samplers;PFNGLSAMPLERPARAMETERIPROC sampler_i;PFNGLDELETESAMPLERSPROC delete_samplers;PFNGLBINDSAMPLERPROC bind_sampler;
 PFNGLUSEPROGRAMPROC use;PFNGLACTIVETEXTUREPROC active;PFNGLGETINTEGERI_VPROC integer_i;PFNGLGETBOOLEANI_VPROC boolean_i;
 PFNGLGETFLOATI_VPROC float_i;PFNGLISENABLEDIPROC enabled_i;PFNGLENABLEIPROC enable_i;PFNGLDISABLEIPROC disable_i;
 PFNGLBLENDFUNCSEPARATEIPROC blend_func;PFNGLBLENDEQUATIONSEPARATEIPROC blend_eq;PFNGLCOLORMASKIPROC color_mask;CvSkinDrawArrays draw;
 PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC attachment_i;
};
static int owner(CvSkinComposite *p){return p&&p->context==wglGetCurrentContext();}
int CvSkinCompositeDestroy(CvSkinComposite *p){if(!p)return 1;if(!owner(p))return 0;if(p->program)p->delete_program(p->program);if(p->vao)p->delete_vaos(1,&p->vao);if(p->sampler)p->delete_samplers(1,&p->sampler);HeapFree(GetProcessHeap(),0,p);return 1;}
static GLuint shader(CvSkinComposite *p,GLenum type,const char *text){GLuint s=p->create_shader(type);if(!s)return 0;p->shader_source(s,1,&text,NULL);p->compile_shader(s);GLint okay=0;p->shader_i(s,GL_COMPILE_STATUS,&okay);if(!okay){p->delete_shader(s);return 0;}return s;}
CvSkinComposite *CvSkinCompositeCreate(CvSkinResolve resolve){
 DWORD error=GetLastError();CvSkinComposite *p=NULL;if(!resolve||!wglGetCurrentContext())goto done;
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);if(major<4||(major==4&&minor<5))goto done;
 p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));if(!p)goto done;p->context=wglGetCurrentContext();
#define GET(field,type,name) p->field=(type)resolve(name);if(!p->field)goto missing
 GET(create_shader,PFNGLCREATESHADERPROC,"glCreateShader");GET(shader_source,PFNGLSHADERSOURCEPROC,"glShaderSource");GET(compile_shader,PFNGLCOMPILESHADERPROC,"glCompileShader");GET(shader_i,PFNGLGETSHADERIVPROC,"glGetShaderiv");GET(delete_shader,PFNGLDELETESHADERPROC,"glDeleteShader");GET(create_program,PFNGLCREATEPROGRAMPROC,"glCreateProgram");GET(attach,PFNGLATTACHSHADERPROC,"glAttachShader");GET(link,PFNGLLINKPROGRAMPROC,"glLinkProgram");GET(program_i,PFNGLGETPROGRAMIVPROC,"glGetProgramiv");GET(delete_program,PFNGLDELETEPROGRAMPROC,"glDeleteProgram");GET(create_vaos,PFNGLCREATEVERTEXARRAYSPROC,"glCreateVertexArrays");GET(delete_vaos,PFNGLDELETEVERTEXARRAYSPROC,"glDeleteVertexArrays");GET(bind_vao,PFNGLBINDVERTEXARRAYPROC,"glBindVertexArray");GET(create_samplers,PFNGLCREATESAMPLERSPROC,"glCreateSamplers");GET(sampler_i,PFNGLSAMPLERPARAMETERIPROC,"glSamplerParameteri");GET(delete_samplers,PFNGLDELETESAMPLERSPROC,"glDeleteSamplers");GET(bind_sampler,PFNGLBINDSAMPLERPROC,"glBindSampler");GET(use,PFNGLUSEPROGRAMPROC,"glUseProgram");GET(active,PFNGLACTIVETEXTUREPROC,"glActiveTexture");GET(integer_i,PFNGLGETINTEGERI_VPROC,"glGetIntegeri_v");GET(boolean_i,PFNGLGETBOOLEANI_VPROC,"glGetBooleani_v");GET(float_i,PFNGLGETFLOATI_VPROC,"glGetFloati_v");GET(enabled_i,PFNGLISENABLEDIPROC,"glIsEnabledi");GET(enable_i,PFNGLENABLEIPROC,"glEnablei");GET(disable_i,PFNGLDISABLEIPROC,"glDisablei");GET(blend_func,PFNGLBLENDFUNCSEPARATEIPROC,"glBlendFuncSeparatei");GET(blend_eq,PFNGLBLENDEQUATIONSEPARATEIPROC,"glBlendEquationSeparatei");GET(color_mask,PFNGLCOLORMASKIPROC,"glColorMaski");GET(draw,CvSkinDrawArrays,"glDrawArrays");GET(attachment_i,PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC,"glGetFramebufferAttachmentParameteriv");
#undef GET
 const char *vs="#version 450\nout vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=p;gl_Position=vec4(p*2-1,0,1);}";
 const char *fs="#version 450\nlayout(binding=7)uniform sampler2D image;in vec2 uv;layout(location=0)out vec4 pixel;void main(){pixel=texture(image,uv);}";
 GLuint v=shader(p,GL_VERTEX_SHADER,vs),f=shader(p,GL_FRAGMENT_SHADER,fs);if(!v||!f){if(v)p->delete_shader(v);if(f)p->delete_shader(f);goto fail;}
 p->program=p->create_program();if(!p->program){p->delete_shader(v);p->delete_shader(f);goto fail;}p->attach(p->program,v);p->attach(p->program,f);p->link(p->program);p->delete_shader(v);p->delete_shader(f);GLint okay=0;p->program_i(p->program,GL_LINK_STATUS,&okay);if(!okay)goto fail;
 p->create_vaos(1,&p->vao);p->create_samplers(1,&p->sampler);if(!p->vao||!p->sampler)goto fail;
 p->sampler_i(p->sampler,GL_TEXTURE_MIN_FILTER,GL_LINEAR);p->sampler_i(p->sampler,GL_TEXTURE_MAG_FILTER,GL_LINEAR);p->sampler_i(p->sampler,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);p->sampler_i(p->sampler,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);goto done;
missing:HeapFree(GetProcessHeap(),0,p);p=NULL;goto done;
fail:CvSkinCompositeDestroy(p);p=NULL;
done:SetLastError(error);return p;
}
int CvSkinCompositeDrawChecked(CvSkinComposite *p,CvSkinTarget *target,unsigned flags,CvSkinCompositeReport *out){
 DWORD error=GetLastError();CvSkinCompositeReport local={0,1};CvSkinCompositeReport *report=out?out:&local;memset(report,0,sizeof(*report));report->restored=1;int okay=0;if(!owner(p)||!CvSkinTargetCanComposite(target,flags))goto done;
 GLuint texture=CvSkinTargetTexture(target);if(!texture)goto done;
 GLint destination=-1;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&destination);if(destination<0)goto done;
 GLint outputs=0;glGetIntegerv(GL_MAX_DRAW_BUFFERS,&outputs);if(outputs<1||outputs>32)goto done;
 for(GLint i=0;i<outputs;i++){GLint buffer=-1;glGetIntegerv(GL_DRAW_BUFFER0+(GLenum)i,&buffer);if(buffer<0||(i==0&&buffer==GL_NONE)||(i>0&&buffer!=GL_NONE))goto done;}
 if(destination){GLint count=0;glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS,&count);if(count<1||count>32)goto done;
  for(GLint i=0;i<count;i++){GLint type=-1,name=-1;p->attachment_i(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+(GLenum)i,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);if(type==GL_TEXTURE){p->attachment_i(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+(GLenum)i,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);if(name<0||(GLuint)name==texture)goto done;}else if(type!=GL_NONE&&type!=GL_RENDERBUFFER)goto done;}
 }
 /* Texture-view/image aliases cannot be inferred from a name query. The
    owned fixture must establish disjoint images; no game admission exists. */
 GLint program=-1,vao=-1,active=-1,binding=-1,sampler=-1,blend[6]={0};GLboolean mask[4]={0},depth_mask=0;GLfloat viewport[4]={0};
 glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ACTIVE_TEXTURE,&active);p->integer_i(GL_SAMPLER_BINDING,7,&sampler);p->float_i(GL_VIEWPORT,0,viewport);p->boolean_i(GL_COLOR_WRITEMASK,0,mask);glGetBooleanv(GL_DEPTH_WRITEMASK,&depth_mask);
 const GLenum factors[]={GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA,GL_BLEND_EQUATION_RGB,GL_BLEND_EQUATION_ALPHA};for(unsigned i=0;i<6;i++)p->integer_i(factors[i],0,blend+i);
 if(program<0||vao<0||active<GL_TEXTURE0||sampler<0||viewport[2]<=0||viewport[3]<=0)goto done;for(unsigned i=0;i<4;i++)if(!isfinite(viewport[i]))goto done;
 p->active(GL_TEXTURE7);glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);p->active((GLenum)active);GLint active_check=-1;glGetIntegerv(GL_ACTIVE_TEXTURE,&active_check);if(active_check!=active){report->restored=0;goto done;}if(binding<0)goto done;
 GLboolean depth=glIsEnabled(GL_DEPTH_TEST),scissor=p->enabled_i(GL_SCISSOR_TEST,0),enabled=p->enabled_i(GL_BLEND,0),stencil=glIsEnabled(GL_STENCIL_TEST);
 glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);p->disable_i(GL_SCISSOR_TEST,0);p->color_mask(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);p->enable_i(GL_BLEND,0);p->blend_func(0,GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);p->blend_eq(0,GL_FUNC_ADD,GL_FUNC_ADD);
 /* The composite quad must cover its own rectangle; a caller stencil test would
    otherwise clip it with unrelated game reference values. Disabled for the
    quad only, restored exactly below. */
 if(stencil)glDisable(GL_STENCIL_TEST);
 p->active(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,texture);p->bind_sampler(7,p->sampler);p->active((GLenum)active);p->use(p->program);p->bind_vao(p->vao);p->draw(GL_TRIANGLES,0,3);report->drawn=1;
 p->bind_vao((GLuint)vao);p->use((GLuint)program);p->active(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,(GLuint)binding);p->bind_sampler(7,(GLuint)sampler);p->active((GLenum)active);
 p->blend_func(0,(GLenum)blend[0],(GLenum)blend[1],(GLenum)blend[2],(GLenum)blend[3]);p->blend_eq(0,(GLenum)blend[4],(GLenum)blend[5]);if(enabled)p->enable_i(GL_BLEND,0);else p->disable_i(GL_BLEND,0);p->color_mask(0,mask[0],mask[1],mask[2],mask[3]);if(scissor)p->enable_i(GL_SCISSOR_TEST,0);else p->disable_i(GL_SCISSOR_TEST,0);glDepthMask(depth_mask);if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);if(stencil)glEnable(GL_STENCIL_TEST);
 GLint actual_program=-1,actual_vao=-1,actual_active=-1,actual_binding=-1,actual_sampler=-1,actual_blend[6]={0},actual_destination=-1;GLboolean actual_mask[4]={0},actual_depth_mask=0;GLfloat actual_viewport[4]={0};
 glGetIntegerv(GL_CURRENT_PROGRAM,&actual_program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&actual_vao);glGetIntegerv(GL_ACTIVE_TEXTURE,&actual_active);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actual_destination);p->integer_i(GL_SAMPLER_BINDING,7,&actual_sampler);p->float_i(GL_VIEWPORT,0,actual_viewport);p->boolean_i(GL_COLOR_WRITEMASK,0,actual_mask);glGetBooleanv(GL_DEPTH_WRITEMASK,&actual_depth_mask);
 for(unsigned i=0;i<6;i++)p->integer_i(factors[i],0,actual_blend+i);p->active(GL_TEXTURE7);glGetIntegerv(GL_TEXTURE_BINDING_2D,&actual_binding);p->active((GLenum)active);GLint final_active=-1;glGetIntegerv(GL_ACTIVE_TEXTURE,&final_active);
 report->restored=actual_program==program&&actual_vao==vao&&actual_active==active&&final_active==active&&actual_binding==binding&&actual_sampler==sampler&&actual_destination==destination&&actual_depth_mask==depth_mask&&glIsEnabled(GL_DEPTH_TEST)==depth&&p->enabled_i(GL_SCISSOR_TEST,0)==scissor&&p->enabled_i(GL_BLEND,0)==enabled&&glIsEnabled(GL_STENCIL_TEST)==stencil&&!memcmp(actual_mask,mask,sizeof(mask))&&!memcmp(actual_viewport,viewport,sizeof(viewport))&&!memcmp(actual_blend,blend,sizeof(blend));okay=report->drawn&&report->restored;
done:SetLastError(error);return okay;
}

int CvSkinCompositeDraw(CvSkinComposite *p,CvSkinTarget *target,unsigned flags){return CvSkinCompositeDrawChecked(p,target,flags,NULL);}
