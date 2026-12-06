#ifndef CRIES_BINDING_CACHE_H
#define CRIES_BINDING_CACHE_H
#include <stdint.h>
#if defined(_WIN32) && defined(CRIES_CACHE_BUILD)
#define CB_API __declspec(dllexport)
#elif defined(_WIN32) && !defined(CRIES_CACHE_STATIC)
#define CB_API __declspec(dllimport)
#else
#define CB_API
#endif
#ifdef __cplusplus
extern "C" {
#endif

typedef struct CbCache CbCache;
enum { CB_OFF=0, CB_SHADOW=1, CB_VERIFIED=2 };
enum { CB_OTHER_COMMAND=0, CB_BIND_COMMAND=1 };
enum { CB_FORWARDED=0, CB_SKIPPED=1, CB_INVALID_API=-1 };
enum { CB_COPY_WRITE_BUFFER=0x8f37, CB_BIND_QUERY_SUPPORTED=1 };

/* Identity comes from an adapter, never from an unqualified log thread ID.
   Generations must change on destruction/reuse; unknown identity means zeros. */
typedef struct {
    uint64_t context, context_generation, share_group, share_generation;
    uint64_t driver_generation;
    uint32_t capabilities;
} CbContext;
typedef void (*CbForward)(void *user, uint32_t target, uint32_t buffer);
/* Does not consume glGetError. Returns false when capability/context is unknown. */
typedef int (*CbQuery)(void *user, const CbContext *expected, uint32_t *actual_binding);
typedef struct {
    uint64_t binds, forwarded, skipped, candidates, verified_matches;
    uint64_t query_failures, mismatches, invalidations, misuse;
} CbStats;

/* An external renderer lock MUST serialize every operation on a cache,
   including all dispatch, sharing, invalidation and callback activity.
   Every command in every sharing context must pass Begin/End, even commands
   unrelated to buffers. Calls outside an eligible dispatch always forward. */
CB_API CbCache *CriesCacheCreate(void);
CB_API void CriesCacheDestroy(CbCache *cache);
CB_API int CriesCacheSetMode(CbCache *cache, uint32_t mode);
CB_API uint64_t CriesCacheBegin(CbCache *cache, CbContext context,
                               uint64_t owner, uint32_t command);
CB_API void CriesCacheEnd(CbCache *cache, uint64_t token, uint64_t owner);
CB_API void CriesCacheInvalidate(CbCache *cache);
CB_API int CriesCacheBind(CbCache *cache, uint64_t owner,
                         uint32_t target, uint32_t buffer,
                         CbForward forward, CbQuery query, void *user);
CB_API CbStats CriesCacheGetStats(const CbCache *cache);
#ifdef __cplusplus
}
#endif
#endif
