#ifndef CV_RENDER_TRIM_H
#define CV_RENDER_TRIM_H
#include "observer.h"
#include "render_texture.h"
enum {CV_TRIM_MUTATION=1,CV_TRIM_FRAMEBUFFER_WRITE=2,CV_TRIM_UNSAFE=4,CV_TRIM_FRAMEBUFFER_INVALIDATE=8,CV_TRIM_COPY_2D=16,CV_TRIM_PARAMETER_2D=32,CV_TRIM_FRAMEBUFFER_BIND=64,CV_TRIM_UPLOAD_2D=128};
typedef struct {uint64_t checked,unrelated,revoked,group;uint32_t destination,known;} CvTrimCopyInfo;
typedef struct {uint64_t checked,revoked,group;uint32_t framebuffer,known;} CvTrimFramebufferInfo;
enum {CV_TRIM_FBO_UNKNOWN=0,CV_TRIM_FBO_INDEPENDENT=1,CV_TRIM_FBO_SELECTED=2};
enum {CV_TRIM_FBO_DEFAULT=1,CV_TRIM_FBO_OTHER_ATTACHMENTS=2,CV_TRIM_FBO_SELECTED_ATTACHMENT=3,CV_TRIM_FBO_UNAVAILABLE=4,CV_TRIM_FBO_INCOMPLETE=5,CV_TRIM_FBO_BAD_ATTACHMENT=6,CV_TRIM_FBO_CONTEXT=7,CV_TRIM_FBO_EXPIRED=8,CV_TRIM_FBO_REENTRY=9,CV_TRIM_FBO_BINDING=10,CV_TRIM_FBO_CAPACITY=11};
typedef struct {uint32_t result,framebuffer,framebuffer_known,attachments,reason,cache_hit,queried;uint64_t group;} CvTrimFramebufferProof;
typedef struct {uint64_t queries,cache_hits,independent,selected,unknown;uint32_t attachments,reason;} CvTrimAttachmentInfo;
typedef struct {uint64_t context_handle,context_generation,context_group,epoch,captured,subject_group;uint32_t subject_texture,framebuffer;} CvTrimWriteKey;
typedef struct {CvTrimWriteKey key;CvTrimFramebufferProof proof;unsigned valid;} CvTrimWriteEntry;
typedef struct {CvTrimWriteEntry entries[32];} CvTrimWriteCache;
typedef struct {
 uint64_t epoch,learned_epoch,captured,considered,matched,zeroed,invalidated;
 unsigned valid,unsafe;CvExecutableIdentity executable;uint32_t texture;CvTrimCopyInfo copy,parameters;CvTrimFramebufferInfo framebuffer;CvTrimAttachmentInfo attachment;CvTrimCopyInfo upload;
} CvRenderTrim;
void CvTrimReset(CvRenderTrim *state);
unsigned CvTrimClassify(const char *name);
void CvTrimOperation(CvRenderTrim *state,unsigned operation,int framebuffer_known,uint32_t framebuffer);
void CvTrimCopy2D(CvRenderTrim *state,int known,uint64_t share_group,uint32_t destination);
void CvTrimParameter2D(CvRenderTrim *state,int known,uint64_t share_group,uint32_t destination);
void CvTrimUpload2D(CvRenderTrim *state,int known,uint64_t share_group,uint32_t destination);
void CvTrimFramebufferWrite(CvRenderTrim *state,int known,uint64_t share_group,uint32_t framebuffer);
void CvTrimFramebufferQualified(CvRenderTrim *state,const CvTrimFramebufferProof *proof);
void CvTrimWriteCacheReset(CvTrimWriteCache *cache);
int CvTrimWriteCacheGet(const CvTrimWriteCache *cache,const CvTrimWriteKey *key,CvTrimFramebufferProof *proof);
int CvTrimWriteCachePut(CvTrimWriteCache *cache,const CvTrimWriteKey *key,const CvTrimFramebufferProof *proof);
int CvTrimLearn(CvRenderTrim *state,const CvExecutableIdentity *executable,const CvTexturePreview *texture,uint64_t now);
int CvTrimMatch(CvRenderTrim *state,const CvExecutableIdentity *executable,uint32_t texture,uint64_t now,uint64_t deadline);
#endif
