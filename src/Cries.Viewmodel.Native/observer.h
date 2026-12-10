#ifndef CRIES_VM_OBSERVER_H
#define CRIES_VM_OBSERVER_H
#include "viewmodel.h"
#include <stddef.h>
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
#include "submitted_transform.h"
#endif

/* A bounded serialized event consumer, NOT a GL hook or a game-state detector.
   Feed successful/observed driver operations from a complete producer. The
   producer must serialize calls into this object (including shared contexts).
   Loss/unsupported mutations must call CvObserverLoss. Default catalog is empty,
   gameplay is unknown, and no transforms are allowed. */
typedef struct CvObserver CvObserver;
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
/* Diagnostic event-route experiment only. No action labels, draw permissions,
   matrix readback, input or render mutations. An explicit <=12.5s lease is
   required; Read addresses only the caller thread's current reviewed program. */
CV_API int CvObserverSubmittedBegin(CvObserver *o,uint64_t now,uint64_t deadline);
CV_API void CvObserverSubmittedEnd(CvObserver *o);
CV_API int CvObserverSubmittedRead(CvObserver *o,uint64_t thread,uint64_t now,CvSubmittedSnapshot *out);
#endif
enum {CV_ROLE_BASE_MASK=255u,CV_ROLE_ALLOW_DEPTH_MASKED=256u,CV_ROLE_ALLOW_DEPTH_LESS=512u,CV_ROLE_ALLOW_DEPTH_ONLY=1024u,CV_ROLE_PASS_CAPS=1792u};
typedef struct {
 unsigned char vertex[32],fragment[32];
 const char *matrix_name;
 uint32_t role;
 /* Explicit reviewed policy. Game capture fingerprints remain diagnostic-only.
    Owned fixture entries may be accepted ONLY for that synthetic fixture. */
 uint32_t transform_accepted;
} CvObservedCatalog;
enum { CV_MODE_UNKNOWN=0,CV_MODE_GAMEPLAY=1,CV_MODE_ADS=2,CV_MODE_MENU=3 };
enum { CV_STATE_FRAMEBUFFER=1,CV_STATE_VIEWPORT,CV_STATE_DEPTH_TEST,
 CV_STATE_DEPTH_FUNCTION,CV_STATE_DEPTH_WRITE,CV_STATE_COLOR_WRITE,
 CV_STATE_SCISSOR_TEST,CV_STATE_CLEAR_DEPTH,CV_STATE_SCISSOR_BOX };
enum { CV_GL_VERTEX=0x8b31,CV_GL_FRAGMENT=0x8b30,CV_GL_FLOAT_VEC4=0x8b52,
 CV_GL_LEQUAL=0x203,CV_GL_DEPTH_BUFFER_BIT=0x100 };

CV_API CvObserver *CvObserverCreate(const CvObservedCatalog *catalog,size_t count);
CV_API void CvObserverDestroy(CvObserver *o);
CV_API int CvObserverHash(const void *bytes,size_t length,unsigned char digest[32]);
CV_API void CvObserverLoss(CvObserver *o);
/* Observable sticky health; caller serialization remains required. */
CV_API int CvObserverHealthy(const CvObserver *o);
/* Sticky first failure detail, diagnostic only; never clears failed history. */
CV_API unsigned CvObserverLossReason(const CvObserver *o);
/* Last cached reset refusal low nibble: 1 prefix/known state, 2 identity/scopes,
   3 observed/raw state mismatch, 4 no calibration hit; zero means accepted.
   Prefix failure: bit4 no scene, bits5..14 missing known-state bitmask,
   bits16..19 last generic scene refusal, bits20..31 its program (low12 bits).
   Diagnostic only; never supplies permission. */
CV_API unsigned CvObserverResetFailure(const CvObserver *o);
CV_API uint64_t CvObserverCameraRecoveries(const CvObserver *o);
CV_API unsigned CvObserverSceneRefusal(CvObserver *o,uint64_t thread);
/* Snapshot existing post-reset state only. No tick, GL call or permission.
   facts flags are DIAGNOSTIC blocker bits: executable1/interface2/columns4/
   unknown state8/FBO16/depth-test32/depth-write64/function128/scissor256/
   viewport512/color1024/scene-camera2048/effect-camera4096/center8192.
   metrics: focal ratioX/Y, center distance squared, reserved. */
CV_API int CvObserverEffectDiagnostic(CvObserver *o,uint64_t thread,CvFacts *facts,double metrics[4]);
CV_API const char *CvObserverLossName(const CvObserver *o);
/* Diagnostic observed group only; may be stale after history loss. */
CV_API uint64_t CvObserverContextGroup(const CvObserver *o,uint64_t context);
typedef struct {uint64_t handle,generation,share_group;} CvContextIdentity;
/* Current owned context only, including program0; no tick, state or admission. */
CV_API int CvObserverCurrentContext(CvObserver *o,uint64_t thread,CvContextIdentity *output,size_t bytes);
typedef struct {
 uint64_t share_group,context_generation,program_generation,link_generation;
 uint32_t program,pending_delete;
} CvProgramIdentity;
/* Observed identity only; no role, coverage or admission. handle=0 selects the
   context's observed active program. Refuses lost history/unknown objects. */
CV_API int CvObserverProgramIdentity(CvObserver *o,uint64_t thread,uint32_t handle,CvProgramIdentity *output,size_t bytes);
typedef struct {CvProgramIdentity identity;unsigned char vertex[32],fragment[32];} CvExecutableIdentity;
/* Snapshotted compiled sources of the successful link, independent of later
   source edits, shader compilation, detach or delete. Unknown stages/binary or
   failed relinks refuse. Does NOT classify a weapon or accept a transform. */
CV_API int CvObserverExecutableIdentity(CvObserver *o,uint64_t thread,uint32_t handle,CvExecutableIdentity *output,size_t bytes);
/* Diagnostic current catalog role only. Does not attest exclusive geometry,
   gameplay, coverage or acceptance; caller serialization remains mandatory. */
CV_API unsigned CvObserverCurrentRole(CvObserver *o,uint64_t thread);
/* Read-only diagnostic snapshot, including unmatched linked programs. Never
   ticks, changes a phase, assigns a role or grants planner permission. */
typedef struct {CvExecutableIdentity executable;CvFacts facts;uint32_t flags,raw_known;int depth_test,depth_function,depth_write,color[4],scissor;} CvProgramDiagnostic;
CV_API int CvObserverDiagnosticProgram(CvObserver *o,uint64_t thread,CvProgramDiagnostic *out,size_t bytes);
/* Snapshot the prospective observe_draw early failure, without consuming a draw.
   code: 0 early checks ready (NOT eligibility), 1 lost/sequence overflow,
   2 no context, 3 no program, 4 not catalog-confirmed, 5 bad interface,
   6 incomplete matrix. No tick, phase/clear mutation, GL read or permission.
   Identity is observed metadata; unconfirmed programs may have real generations.
   Returns 1 for a valid output buffer, including a failure code for NULL/lost o. */
typedef struct {
 CvExecutableIdentity executable;
 uint32_t code,matrix_mask,location_mask,interface_known,confirmed;
 int32_t link_status;
 uint32_t linked_sources,interface_bad;
} CvCandidateDiagnostic;
CV_API int CvObserverCandidateDiagnostic(CvObserver *o,uint64_t thread,CvCandidateDiagnostic *out,size_t bytes);
/* Fresh observed contexts have default draw target0 even without an explicit
   bind. Diagnostic only; does not populate FOV/reset known-state flags. */
CV_API int CvObserverFramebuffer(CvObserver *o,uint64_t thread,uint32_t *framebuffer);
/* Replace diagnostic source annotations under the owning producer gate.
   All entries remain unaccepted; recomputes linked-source matches, invalidates
   old frame prefixes, never supplies role/mode/state permission by itself. */
CV_API int CvObserverReplaceCatalog(CvObserver *o,const CvObservedCatalog *entries,size_t count);
/* Current linked standard MatrixVP capture state: -1 unsupported/bad, 0 missing
   reflection/columns, 1 complete. Raw getter observations can fill gaps without
   pretending the renderer issued extra setters or guessing numeric locations. */
CV_API int CvObserverMatrixState(CvObserver *o,uint64_t thread);
CV_API int CvObserveMatrixReadback(CvObserver *o,uint64_t thread,const CvExecutableIdentity *executable,const int locations[4],const float matrix[16]);
CV_API void CvContextCreate(CvObserver *o,uint64_t handle,uint64_t share);
/* Record only the actual successful legacy WGL factory event; no game grants. */
CV_API void CvContextLegacyCreation(CvObserver *o,uint64_t handle);
CV_API int CvObserverLegacyContext(CvObserver *o,uint64_t thread,uint64_t generation);
/* Feed the actual successful/failed wglShareLists result. Empty-group merges only. */
CV_API void CvContextShare(CvObserver *o,uint64_t first,uint64_t second,int success);
CV_API void CvContextDelete(CvObserver *o,uint64_t handle,int success);
CV_API void CvMakeCurrent(CvObserver *o,uint64_t thread,uint64_t handle,int success);
CV_API void CvFrameBoundary(CvObserver *o,uint64_t thread);
CV_API void CvPresentation(CvObserver *o,uint64_t thread,unsigned mode);
CV_API void CvShaderCreate(CvObserver *o,uint64_t thread,uint32_t shader,unsigned kind);
CV_API void CvShaderSource(CvObserver *o,uint64_t thread,uint32_t shader,const void *bytes,size_t length);
CV_API void CvShaderCompile(CvObserver *o,uint64_t thread,uint32_t shader);
CV_API void CvShaderCompileResult(CvObserver *o,uint64_t thread,uint32_t shader,int success);
CV_API void CvShaderDelete(CvObserver *o,uint64_t thread,uint32_t shader);
CV_API void CvProgramCreate(CvObserver *o,uint64_t thread,uint32_t program);
CV_API void CvProgramAttach(CvObserver *o,uint64_t thread,uint32_t program,uint32_t shader,int attach);
CV_API void CvProgramLink(CvObserver *o,uint64_t thread,uint32_t program);
CV_API void CvProgramLinkResult(CvObserver *o,uint64_t thread,uint32_t program,int success);
CV_API void CvProgramInvalidate(CvObserver *o,uint64_t thread,uint32_t program);
CV_API void CvProgramDelete(CvObserver *o,uint64_t thread,uint32_t program);
CV_API void CvProgramUse(CvObserver *o,uint64_t thread,uint32_t program);
/* CvProgramUse consumes the ACTUAL post-call current program, not merely the
   requested glUseProgram argument. A failed bind keeps the old executable. */
CV_API void CvMatrixInterface(CvObserver *o,uint64_t thread,uint32_t program,const char *name,unsigned type,int size);
CV_API void CvUniformLocation(CvObserver *o,uint64_t thread,uint32_t program,const char *name,int location);
CV_API void CvUniform4(CvObserver *o,uint64_t thread,int location,int count,const float *values);
/* property values are raw observed GL state, not caller-supplied verification bits.
   VIEWPORT/COLOR_WRITE use all four ints; CLEAR_DEPTH uses the double argument. */
CV_API void CvObserveState(CvObserver *o,uint64_t thread,unsigned property,int a,int b,int c,int d,double scalar);
CV_API void CvClear(CvObserver *o,uint64_t thread,unsigned mask);
/* Diagnostic coverage proof: immediate post-clear, complete viewport depth
   readback, initialized to NaN BEFORE the driver read, every returned sample 1.
   Caller must supply actual raw depth data with no transfer scaling. This slow
   proof is for owned fixtures/diagnostics; no game readback is installed. Clear
   parameters alone do not prove ownership, depth presence or complete coverage. */
CV_API void CvDepthReadback(CvObserver *o,uint64_t thread,int x,int y,int width,int height,const float *depth,size_t count);
/* Diagnostic post-DRAW proof, instead of pretending the game's reset draw is
   glClear. Feed this IN PLACE OF its generic draw event, immediately after the
   original draw. Caller must read the actual current DRAW target/viewport with
   neutral pixel transfer, no intervening work and full valid data; a different
   read FBO or synthetic all-one array is NOT evidence. Full readback is too
   expensive for release and is not installed by the producer. No identity or
   gameplay permission is inferred here. */
CV_API void CvDepthResetDrawReadback(CvObserver *o,uint64_t thread,int x,int y,int width,int height,const float *depth,size_t count);
struct CvResetCache;struct CvResetPacket;struct CvResetScope;
/* Same reset evidence after original draw, using a FRESH complete packet and
   its actual current-context calibration. Owner retains read scopes throughout
   packet -> original draw -> this event, no intervening mutation/conditional.
   Does not grant game mode, role identity or shared-host API completeness. */
CV_API int CvDepthResetCachedDraw(CvObserver *o,uint64_t thread,struct CvResetCache *cache,const struct CvResetPacket *packet,const struct CvResetScope *scope);
/* Records a perspective scene reference for an independently linked program
   with a reflected standard MatrixVP vec4[4]. This never makes it a weapon or
   sets any eligibility flags. Invoke IN PLACE OF unknown-program generic draw,
   before its actual dispatch. Unknown/late/malformed input clears phase. A
   fully reflected identical VP or finite nonsingular affine draw can retain an
   existing world reference before reset only, even with depth writes masked;
   it never supplies a scene or reset itself. After reset, only a fully observed
   same-center perspective draw with depth writes off can retain the prefix;
   it stays unmodified. Depth-writing draws can retain only the normal foreground
   projection+center+rotation with every other state guard satisfied. They stay
   unmodified/unadmitted too; world projection and orthographic HUD still end it. */
CV_API int CvObserveSceneReference(CvObserver *o,uint64_t thread);
/* Consumes one prospective draw and produces diagnostic facts before that draw.
   It never reads future HUD and does not upload, skip or dispatch any GL draw. */
CV_API int CvObserveDraw(CvObserver *o,uint64_t thread,const CvSettings *settings,float output[16],CvResult *result,CvFacts *facts);
/* Diagnostic prefix facts only, never returns an adjusted matrix or grants
   admission/mode/exclusivity. Retains a structurally valid candidate phase when
   only policy/mode/exclusive permission is absent; invalid camera/state clears it. */
CV_API int CvObserveCandidateFacts(CvObserver *o,uint64_t thread,CvFacts *facts,CvResult *diagnostic);
#endif
