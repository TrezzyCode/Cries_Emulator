#ifndef CRIES_KNIFE_MOUNT_H
#define CRIES_KNIFE_MOUNT_H
/* Column-major GL matrices. world_from_grip is the current original knife's
   ObjectToWorld; grip_from_resource is explicitly calibrated resource data.
   The already-adjusted host VP is copied unchanged, avoiding a second FOV,
   hand mirror or axis-offset application. Pure math, no live draw admission. */
int CvKnifeMountBuild(const float host_vp[16],const float world_from_grip[16],
 const float grip_from_resource[16],float palette[16],float projection[16]);
#endif
