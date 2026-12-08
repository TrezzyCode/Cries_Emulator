#ifndef CRIES_RIG_CAMERA_H
#define CRIES_RIG_CAMERA_H
/* Pure projection conversion for a +Z-forward, negative-export-X CS rig.
   original_vp is the unmodified qualified host VP; active_vp already contains
   Cries FOV/axis/hand changes. The returned projection retains its clip X/Y/W
   relation up to a positive scale; depth uses this PRIVATE rig near/far range.
   No GL queries, camera writes, admission, action detection or game integration. */
int CvRigCameraProjection(const float original_vp[16],const float active_vp[16],
 float near_plane,float far_plane,float projection[16]);
#endif
