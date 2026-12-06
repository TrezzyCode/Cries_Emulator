#ifndef CRIES_VIEWMODEL_H
#define CRIES_VIEWMODEL_H
#include <stdint.h>
#if defined(CRIES_VM_BUILD)
#define CV_API __declspec(dllexport)
#else
#define CV_API __declspec(dllimport)
#endif

enum { CV_WEAPON=1, CV_ARMS=2, CV_WORLD=3, CV_HUD=4 };
enum {
 CV_IDENTITY=1u, CV_FULL_DEPTH_RESET=2u, CV_EXCLUSIVE_UNIFORM=4u,
 CV_GAMEPLAY=8u, CV_DRAW_STATE=16u, CV_CONTEXT=32u, CV_VEC4_ARRAY=64u,
 /* An explicitly reviewed source's color-only pass. This grants none of the
    required identity/camera/reset/state/scope flags and never changes GL state. */
 CV_COLOR_ONLY_PASS=128u,
 CV_LESS_DEPTH_TEST=256u,
 /* Reviewed alpha-cutout depth prepass: original RGBA writes all OFF, depth ON. */
 CV_DEPTH_ONLY_PASS=512u,
 CV_REQUIRED_FLAGS=127u
};
enum {
 CV_DISABLED=1u, CV_BAD_SETTINGS=2u, CV_BAD_IDENTITY=4u, CV_BAD_ROLE=8u,
 CV_BAD_STATE=16u, CV_BAD_ORDER=32u, CV_BAD_CAMERA=64u,
 CV_NO_EXCLUSIVE_ACCESS=128u, CV_NO_COVERAGE=256u, CV_NOT_GAMEPLAY=512u,
 CV_BAD_INTERFACE=1024u, CV_NEUTRAL=2048u, CV_BAD_ARGUMENT=4096u
};
typedef struct {
 /* Bit0 enabled, bit1 mirror first-person X. Valid words:0,1,3. ABI stays20. */
 uint32_t enabled;
 /* Signed NDC translation [-1,1]; UI units /100. Existing values unchanged. */
 float offset_x,offset_y;
 /* 0 preserves the source projection. Other values are explicit vertical degrees.
    Bounds below are research bounds, not accepted game-wide clipping limits. */
 float target_vertical_degrees;
 /* Normalized Z [-1,1]; UI relative units multiply by10. Camera-space shift
    is ten verified near-plane distances times this value. Positive approaches. */
 float offset_z;
} CvSettings;
typedef struct {
 uint64_t context_generation,program_generation,link_generation;
 uint64_t scene_sequence,reset_sequence,draw_sequence;
 uint32_t role,verified_flags;
 int32_t scene_framebuffer,current_framebuffer;
 int32_t scene_viewport[4],current_viewport[4];
 float scene_vp[16],candidate_vp[16];
} CvFacts;
typedef struct {
 uint32_t adjusted,reason;
 double original_vertical_degrees,focal_scale;
} CvResult;

CV_API uint32_t CriesViewmodelAbiVersion(void);
/* Shared perspective analysis; outputs focal X/Y and camera center only on success. */
CV_API int CriesViewmodelInspectCamera(const float matrix[16],double focal[2],double center[3]);
typedef struct {double ratio_x,ratio_y,center_distance_squared,basis_difference;} CvCameraRelation;
/* Pure normal foreground-camera relation; grants no source, coverage or mode.
   0 normal; 4/5 invalid scene/candidate,6 center,7 focal,8 rotation. */
CV_API unsigned CriesViewmodelForegroundRelation(const float scene[16],const float candidate[16],CvCameraRelation *metrics);
/* Pure calculation only: no GL queries, writes, hooks, files or allocations.
   Caller must provide independently validated facts and handle state restoration.
   This research DLL is not an identity verifier or an installed draw interceptor. */
CV_API int CriesViewmodelPlan(const CvFacts *facts,const CvSettings *settings,float output[16],CvResult *result);
#endif
