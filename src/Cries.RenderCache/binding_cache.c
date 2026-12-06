#include "binding_cache.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    CbContext context;
    uint64_t serial, owner;
    uint32_t buffer, valid;
} CbLast;
typedef struct {
    CbContext context;
    uint64_t token, owner, mutation;
    uint32_t depth, eligible, tainted, binds, buffer;
} CbActive;
struct CbCache {
    uint64_t serial, mutation;
    uint32_t mode;
    CbLast last;
    CbActive active;
    CbStats stats;
};

static int known(CbContext c) {
    return c.context && c.context_generation && c.share_group &&
        c.share_generation && c.driver_generation &&
        (c.capabilities & CB_BIND_QUERY_SUPPORTED);
}
static int same(CbContext a, CbContext b) {
    return a.context==b.context && a.context_generation==b.context_generation &&
        a.share_group==b.share_group && a.share_generation==b.share_generation &&
        a.driver_generation==b.driver_generation && a.capabilities==b.capabilities;
}
CB_API CbCache *CriesCacheCreate(void) { return calloc(1, sizeof(CbCache)); }
CB_API void CriesCacheDestroy(CbCache *s) { free(s); }
CB_API void CriesCacheInvalidate(CbCache *s) {
    if (!s) return;
    s->mutation++;
    s->last.valid=0;
    if (s->active.depth) s->active.tainted=1;
    s->stats.invalidations++;
}
CB_API int CriesCacheSetMode(CbCache *s, uint32_t mode) {
    if (!s || mode>CB_VERIFIED) return 0;
    if (s->mode!=mode) { CriesCacheInvalidate(s); s->mode=mode; }
    return 1;
}
CB_API uint64_t CriesCacheBegin(CbCache *s, CbContext context,
                               uint64_t owner, uint32_t command) {
    if (!s) return 0;
    if (s->active.depth) {
        CriesCacheInvalidate(s);
        s->active.depth++;
        s->stats.misuse++;
        return 0;
    }
    if (++s->serial==0) { s->serial=1; CriesCacheInvalidate(s); }
    s->active=(CbActive){0};
    s->active.context=context;
    s->active.token=s->serial;
    s->active.owner=owner;
    s->active.mutation=s->mutation;
    s->active.depth=1;
    s->active.eligible=command==CB_BIND_COMMAND && owner && known(context) && s->mode!=CB_OFF;
    return s->serial;
}
CB_API void CriesCacheEnd(CbCache *s, uint64_t token, uint64_t owner) {
    if (!s) return;
    if (s->active.depth>1 && token==0) { s->active.depth--; return; }
    if (s->active.depth!=1 || s->active.token!=token || s->active.owner!=owner) {
        CriesCacheInvalidate(s);
        s->active=(CbActive){0};
        s->stats.misuse++;
        return;
    }
    CbActive a=s->active;
    s->last.valid=a.eligible && !a.tainted && a.binds==1 && a.buffer &&
        a.mutation==s->mutation;
    if (s->last.valid) {
        s->last.context=a.context;
        s->last.serial=a.token;
        s->last.owner=a.owner;
        s->last.buffer=a.buffer;
    }
    s->active=(CbActive){0};
}
CB_API int CriesCacheBind(CbCache *s, uint64_t owner,
                         uint32_t target, uint32_t buffer,
                         CbForward forward, CbQuery query, void *user) {
    if (!forward) return CB_INVALID_API;
    if (!s) { forward(user,target,buffer); return CB_FORWARDED; }
    s->stats.binds++;
    CbActive *a=&s->active;
    int eligible=a->depth==1 && a->owner==owner && a->eligible &&
        !a->tainted && a->binds==0 && target==CB_COPY_WRITE_BUFFER && buffer;
    if (a->depth) {
        a->binds++;
        a->buffer=buffer;
        if (!eligible) a->tainted=1;
    }
    CbLast last=s->last;
    s->last.valid=0;
    if (eligible && last.valid && last.owner==owner && last.buffer==buffer &&
        last.serial!=UINT64_MAX && last.serial+1==a->token && same(last.context,a->context)) {
        s->stats.candidates++;
        uint64_t mutation=s->mutation, token=a->token;
        uint32_t actual=0;
        int result=query && query(user,&a->context,&actual);
        /* Callbacks can reenter or invalidate. Never skip using an old decision. */
        int stable=s->mutation==mutation && s->active.depth==1 &&
            s->active.token==token && !s->active.tainted && s->active.owner==owner;
        if (!result) s->stats.query_failures++;
        else if (actual!=buffer) s->stats.mismatches++;
        else if (stable) {
            s->stats.verified_matches++;
            if (s->mode==CB_VERIFIED) { s->stats.skipped++; return CB_SKIPPED; }
        }
    }
    s->stats.forwarded++;
    forward(user,target,buffer);
    return CB_FORWARDED;
}
CB_API CbStats CriesCacheGetStats(const CbCache *s) {
    CbStats zero={0};
    return s ? s->stats : zero;
}
