#ifndef CRIES_RIG_CAMERA_H
#define CRIES_RIG_CAMERA_H
/* Pure projection conversion for a +Z-forward, negative-export-X CS rig.
   original_vp is the unmodified qualified host VP; active_vp already contains
   Cries FOV/axis/hand changes. The returned projection retains its clip X/Y/W
   relation up to a positive scale; depth uses this PRIVATE rig near/far range.
   No GL queries, camera writes, admission, action detection or game integration. */
int CvRigCameraProjection(const float original_vp[16],const float active_vp[16],
 float near_plane,float far_plane,float projection[16]);
/* Failure classifier for CvRigCameraProjection, mirroring its checks in order.
   Returns 0 when the projection would succeed, otherwise 24 packed bits:
   [23:20] failing stage (1 args,2 original unbounded,3 active unbounded,4 w-row
   degenerate,5 axis degenerate,6 non-orthogonal basis,7 determinant,8 perspective
   row/scale,9 non-finite result), [19] original==active, [18] original all zero,
   [17] active all zero, [16] original w-row x/y non-zero, [15:12] orthogonality
   exponent (-log10 of worst error, clamped 0..15; 0 if not reached), [11:8] relative
   difference exponent between the two matrices (15 = identical), [7:4] angle in
   degrees between their view axes (15 = 15 or more), [3:0] stage-8 perspective
   residual exponent after projecting active through the original's frame, plus one
   (0 = not reached or scale invalid). Diagnostic only.
   The producer publishes it as 0xAC000000|bits; top-byte low nibble 12 is outside
   the digest-chunk index range (0..10) so the two encodings never collide. */
unsigned CvRigCameraProjectionDiagnose(const float original_vp[16],const float active_vp[16],
 float near_plane,float far_plane);
/* Matrix dump word for the refusal diagnostic: one bfloat16 element of the
   observed, active or scene matrix per call. index 0..15 original, 16..31 active,
   32..47 scene (wraps). Layout: 0xAB000000 | index<<18 | bfloat16<<2. Top-byte low
   nibble 11 is outside the digest-chunk index range, so no collision. */
unsigned CvRigCameraDumpWord(const float original_vp[16],const float active_vp[16],const float scene_vp[16],unsigned index);
#endif
