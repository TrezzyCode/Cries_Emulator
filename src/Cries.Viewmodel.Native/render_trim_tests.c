#include <stdio.h>
#include <string.h>
#include "render_trim.h"
static unsigned passed;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}passed++;}while(0)
static void unhex(const char *s,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned n;sscanf(s+i*2,"%2x",&n);out[i]=(unsigned char)n;}}
int main(void){
 CvRenderTrim s;CvTrimReset(&s);CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,99,0};
 unhex("0d199ef494362cc6ef76da8bc42d0006a895fa9ac40b96d60f98ffacf55f642a",e.vertex);unhex("f8417f2039c991ab331ea0f0a6ecae0a08b06238874c1e56049ddef2bf38096d",e.fragment);
 CvTexturePreview t={0};t.schema=1;t.texture=7;t.program=99;t.base_width=t.base_height=t.width=t.height=t.preview_width=t.preview_height=32;t.bytes=4096;t.format=GL_RGBA8;t.blend_source=GL_SRC_ALPHA;t.blend_destination=GL_ONE;unhex("0f6840455c3668866a376c8ea0da42587400f04b77924855b3d88de05fd04bd9",t.digest);
 CHECK(!CvTrimMatch(&s,&e,7,1000,0));CHECK(!CvTrimMatch(&s,&e,7,1000,2000));CHECK(CvTrimLearn(&s,&e,&t,1000));CHECK(CvTrimMatch(&s,&e,7,1001,2000));
 CHECK(!CvTrimMatch(&s,&e,8,1001,2000));CHECK(!CvTrimMatch(&s,&e,7,2000,2000));CHECK(!CvTrimMatch(&s,&e,7,1000,17000));CHECK(!CvTrimMatch(&s,&e,7,999,2000));CHECK(!CvTrimMatch(&s,&e,7,61001,62000));
 CvExecutableIdentity other=e;other.identity.link_generation++;CHECK(!CvTrimMatch(&s,&other,7,1001,2000));other=e;other.identity.program_generation++;CHECK(!CvTrimMatch(&s,&other,7,1001,2000));other=e;other.identity.context_generation++;CHECK(!CvTrimMatch(&s,&other,7,1001,2000));other=e;other.identity.pending_delete=1;CHECK(!CvTrimMatch(&s,&other,7,1001,2000));
 const char *bindings[]={"glBindTexture","glBindTextures","glBindTextureUnit","glActiveTexture","glUniform4fv","glGetTextureImage","glGetTextureHandleARB"};
 for(unsigned i=0;i<sizeof(bindings)/sizeof(bindings[0]);i++)CHECK(CvTrimClassify(bindings[i])==0);
 const char *mutations[]={"glDeleteTextures","glGenTextures","glTexImage2D","glCompressedTexSubImage2D","glTextureSubImage2D","glCopyImageSubData","glGenerateMipmap","glNamedFramebufferTexture","glInvalidateNamedFramebufferData","glInvalidateNamedFramebufferSubData","glClearNamedFramebufferfv","glClearNamedFramebufferiv","glClearNamedFramebufferuiv","glClearNamedFramebufferfi","glBlitNamedFramebuffer","glBindFramebufferOES"};
 for(unsigned i=0;i<sizeof(mutations)/sizeof(mutations[0]);i++){CHECK(CvTrimLearn(&s,&e,&t,1000));unsigned op=CvTrimClassify(mutations[i]);CHECK(op&CV_TRIM_MUTATION);CvTrimOperation(&s,op,1,0);CHECK(!CvTrimMatch(&s,&e,7,1001,2000));}
 const char *discards[]={"glInvalidateFramebuffer","glInvalidateSubFramebuffer"};
 for(unsigned i=0;i<2;i++){
  unsigned op=CvTrimClassify(discards[i]);CHECK(op==CV_TRIM_FRAMEBUFFER_INVALIDATE);
  CHECK(CvTrimLearn(&s,&e,&t,1000));uint64_t epoch=s.epoch;CvTrimOperation(&s,op,1,0);
  CHECK(s.epoch==epoch&&CvTrimMatch(&s,&e,7,1001,2000));
  CvTrimOperation(&s,op,1,6);CHECK(!CvTrimMatch(&s,&e,7,1001,2000));
  CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,op,0,0);CHECK(!CvTrimMatch(&s,&e,7,1001,2000));
 }
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,CvTrimClassify("glDrawElements"),1,0);CHECK(CvTrimMatch(&s,&e,7,1001,2000));CvTrimOperation(&s,CvTrimClassify("glClear"),1,0);CHECK(CvTrimMatch(&s,&e,7,1001,2000));CvTrimOperation(&s,CvTrimClassify("glDrawArrays"),1,6);CHECK(!CvTrimMatch(&s,&e,7,1001,2000));
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,CvTrimClassify("glClear"),0,0);CHECK(!CvTrimMatch(&s,&e,7,1001,2000));
 CHECK(CvTrimClassify("glCopyTexSubImage2D")==CV_TRIM_COPY_2D);
 CHECK(CvTrimLearn(&s,&e,&t,1000));uint64_t copy_epoch=s.epoch;CvTrimCopy2D(&s,1,e.identity.share_group,8);CHECK(CvTrimMatch(&s,&e,7,1001,2000)&&s.epoch==copy_epoch&&s.copy.checked==1&&s.copy.unrelated==1&&s.copy.revoked==0&&s.copy.destination==8&&s.copy.known==1);
 CvTrimCopy2D(&s,1,e.identity.share_group,7);CHECK(!s.valid&&s.copy.checked==2&&s.copy.revoked==1);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimCopy2D(&s,1,e.identity.share_group+1,8);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimCopy2D(&s,0,e.identity.share_group,8);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimCopy2D(&s,1,e.identity.share_group,0);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimCopy2D(&s,1,0,8);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,CV_TRIM_COPY_2D,1,0);CHECK(!s.valid); /* Missing typed destination must revoke. */
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimCopy2D(&s,1,e.identity.share_group,8);CvTrimOperation(&s,CvTrimClassify("glDeleteTextures"),1,0);CHECK(!CvTrimMatch(&s,&e,7,1001,2000)); /* Unrelated copy never defeats delete/reuse. */
 const char *parameter_names[]={"glTexParameterf","glTexParameterfv","glTexParameteri","glTexParameteriv"};
 for(unsigned i=0;i<4;i++){
  CHECK(CvTrimClassify(parameter_names[i])==CV_TRIM_PARAMETER_2D);CHECK(CvTrimLearn(&s,&e,&t,1000));uint64_t epoch=s.epoch;CvTrimParameter2D(&s,1,e.identity.share_group,8);CHECK(s.epoch==epoch&&CvTrimMatch(&s,&e,7,1001,2000));
  CvTrimParameter2D(&s,1,e.identity.share_group,7);CHECK(!s.valid);
  CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimParameter2D(&s,0,e.identity.share_group,8);CHECK(!s.valid);
  CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimParameter2D(&s,1,e.identity.share_group+1,8);CHECK(!s.valid);
 }
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimParameter2D(&s,1,e.identity.share_group,0);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimParameter2D(&s,1,0,8);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,CV_TRIM_PARAMETER_2D,1,0);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));s.parameters=(CvTrimCopyInfo){0};uint64_t retained_epoch=s.epoch;for(unsigned i=0;i<10000;i++)CvTrimParameter2D(&s,1,e.identity.share_group,8);CHECK(s.valid&&s.epoch==retained_epoch&&s.parameters.checked==10000&&s.parameters.unrelated==10000&&s.parameters.revoked==0&&s.parameters.known==1&&s.parameters.group==e.identity.share_group&&s.parameters.destination==8);CvTrimOperation(&s,CvTrimClassify("glDeleteTextures"),1,0);CHECK(!s.valid); /* Long unrelated sequence never defeats delete/reuse. */
 CHECK((CvTrimClassify("glTextureParameteriv")&CV_TRIM_MUTATION)!=0); /* Unreviewed DSA family still revokes. */
 CHECK(CvTrimClassify("glTexSubImage2D")==CV_TRIM_UPLOAD_2D);CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimUpload2D(&s,1,e.identity.share_group,8);CHECK(s.valid&&s.upload.checked==1&&s.upload.unrelated==1&&s.upload.revoked==0&&s.upload.destination==8);CvTrimUpload2D(&s,1,e.identity.share_group,7);CHECK(!s.valid&&s.upload.revoked==1);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimUpload2D(&s,0,e.identity.share_group,8);CHECK(!s.valid);CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimUpload2D(&s,1,e.identity.share_group+1,8);CHECK(!s.valid);CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimUpload2D(&s,1,0,8);CHECK(!s.valid);CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimUpload2D(&s,1,e.identity.share_group,0);CHECK(!s.valid);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimOperation(&s,CV_TRIM_UPLOAD_2D,1,0);CHECK(!s.valid); /* Missing typed destination is not a texture binding. */
 CHECK(CvTrimLearn(&s,&e,&t,1000));s.upload=(CvTrimCopyInfo){0};uint64_t upload_epoch=s.epoch;for(unsigned i=0;i<10000;i++)CvTrimUpload2D(&s,1,e.identity.share_group,8);CHECK(s.valid&&s.epoch==upload_epoch&&s.upload.checked==10000&&s.upload.unrelated==10000&&!s.upload.revoked);CvTrimOperation(&s,CvTrimClassify("glDeleteTextures"),1,0);CHECK(!s.valid);
 CHECK(CvTrimClassify("glCompressedTexSubImage2D")==CV_TRIM_MUTATION&&CvTrimClassify("glTextureSubImage2D")==CV_TRIM_MUTATION); /* No unreviewed upload family exemption. */
 CHECK(CvTrimLearn(&s,&e,&t,1000));s.framebuffer=(CvTrimFramebufferInfo){0};CvTrimFramebufferWrite(&s,1,e.identity.share_group,0);CHECK(s.valid&&s.framebuffer.checked==1&&s.framebuffer.revoked==0&&s.framebuffer.known==1&&s.framebuffer.framebuffer==0);CvTrimFramebufferWrite(&s,1,e.identity.share_group,19);CHECK(!s.valid&&s.framebuffer.revoked==1&&s.framebuffer.framebuffer==19);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimFramebufferWrite(&s,0,0,0);CHECK(!s.valid&&s.framebuffer.known==0);
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimFramebufferWrite(&s,1,e.identity.share_group+1,19);CHECK(!s.valid); /* Other-group offscreen writes are still conservative. */
 CvTrimFramebufferProof proof={0};proof.result=CV_TRIM_FBO_INDEPENDENT;proof.framebuffer_known=1;proof.framebuffer=19;proof.group=e.identity.share_group;proof.queried=1;proof.attachments=2;proof.reason=CV_TRIM_FBO_OTHER_ATTACHMENTS;
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimFramebufferQualified(&s,&proof);CHECK(s.valid&&s.attachment.independent>0);proof.result=CV_TRIM_FBO_SELECTED;CvTrimFramebufferQualified(&s,&proof);CHECK(!s.valid&&s.attachment.selected==1);
 CHECK(CvTrimLearn(&s,&e,&t,1000));proof.result=CV_TRIM_FBO_UNKNOWN;proof.framebuffer=0;CvTrimFramebufferQualified(&s,&proof);CHECK(!s.valid); /* Even known0 cannot override failed scope proof. */
 CHECK(CvTrimLearn(&s,&e,&t,1000));proof.result=CV_TRIM_FBO_INDEPENDENT;proof.framebuffer=19;proof.group++;CvTrimFramebufferQualified(&s,&proof);CHECK(!s.valid);proof.group=e.identity.share_group;
 CHECK(CvTrimLearn(&s,&e,&t,1000));proof.framebuffer_known=0;CvTrimFramebufferQualified(&s,&proof);CHECK(!s.valid);proof.framebuffer_known=1;
 CHECK(CvTrimLearn(&s,&e,&t,1000));CvTrimFramebufferQualified(&s,NULL);CHECK(!s.valid);
 const char *fbo_mutations[]={"glDeleteFramebuffers","glDeleteFramebuffersEXT","glFramebufferRenderbuffer","glNamedFramebufferRenderbuffer","glFramebufferTextureLayer","glNamedFramebufferTexture"};for(unsigned i=0;i<6;i++){CHECK(CvTrimLearn(&s,&e,&t,1000));CHECK(CvTrimClassify(fbo_mutations[i])==CV_TRIM_MUTATION);CvTrimOperation(&s,CvTrimClassify(fbo_mutations[i]),1,0);CHECK(!s.valid);}
 CvTrimWriteCache cache;CvTrimWriteCacheReset(&cache);CvTrimWriteKey key={11,12,4,1,1000,4,7,19};proof.result=CV_TRIM_FBO_INDEPENDENT;proof.framebuffer=19;proof.group=4;CvTrimFramebufferProof cached={0};
 CHECK(!CvTrimWriteCacheGet(&cache,&key,&cached));CHECK(CvTrimWriteCachePut(&cache,&key,&proof));CHECK(CvTrimWriteCacheGet(&cache,&key,&cached)&&cached.cache_hit==1&&cached.queried==0&&cached.result==CV_TRIM_FBO_INDEPENDENT);
 for(unsigned field=0;field<8;field++){CvTrimWriteKey other_key=key;switch(field){case 0:other_key.context_handle++;break;case 1:other_key.context_generation++;break;case 2:other_key.context_group++;break;case 3:other_key.epoch++;break;case 4:other_key.captured++;break;case 5:other_key.subject_group++;break;case 6:other_key.subject_texture++;break;default:other_key.framebuffer++;break;}CHECK(!CvTrimWriteCacheGet(&cache,&other_key,&cached));}
 CvTrimWriteCacheReset(&cache);for(unsigned i=0;i<32;i++){CvTrimWriteKey distinct=key;distinct.context_handle+=i;CHECK(CvTrimWriteCachePut(&cache,&distinct,&proof));}CvTrimWriteKey excess=key;excess.context_handle+=32;CHECK(!CvTrimWriteCachePut(&cache,&excess,&proof));excess.epoch++;CHECK(CvTrimWriteCachePut(&cache,&excess,&proof));CvTrimWriteCacheReset(&cache);CHECK(!CvTrimWriteCacheGet(&cache,&excess,&cached));
 const char *binds[]={"glBindFramebuffer","glBindFramebufferEXT"};for(unsigned i=0;i<2;i++){CHECK(CvTrimClassify(binds[i])==CV_TRIM_FRAMEBUFFER_BIND);CHECK(CvTrimLearn(&s,&e,&t,1000));uint64_t epoch=s.epoch;CHECK(CvTrimWriteCachePut(&cache,&key,&proof));CvTrimWriteCacheReset(&cache);CvTrimOperation(&s,CvTrimClassify(binds[i]),0,0);CHECK(s.valid&&s.epoch==epoch&&!CvTrimWriteCacheGet(&cache,&key,&cached));proof.result=CV_TRIM_FBO_UNKNOWN;CvTrimFramebufferQualified(&s,&proof);CHECK(!s.valid);proof.result=CV_TRIM_FBO_INDEPENDENT;}
 proof.result=CV_TRIM_FBO_SELECTED;CHECK(!CvTrimWriteCachePut(&cache,&key,&proof));proof.result=CV_TRIM_FBO_INDEPENDENT;proof.group++;CHECK(!CvTrimWriteCachePut(&cache,&key,&proof));proof.group--;proof.framebuffer++;CHECK(!CvTrimWriteCachePut(&cache,&key,&proof));
 const char *unsafe[]={"glBindImageTexture","glDispatchCompute","glBeginTransformFeedback","glBeginConditionalRender","glCallList","glBegin","glNewList","glUniformHandleui64ARB","wglDXLockObjectsNV","glTexStorageMem2DEXT","glEGLImageTargetTexture2DOES","glTextureView","glTextureViewEXT","glTextureViewOES","wglBindTexImageARB","wglReleaseTexImageARB"};
 for(unsigned i=0;i<sizeof(unsafe)/sizeof(unsafe[0]);i++){CvTrimReset(&s);CHECK(CvTrimLearn(&s,&e,&t,1000));unsigned op=CvTrimClassify(unsafe[i]);CHECK(op&CV_TRIM_UNSAFE);CvTrimOperation(&s,op,1,0);CHECK(!CvTrimLearn(&s,&e,&t,1002)&&!CvTrimMatch(&s,&e,7,1003,2000));}
 for(unsigned i=0;i<sizeof(unsafe)/sizeof(unsafe[0]);i++){CvTrimReset(&s);CvTrimOperation(&s,CvTrimClassify(unsafe[i]),0,0);CHECK(!CvTrimLearn(&s,&e,&t,1000));} /* Aliases created BEFORE capture remain unsafe. */
 CvTrimReset(&s);t.digest[0]^=1;CHECK(!CvTrimLearn(&s,&e,&t,1000));t.digest[0]^=1;t.level=1;CHECK(!CvTrimLearn(&s,&e,&t,1000));t.level=0;t.program++;CHECK(!CvTrimLearn(&s,&e,&t,1000));t.program--;t.blend_destination=GL_ONE_MINUS_SRC_ALPHA;CHECK(!CvTrimLearn(&s,&e,&t,1000));
 printf("{\"passed\":%u,\"scope\":\"Owned temporary single-material selection, source/link/object reuse, texture mutation and unsafe-path revocation; no game acceptance\"}\n",passed);return 0;
}
