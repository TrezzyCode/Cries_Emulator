/* Owned raw-GL boundary doubles. No game context, data, or filter admission. */
#include <stdio.h>
#include <string.h>
#include "render_trim_raw.h"
static unsigned checks,queries,names;
static GLint framebuffer=9,colors=4;
static GLenum status=GL_FRAMEBUFFER_COMPLETE;
static int debug;
static GLint types[34],objects[34];
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void APIENTRY integer(GLenum n,GLint *v){queries++;if(n==GL_DRAW_FRAMEBUFFER_BINDING)*v=framebuffer;else if(n==GL_MAX_COLOR_ATTACHMENTS)*v=colors;}
static GLboolean APIENTRY enabled(GLenum n){return (GLboolean)(debug&&(n==GL_DEBUG_OUTPUT||n==GL_DEBUG_OUTPUT_SYNCHRONOUS));}
static GLenum APIENTRY complete(GLenum target){queries++;return target==GL_DRAW_FRAMEBUFFER?status:0;}
static void APIENTRY attachment(GLenum target,GLenum point,GLenum field,GLint *v){
 queries++;if(target!=GL_DRAW_FRAMEBUFFER)return;
 unsigned i=point==GL_DEPTH_ATTACHMENT?32:point==GL_STENCIL_ATTACHMENT?33:(unsigned)(point-GL_COLOR_ATTACHMENT0);if(i>=34)return;
 if(field==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)*v=types[i];else if(field==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME){*v=objects[i];names++;}
}
int main(void){
 CvResetGl gl={0};gl.integer=integer;gl.enabled=enabled;CvTrimRawGl raw={0};raw.gl=&gl;CvTrimFramebufferGl api={&raw,attachment,complete};CvTrimFramebufferProof p;
 types[0]=GL_TEXTURE;objects[0]=11;types[32]=GL_RENDERBUFFER;objects[32]=7;
 SetLastError(0x1234);CvTrimRawFramebufferProof(&api,7,&p);CHECK(GetLastError()==0x1234&&p.result==CV_TRIM_FBO_INDEPENDENT&&p.framebuffer==9&&p.framebuffer_known&&p.attachments==2&&p.reason==CV_TRIM_FBO_OTHER_ATTACHMENTS&&names==2);
 types[3]=GL_TEXTURE;objects[3]=7;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_SELECTED&&p.reason==CV_TRIM_FBO_SELECTED_ATTACHMENT);
 types[3]=GL_NONE;types[32]=GL_TEXTURE;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_SELECTED);
 types[32]=GL_RENDERBUFFER;types[33]=GL_TEXTURE;objects[33]=7;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_SELECTED);
 types[33]=GL_NONE;types[0]=123;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&p.reason==CV_TRIM_FBO_BAD_ATTACHMENT);
 types[0]=GL_TEXTURE;objects[0]=0;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&p.reason==CV_TRIM_FBO_BAD_ATTACHMENT);objects[0]=11;
 status=GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&p.reason==CV_TRIM_FBO_INCOMPLETE);status=GL_FRAMEBUFFER_COMPLETE;
 colors=33;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN);colors=0;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN);colors=4;
 debug=1;unsigned before=queries;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&!p.framebuffer_known&&queries==before);debug=0;
 framebuffer=-1;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&!p.framebuffer_known);
 framebuffer=0;before=queries;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_INDEPENDENT&&p.reason==CV_TRIM_FBO_DEFAULT&&p.attachments==0&&queries==before+1);
 framebuffer=9;api.attachment=NULL;before=queries;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&queries==before);api.attachment=attachment;
 api.status=NULL;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&queries==before);api.status=complete;
 CvTrimRawFramebufferProof(&api,0,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN&&queries==before);CvTrimRawFramebufferProof(NULL,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN);
 gl.integer=NULL;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_UNKNOWN);gl.integer=integer;
 memset(types,0,sizeof(types));memset(objects,0,sizeof(objects));colors=32;names=0;types[31]=GL_TEXTURE;objects[31]=7;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_SELECTED&&names==1);objects[31]=12;CvTrimRawFramebufferProof(&api,7,&p);CHECK(p.result==CV_TRIM_FBO_INDEPENDENT&&p.attachments==1);
 printf("{\"passed\":%u,\"scope\":\"Read-only framebuffer attachment boundary mocks; no game acceptance\"}\n",checks);return 0;
}
