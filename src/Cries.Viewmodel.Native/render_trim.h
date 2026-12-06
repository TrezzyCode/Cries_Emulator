#ifndef CV_RENDER_TRIM_H
#define CV_RENDER_TRIM_H
#include "observer.h"
#include "render_texture.h"
enum {CV_TRIM_MUTATION=1,CV_TRIM_FRAMEBUFFER_WRITE=2,CV_TRIM_UNSAFE=4,CV_TRIM_FRAMEBUFFER_INVALIDATE=8,CV_TRIM_COPY_2D=16,CV_TRIM_PARAMETER_2D=32};
typedef struct {uint64_t checked,unrelated,revoked,group;uint32_t destination,known;} CvTrimCopyInfo;
typedef struct {uint64_t checked,revoked,group;uint32_t framebuffer,known;} CvTrimFramebufferInfo;
typedef struct {
 uint64_t epoch,learned_epoch,captured,considered,matched,zeroed,invalidated;
 unsigned valid,unsafe;CvExecutableIdentity executable;uint32_t texture;CvTrimCopyInfo copy,parameters;CvTrimFramebufferInfo framebuffer;
} CvRenderTrim;
void CvTrimReset(CvRenderTrim *state);
unsigned CvTrimClassify(const char *name);
void CvTrimOperation(CvRenderTrim *state,unsigned operation,int framebuffer_known,uint32_t framebuffer);
void CvTrimCopy2D(CvRenderTrim *state,int known,uint64_t share_group,uint32_t destination);
void CvTrimParameter2D(CvRenderTrim *state,int known,uint64_t share_group,uint32_t destination);
void CvTrimFramebufferWrite(CvRenderTrim *state,int known,uint64_t share_group,uint32_t framebuffer);
int CvTrimLearn(CvRenderTrim *state,const CvExecutableIdentity *executable,const CvTexturePreview *texture,uint64_t now);
int CvTrimMatch(CvRenderTrim *state,const CvExecutableIdentity *executable,uint32_t texture,uint64_t now,uint64_t deadline);
#endif
