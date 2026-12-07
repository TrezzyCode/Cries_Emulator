#ifndef CV_POSE_SAMPLE_H
#define CV_POSE_SAMPLE_H
#include "mesh_capture.h"
#define CV_POSE_POINTS 8u
typedef struct {
 uint32_t valid,reason,vao,ebo;CvMeshAttribute position;
 uint32_t index_type;int32_t first;uint64_t offset;
 float object_to_world[16];uint32_t indices[CV_POSE_POINTS];float points[CV_POSE_POINTS][3];
 uint32_t samples,reserved[3];
} CvPoseSample;
typedef struct {
 CvMeshGl mesh;PFNGLGETPROGRAMIVPROC program_i;PFNGLGETACTIVEUNIFORMPROC active_uniform;
 PFNGLGETUNIFORMLOCATIONPROC uniform_location;PFNGLGETUNIFORMFVPROC uniform_f;
} CvPoseGl;
/* Explicit developer capture only. Eight submitted index/position samples,
   verified twice, no texture contents, mutations, allocations or error reads.
   Not an immutable mesh ID, original rest mesh, skeleton or action label. */
int CvPoseRead(const CvPoseGl*,const CvMeshRequest*,CvPoseSample*);
#endif
