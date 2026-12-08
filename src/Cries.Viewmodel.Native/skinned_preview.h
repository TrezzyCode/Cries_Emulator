#ifndef CV_SKINNED_PREVIEW_H
#define CV_SKINNED_PREVIEW_H
/* ISOLATED DIAGNOSTIC ONLY. No producer/controller hook integration or game
   admission. Caller owns a dedicated context and its framebuffer/raster state.
   Initialize/upload once; upload only the small palette for each posed draw. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#define CV_SKIN_BONES 128u
#define CV_SKIN_VERTICES 65536u
#define CV_SKIN_INDICES 196608u
typedef struct {float position[3],normal[3],weights[4];uint32_t joints[4];} CvSkinVertex;
typedef void *(*CvSkinResolve)(const char*);
typedef struct CvSkinPreview CvSkinPreview;
int CvSkinMeshValid(const CvSkinVertex*,uint32_t,const uint32_t*,uint32_t,uint32_t);
int CvSkinPoseValid(const float*,uint32_t,const float projection[16]);
CvSkinPreview *CvSkinPreviewCreate(CvSkinResolve,const CvSkinVertex*,uint32_t,const uint32_t*,uint32_t,uint32_t);
/* Changes only this diagnostic's uniforms/buffer and temporarily program, VAO,
   UBO binding7/range and generic UBO binding. Restores those bindings exactly.
   Does NOT hide original geometry, clear depth, change FBO or alter raster state.
   No GPU readback or glGetError in these routines. */
/* Checked callers must treat drawn && !restored as a state fault. It is not
   safe to issue an original-render fallback after that partial transaction. */
typedef struct {int drawn,restored;} CvSkinDrawReport;
int CvSkinPreviewDrawChecked(CvSkinPreview*,const float*,const float projection[16],const float color[3],CvSkinDrawReport*);
int CvSkinPreviewDraw(CvSkinPreview*,const float*,const float projection[16],const float color[3]);
uint32_t CvSkinPreviewBones(const CvSkinPreview*);
int CvSkinPreviewDestroy(CvSkinPreview*);
#endif
