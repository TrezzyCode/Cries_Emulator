#ifndef CRIES_RESET_PACKET_H
#define CRIES_RESET_PACKET_H
#include "observer.h"
#include <stddef.h>
enum {
 CR_PROGRAM,CR_VBO,CR_EBO,CR_VAO,CR_VX,CR_VY,CR_VW,CR_VH,
 CR_SCISSOR,CR_SX,CR_SY,CR_SW,CR_SH,CR_DEPTH_TEST,CR_DEPTH_FUNC,CR_DEPTH_WRITE,CR_DEPTH_BITS,
 CR_STENCIL,CR_STENCIL_FRONT,CR_STENCIL_BACK,CR_COLOR_R,CR_COLOR_G,CR_COLOR_B,CR_COLOR_A,
 CR_CULL,CR_POLYGON_FRONT,CR_POLYGON_BACK,CR_DISCARD,CR_DEPTH_CLAMP,CR_DEPTH_BOUNDS,
 CR_ALPHA_TEST,CR_STIPPLE,CR_RESTART,CR_FIXED_RESTART,CR_SAMPLE_BUFFERS,CR_ALPHA_COVERAGE,
 CR_SAMPLE_COVERAGE,CR_SAMPLE_MASK,CR_SAMPLE_SHADING,CR_POLYGON_OFFSET,CR_CLIP_MASK,
 CR_CLIP_ORIGIN,CR_CLIP_DEPTH,CR_DRAW_FBO,CR_READ_FBO,CR_ATTRIBUTE,CR_ATTRIBUTE_ENABLED,
 CR_ATTRIBUTE_SIZE,CR_ATTRIBUTE_TYPE,CR_ATTRIBUTE_NORMALIZED,CR_ATTRIBUTE_INTEGER,
 CR_ATTRIBUTE_DIVISOR,CR_STRIDE,CR_RELATIVE_OFFSET,CR_BINDING,CR_VERTEX_MAPPED,CR_INDEX_MAPPED,
 CR_CONDITIONAL_INACTIVE,CR_MODE,CR_COUNT,CR_TYPE,CR_PROFILE,CR_MAJOR,CR_MINOR,CR_STATE_COUNT
};
enum {CR_CONTEXT,CR_CONTEXT_GENERATION,CR_GROUP,CR_PROGRAM_GENERATION,CR_LINK_GENERATION,CR_INDEX_OFFSET,CR_POSITION_OFFSET,CR_DRAWABLE,CR_BINDING_GENERATION,CR_ID_COUNT};
typedef struct CvResetPacket {
 uint32_t abi,bytes;uint64_t id[CR_ID_COUNT];unsigned char vertex[32],fragment[32];
 int32_t state[CR_STATE_COUNT];float matrices[34],positions[12];uint16_t indices[6];uint32_t reserved;
} CvResetPacket;
enum {CR_BAD_ARGUMENT=1,CR_BAD_SOURCE=2,CR_BAD_RASTER=4,CR_BAD_GEOMETRY=8,CR_BAD_MATRIX=16};
/* Exact reviewed RESET shader semantics, not a weapon allowlist. Shader match
   alone NEVER grants coverage: fresh geometry/state and a current-context GPU
   calibration for that EXACT packet are additionally required. */
CV_API int CvResetPacketEligible(const CvResetPacket *packet,uint32_t *reason);
CV_API int CvResetSourceSupported(const CvExecutableIdentity *executable);
typedef struct CvResetCache CvResetCache;
enum {CR_CACHE_CAPACITY=128,CR_CACHE_REPLACEMENT_MS=1000};
typedef struct {uint32_t capacity,active,blocked,reserved;uint64_t evictions,throttled;} CvResetCacheStats;
CV_API CvResetCache *CvResetCacheCreate(void);
CV_API void CvResetCacheDestroy(CvResetCache *cache);
/* Owner must retain complete program AND geometry read scopes across fresh
   packet read, original reset draw, and calibration/hit consumption. Must track
   conditional rendering inactive. These APIs don't prove upstream API routing.
   Learn uses ACTUAL immediate raw full-viewport post-draw depth, exactly like
   CvDepthResetDrawReadback; never load offline/file status as calibration.
   At most128 validated coverage proofs. Fresh packet eligibility is mandatory
   on EVERY lookup; only buffer/VAO names and disabled scissor/stencil settings
   are omitted from the proof key. Actual read scopes and bytes stay required.
   Full capacity replaces the least recently used
   proof only after a fresh successful calibration, at most once per second.
   Hit requires fresh complete packet, not just program ID or a source hash.
   Cache is in-memory only and never grants gameplay/identity/application flags. */
CV_API int CvResetCacheLearn(CvResetCache *cache,const CvResetPacket *packet,const float *depth,size_t count);
CV_API int CvResetCacheHit(CvResetCache *cache,const CvResetPacket *fresh_packet);
/* Check before any diagnostic full readback. Refuses learned/blocked/throttled
   entries. Failed calibration blocks that context until its actual retirement,
   preventing repeated full-frame retry loops or reuse of contradicted proofs. */
CV_API int CvResetCacheCanLearn(CvResetCache *cache,const CvResetPacket *packet);
CV_API unsigned CvResetCacheRetireContext(CvResetCache *cache,uint64_t context,uint64_t generation);
/* Obsolete binding proofs cannot be reused after a genuine DC reassociation.
   This removes those proofs without clearing a contradicted-context block. */
CV_API unsigned CvResetCacheRetireBinding(CvResetCache *cache,uint64_t context,uint64_t generation,uint64_t keep_binding);
CV_API int CvResetCacheGetStats(CvResetCache *cache,CvResetCacheStats *stats,size_t bytes);
#endif
