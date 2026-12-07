#ifndef CRIES_LOCAL_MATERIAL_H
#define CRIES_LOCAL_MATERIAL_H
#include "draw_apply.h"
#include <GL/glext.h>
/* One draw-scoped binding transaction, NOT a classifier or game permission.
   Caller owns exact context/share-group/resource generations, accepted material
   identity, non-reentrant serialized GL scope and the private texture lifetime. */
typedef struct {
 HGLRC(WINAPI *current)(void);
 void(APIENTRY *integer)(GLenum,GLint*);
 PFNGLGETINTEGERI_VPROC indexed;
 PFNGLBINDTEXTUREUNITPROC bind_unit;
 GLboolean(APIENTRY *is_texture)(GLuint);
} CvLocalMaterialGl;
typedef struct {
 uint64_t context,group,context_generation,program_generation,link_generation,resource_generation;
 uint32_t program,unit,original,replacement,max_units,qualified;
 /* Must revalidate lease/identity/lifetime/serialization, not just a texture ID.
    Stages: 0 before snapshot, 1 after binding, 2 after dispatch,
    3 BEFORE restore (original resource lifetime, independent of enable/expiry),
    4 after restore. Never approve stage3 for a deleted/reused/unknown object. */
 int (*validate)(void *owner,unsigned stage);
 void *owner;
} CvLocalMaterialRequest;
enum {CV_LOCAL_ARGUMENT=1,CV_LOCAL_UNQUALIFIED=2,CV_LOCAL_CONTEXT=4,CV_LOCAL_SNAPSHOT=8,CV_LOCAL_BIND=16,CV_LOCAL_RESTORE=32,CV_LOCAL_IDENTITY=64,CV_LOCAL_REENTRY=128};
typedef struct {uint32_t applied,restored,drawn,faulted,reason;} CvLocalMaterialReport;
/* Original draw once on untouched/recoverable paths. A failed restore or lost
   context never triggers another draw or a setter on an unverified context.
   Normal-return contract only; fatal driver/SEH termination is not recovered.
   No uploads, allocations, files, glGetError, program or sampler changes. */
int CvLocalMaterialDraw(const CvLocalMaterialRequest *request,const CvLocalMaterialGl *gl,CvDrawDispatch dispatch,void *argument,CvLocalMaterialReport *report);

typedef struct {
 CvLocalMaterialGl binding;
 PFNGLCREATETEXTURESPROC create;
 PFNGLTEXTURESTORAGE2DPROC storage;
 PFNGLTEXTURESUBIMAGE2DPROC upload;
 PFNGLTEXTUREPARAMETERIPROC parameter;
 PFNGLGETTEXTURELEVELPARAMETERIVPROC level;
 void(APIENTRY *delete_textures)(GLsizei,const GLuint*);
 PFNGLGETTEXTUREIMAGEPROC image;
} CvLocalTextureGl;
typedef struct {uint64_t context,group,generation;uint32_t texture,live;} CvLocalTexture;
/* Fixed self-authored 4x4 RGBA checker for owned fixtures and an explicitly
   armed short-lived live preview. Cold path only; no external asset loader.
   Refuses nondefault unpack/PBO state; no active-unit/binding/pixelstore edits.
   live=1 ready, live=2 pending cleanup after a failed creation. A failed
   creation can retain a nonzero ownership record; never use it for drawing.
   A successful creation is not authorization to use it on any game draw. */
int CvLocalTextureCreate(const CvLocalTextureGl *gl,uint64_t context,uint64_t group,uint64_t generation,CvLocalTexture *out);
/* Cold immutable RGBA8 upload from an already validated owned CPU snapshot.
   <=512 per side and <=1MiB, exact tight rows; own-texture byte readback checks
   the upload once. No file/image decoder or per-draw readback here. */
int CvLocalTextureCreatePixels(const CvLocalTextureGl *gl,uint64_t context,uint64_t group,uint64_t generation,uint32_t width,uint32_t height,const unsigned char *rgba,size_t bytes,CvLocalTexture *out);
/* Caller supplies verified same-share-group context and a quiescent owner. */
int CvLocalTextureDestroy(const CvLocalTextureGl *gl,uint64_t context,uint64_t group,uint64_t generation,CvLocalTexture *texture);
#endif
