#include <string.h>
#include "render_trim.h"
/* One temporary visual candidate, not a general particle or production
   allowlist. Exact additive32x32 small-glow source+RGBA identity from private
   capture. No texture bytes, object IDs, smoke/flame/UI entries are embedded. */
static const char *vertex="0d199ef494362cc6ef76da8bc42d0006a895fa9ac40b96d60f98ffacf55f642a";
static const char *fragment="f8417f2039c991ab331ea0f0a6ecae0a08b06238874c1e56049ddef2bf38096d";
static const char *texture_hash="0f6840455c3668866a376c8ea0da42587400f04b77924855b3d88de05fd04bd9";
static int digest_is(const unsigned char *bytes,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[i*2]!=digits[bytes[i]>>4]||hex[i*2+1]!=digits[bytes[i]&15])return 0;return 1;}
void CvTrimReset(CvRenderTrim *s){if(s){memset(s,0,sizeof(*s));s->epoch=1;}}
unsigned CvTrimClassify(const char *n){
 if(!n)return CV_TRIM_UNSAFE;
 if(!strncmp(n,"glGet",5)||!strncmp(n,"glIs",4)||!strncmp(n,"wglGet",6))return 0;
 if(strstr(n,"ImageTexture")||strstr(n,"Handle")||strstr(n,"DispatchCompute")||strstr(n,"BeginTransformFeedback")||strstr(n,"BeginConditionalRender")||strstr(n,"CallList")||strstr(n,"ImportMemory")||strstr(n,"StorageMem")||strstr(n,"EGLImage")||strstr(n,"Semaphore")||strstr(n,"TextureView")||!strcmp(n,"wglBindTexImageARB")||!strcmp(n,"wglReleaseTexImageARB")||!strncmp(n,"wglDX",5)||!strcmp(n,"wglCopyContext"))return CV_TRIM_UNSAFE;
 if(!strncmp(n,"glBindTexture",13)||!strcmp(n,"glActiveTexture"))return 0;
 if(!strcmp(n,"glInvalidateFramebuffer")||!strcmp(n,"glInvalidateSubFramebuffer"))return CV_TRIM_FRAMEBUFFER_INVALIDATE;
 if(!strcmp(n,"glCopyTexSubImage2D"))return CV_TRIM_COPY_2D;
 if(!strcmp(n,"glTexParameterf")||!strcmp(n,"glTexParameterfv")||!strcmp(n,"glTexParameteri")||!strcmp(n,"glTexParameteriv"))return CV_TRIM_PARAMETER_2D;
 if(strstr(n,"Tex")||strstr(n,"GenerateMipmap")||strstr(n,"CopyImage")||strstr(n,"FramebufferTexture")||!strncmp(n,"glBindFramebuffer",17))return CV_TRIM_MUTATION;
 /* Named targets are NOT the current draw binding. Keep this before glClear*. */
 if(strstr(n,"BlitNamedFramebuffer")||strstr(n,"ClearNamedFramebuffer")||strstr(n,"InvalidateNamedFramebuffer")||strstr(n,"DiscardFramebuffer"))return CV_TRIM_MUTATION;
 if(!strncmp(n,"glDraw",6)||!strncmp(n,"glClear",7)||!strncmp(n,"glBlitFramebuffer",17)||!strcmp(n,"glCopyPixels")||!strcmp(n,"glBitmap")||!strcmp(n,"glBegin")||!strncmp(n,"glRect",6)||!strncmp(n,"glEval",6))return CV_TRIM_FRAMEBUFFER_WRITE;
 return 0;
}
void CvTrimOperation(CvRenderTrim *s,unsigned op,int known,uint32_t framebuffer){
 if(!s)return;if(op&CV_TRIM_UNSAFE){s->unsafe=1;if(s->valid)s->invalidated++;s->valid=0;return;}
 if(!s->valid)return;if((op&(CV_TRIM_MUTATION|CV_TRIM_COPY_2D|CV_TRIM_PARAMETER_2D))||((op&(CV_TRIM_FRAMEBUFFER_WRITE|CV_TRIM_FRAMEBUFFER_INVALIDATE))&&(!known||framebuffer))){s->valid=0;s->invalidated++;if(++s->epoch==0){s->unsafe=1;}}
}
static void trim_destination(CvRenderTrim *s,CvTrimCopyInfo *info,int known,uint64_t group,uint32_t destination){
 if(!s->valid)return;info->checked++;info->known=known!=0;info->group=group;info->destination=destination;
 /* Global mutation/deletion/reuse tracking remains intact. Storage aliases
    (views, external memory/pbuffer images) are sticky-unsafe even BEFORE learn.
    A numeric name alone, zero/default object or foreign share group is no proof. */
 if(!s->unsafe&&known&&destination&&group&&group==s->executable.identity.share_group&&destination!=s->texture){info->unrelated++;return;}
 info->revoked++;CvTrimOperation(s,CV_TRIM_MUTATION,0,0);
}
void CvTrimCopy2D(CvRenderTrim *s,int known,uint64_t group,uint32_t destination){if(s)trim_destination(s,&s->copy,known,group,destination);}
void CvTrimParameter2D(CvRenderTrim *s,int known,uint64_t group,uint32_t destination){if(s)trim_destination(s,&s->parameters,known,group,destination);}
void CvTrimFramebufferWrite(CvRenderTrim *s,int known,uint64_t group,uint32_t framebuffer){
 if(!s||!s->valid)return;s->framebuffer.checked++;s->framebuffer.group=group;s->framebuffer.framebuffer=framebuffer;s->framebuffer.known=known!=0;
 CvTrimOperation(s,CV_TRIM_FRAMEBUFFER_WRITE,known,framebuffer);if(!s->valid)s->framebuffer.revoked++;
}
int CvTrimLearn(CvRenderTrim *s,const CvExecutableIdentity *e,const CvTexturePreview *t,uint64_t now){
 if(!s||s->unsafe||!s->epoch||!e||!t||!now||e->identity.pending_delete||!e->identity.context_generation||!e->identity.program_generation||!e->identity.link_generation||!e->identity.share_group||!e->identity.program||t->schema!=1||t->reason||t->unit||t->program!=e->identity.program||t->bytes!=4096||t->preview_width!=32||t->preview_height!=32||t->base_width!=32||t->base_height!=32||t->level||t->width!=32||t->height!=32||t->format!=GL_RGBA8||t->blend_source!=GL_SRC_ALPHA||t->blend_destination!=GL_ONE||!t->texture||!digest_is(e->vertex,vertex)||!digest_is(e->fragment,fragment)||!digest_is(t->digest,texture_hash))return 0;
 s->executable=*e;s->texture=t->texture;s->learned_epoch=s->epoch;s->captured=now;s->valid=1;return 1;
}
int CvTrimMatch(CvRenderTrim *s,const CvExecutableIdentity *e,uint32_t texture,uint64_t now,uint64_t deadline){
 if(!s||!deadline||now>=deadline||deadline-now>15000)return 0;s->considered++;
 if(!s->valid||s->unsafe||s->epoch!=s->learned_epoch||!e||e->identity.pending_delete||now<s->captured||now-s->captured>60000||texture!=s->texture||memcmp(e,&s->executable,sizeof(*e)))return 0;s->matched++;return 1;
}
