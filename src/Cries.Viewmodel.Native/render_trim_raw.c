#include "render_trim_raw.h"
#include <string.h>
void CvTrimRawFramebufferProof(const CvTrimFramebufferGl *g,GLuint selected,CvTrimFramebufferProof *p){
 DWORD error=GetLastError();if(!p)return;memset(p,0,sizeof(*p));p->queried=1;p->reason=CV_TRIM_FBO_UNAVAILABLE;
 if(!selected||!g||!g->raw||!g->attachment||!g->status)goto done;
 if(!CvTrimRawFramebuffer(g->raw,GL_DRAW_FRAMEBUFFER,&p->framebuffer))goto done;p->framebuffer_known=1;
 if(!p->framebuffer){p->result=CV_TRIM_FBO_INDEPENDENT;p->reason=CV_TRIM_FBO_DEFAULT;goto done;}
 GLint count=-1;g->raw->gl->integer(GL_MAX_COLOR_ATTACHMENTS,&count);if(count<1||count>32)goto done;
 if(g->status(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){p->reason=CV_TRIM_FBO_INCOMPLETE;goto done;}
 for(GLint i=0;i<count+2;i++){
  GLenum attachment=i<count?GL_COLOR_ATTACHMENT0+(GLenum)i:(i==count?GL_DEPTH_ATTACHMENT:GL_STENCIL_ATTACHMENT);GLint type=-1,name=-1;
  g->attachment(GL_DRAW_FRAMEBUFFER,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);if(type==GL_NONE)continue;
  if(type!=GL_TEXTURE&&type!=GL_RENDERBUFFER){p->reason=CV_TRIM_FBO_BAD_ATTACHMENT;goto done;}
  g->attachment(GL_DRAW_FRAMEBUFFER,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);if(name<1){p->reason=CV_TRIM_FBO_BAD_ATTACHMENT;goto done;}p->attachments++;
  if(type==GL_TEXTURE&&(GLuint)name==selected){p->result=CV_TRIM_FBO_SELECTED;p->reason=CV_TRIM_FBO_SELECTED_ATTACHMENT;goto done;}
 }
 p->result=CV_TRIM_FBO_INDEPENDENT;p->reason=CV_TRIM_FBO_OTHER_ATTACHMENTS;
done:SetLastError(error);
}
int CvTrimRawCopy2D(const CvTrimRawGl *r,GLenum target,uint32_t *texture){
 DWORD error=GetLastError();int okay=0;GLint value=-1;
 if(target!=GL_TEXTURE_2D||!r||!r->gl||!r->gl->integer||!r->gl->enabled||!texture)goto done;
 if(r->gl->enabled(GL_DEBUG_OUTPUT)||r->gl->enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS))goto done;
 /* This is the CURRENT ACTIVE unit, not sampler unit zero. Do not change it. */
 r->gl->integer(GL_TEXTURE_BINDING_2D,&value);if(value<=0)goto done;
 *texture=(uint32_t)value;okay=1;
done:SetLastError(error);return okay;
}
int CvTrimRawFramebuffer(const CvTrimRawGl *r,GLenum target,uint32_t *framebuffer){
 DWORD error=GetLastError();int okay=0;GLenum query=0;GLint value=-1;
 if(!r||!r->gl||!r->gl->integer||!r->gl->enabled||!framebuffer)goto done;
 if(target==GL_FRAMEBUFFER||target==GL_DRAW_FRAMEBUFFER)query=GL_DRAW_FRAMEBUFFER_BINDING;
 else if(target==GL_READ_FRAMEBUFFER)query=GL_READ_FRAMEBUFFER_BINDING;
 else goto done;
 /* Refuse debug output entirely here: even a getter may call application code. */
 if(r->gl->enabled(GL_DEBUG_OUTPUT)||r->gl->enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS))goto done;
 r->gl->integer(query,&value);if(value<0)goto done;
 *framebuffer=(uint32_t)value;okay=1;
done:SetLastError(error);return okay;
}
int CvTrimRawAccept(const CvTrimRawGl *r,GLuint program,GLint location,GLuint unit,GLuint texture){
 DWORD error=GetLastError();int okay=0;if(!r||!r->gl||!r->gl->integer||!r->gl->integer_i||!r->gl->enabled||!r->uniform_i||!r->query_i||location<0||unit>31||!program||!texture)goto done;
 const CvResetGl *g=r->gl;GLint value=-1,color[4]={0};
 g->integer(GL_CURRENT_PROGRAM,&value);if(value!=(GLint)program)goto done;
 r->uniform_i(program,location,&value);if(value!=(GLint)unit)goto done;
 g->integer_i(GL_TEXTURE_BINDING_2D,unit,&value);if(value!=(GLint)texture)goto done;
 g->integer(GL_DRAW_FRAMEBUFFER_BINDING,&value);if(value)goto done;
 if(!g->enabled(GL_BLEND)||!g->enabled(GL_DEPTH_TEST)||g->enabled(GL_RASTERIZER_DISCARD))goto done;
 if(g->enabled(GL_STENCIL_TEST)){const GLenum ops[]={GL_STENCIL_FAIL,GL_STENCIL_PASS_DEPTH_FAIL,GL_STENCIL_PASS_DEPTH_PASS,GL_STENCIL_BACK_FAIL,GL_STENCIL_BACK_PASS_DEPTH_FAIL,GL_STENCIL_BACK_PASS_DEPTH_PASS};for(unsigned i=0;i<sizeof(ops)/sizeof(ops[0]);i++){g->integer(ops[i],&value);if(value!=GL_KEEP)goto done;}}
 g->integer(GL_DEPTH_WRITEMASK,&value);if(value)goto done;g->integer(GL_DEPTH_FUNC,&value);if(value!=GL_LESS&&value!=GL_LEQUAL)goto done;
 g->integer(GL_COLOR_WRITEMASK,color);if(color[0]!=1||color[1]!=1||color[2]!=1)goto done;
 g->integer(GL_BLEND_SRC_RGB,&value);if(value!=GL_SRC_ALPHA)goto done;g->integer(GL_BLEND_DST_RGB,&value);if(value!=GL_ONE)goto done;
 g->integer(GL_BLEND_EQUATION_RGB,&value);if(value!=GL_FUNC_ADD)goto done;g->integer(GL_BLEND_EQUATION_ALPHA,&value);if(value!=GL_FUNC_ADD)goto done;
 g->integer(GL_TRANSFORM_FEEDBACK_ACTIVE,&value);if(value)goto done;
 const GLenum queries[]={GL_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED,GL_ANY_SAMPLES_PASSED_CONSERVATIVE,GL_PRIMITIVES_GENERATED,GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN,GL_TIME_ELAPSED};
 for(unsigned i=0;i<sizeof(queries)/sizeof(queries[0]);i++){value=-1;r->query_i(queries[i],GL_CURRENT_QUERY,&value);if(value)goto done;}
 if(g->enabled(GL_DEBUG_OUTPUT)||g->enabled(GL_DEBUG_OUTPUT_SYNCHRONOUS)){void *callback=(void*)(uintptr_t)1;if(!r->pointer)goto done;r->pointer(GL_DEBUG_CALLBACK_FUNCTION,&callback);if(callback)goto done;}
 okay=1;
done:SetLastError(error);return okay;
}
