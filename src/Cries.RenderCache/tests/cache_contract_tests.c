#if !defined(CRIES_CACHE_STATIC) && !defined(CRIES_TEST_SHARED)
#define CRIES_CACHE_STATIC
#endif
#include "../binding_cache.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned passed;
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#define PASS(name) do { passed++; printf("PASS %s\n",name); } while(0)
typedef struct { CbCache *cache; unsigned actual, forwards, queries, error; int fail, mutate_query, mutate_forward, reenter; } Driver;
static CbContext key={10,1,20,1,1,CB_BIND_QUERY_SUPPORTED};
static void forward(void *u, uint32_t target, uint32_t buffer) {
    Driver *d=u; d->forwards++; if(target==CB_COPY_WRITE_BUFFER) d->actual=buffer;
    if(d->mutate_forward) CriesCacheInvalidate(d->cache);
}
static int query(void *u, const CbContext *expected, uint32_t *actual) {
    Driver *d=u; d->queries++; CHECK(expected->context!=0);
    if(d->mutate_query) CriesCacheInvalidate(d->cache);
    if(d->reenter) {
        uint64_t token=CriesCacheBegin(d->cache,key,7,CB_OTHER_COMMAND);
        CriesCacheEnd(d->cache,token,7);
    }
    *actual=d->actual;
    return !d->fail;
}
static void fresh(Driver *d, unsigned mode) {
    *d=(Driver){0}; d->cache=CriesCacheCreate(); CHECK(d->cache);
    CHECK(CriesCacheSetMode(d->cache,mode));
}
static int bind_as(Driver *d, CbContext k, uint64_t owner, unsigned target, unsigned buffer) {
    uint64_t token=CriesCacheBegin(d->cache,k,owner,CB_BIND_COMMAND);
    int result=CriesCacheBind(d->cache,owner,target,buffer,forward,query,d);
    CriesCacheEnd(d->cache,token,owner); return result;
}
static int bind(Driver *d, unsigned buffer) { return bind_as(d,key,7,CB_COPY_WRITE_BUFFER,buffer); }
static void finish(Driver *d,const char *name) { CriesCacheDestroy(d->cache); PASS(name); }
int main(void) {
    Driver d; CbContext k; uint64_t t,n;
    d=(Driver){.cache=CriesCacheCreate()}; CHECK(d.cache);bind(&d,9);bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"default off");
    fresh(&d,CB_VERIFIED);CHECK(bind(&d,9)==CB_FORWARDED);CHECK(bind(&d,9)==CB_SKIPPED);CHECK(d.forwards==1&&d.queries==1);finish(&d,"verified adjacent duplicate");
    fresh(&d,CB_VERIFIED);bind(&d,9);bind(&d,10);CHECK(d.forwards==2&&d.queries==0);finish(&d,"different buffer");
    fresh(&d,CB_VERIFIED);bind_as(&d,key,7,0x8892,9);bind_as(&d,key,7,0x8892,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"other targets always forward");
    fresh(&d,CB_VERIFIED);bind(&d,0);bind(&d,0);CHECK(d.forwards==2&&d.queries==0);finish(&d,"zero binding always forwards");
    fresh(&d,CB_VERIFIED);bind(&d,9);t=CriesCacheBegin(d.cache,key,7,CB_OTHER_COMMAND);CriesCacheEnd(d.cache,t,7);bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"intervening command breaks adjacency");
    fresh(&d,CB_VERIFIED);bind(&d,9);k=key;k.context++;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"context switch");
    fresh(&d,CB_VERIFIED);bind(&d,9);k=key;k.context_generation++;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"context address reuse");
    fresh(&d,CB_VERIFIED);bind(&d,9);k=key;k.share_generation++;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"shared resource generation");
    fresh(&d,CB_VERIFIED);bind(&d,9);k=key;k.driver_generation++;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"driver replacement");
    fresh(&d,CB_VERIFIED);bind(&d,9);CriesCacheInvalidate(d.cache);d.actual=0;bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"delete and name reuse invalidation");
    fresh(&d,CB_VERIFIED);bind(&d,9);d.actual=0;CHECK(bind(&d,9)==CB_FORWARDED);CHECK(CriesCacheGetStats(d.cache).mismatches==1);finish(&d,"driver state mismatch");
    fresh(&d,CB_VERIFIED);bind(&d,9);d.fail=1;CHECK(bind(&d,9)==CB_FORWARDED);CHECK(CriesCacheGetStats(d.cache).query_failures==1);finish(&d,"unavailable state query");
    fresh(&d,CB_VERIFIED);d.error=0x500;bind(&d,9);bind(&d,9);CHECK(d.error==0x500);finish(&d,"no error draining");
    fresh(&d,CB_VERIFIED);k=key;k.context=0;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"unknown context");
    fresh(&d,CB_VERIFIED);k=key;k.capabilities=0;bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);bind_as(&d,k,7,CB_COPY_WRITE_BUFFER,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"unsupported query capability");
    fresh(&d,CB_VERIFIED);bind(&d,9);CriesCacheBind(d.cache,7,CB_COPY_WRITE_BUFFER,9,forward,query,&d);CHECK(d.forwards==2&&d.queries==0);finish(&d,"outside dispatch");
    fresh(&d,CB_VERIFIED);bind(&d,9);t=CriesCacheBegin(d.cache,key,7,CB_BIND_COMMAND);CriesCacheBind(d.cache,8,CB_COPY_WRITE_BUFFER,9,forward,query,&d);CriesCacheEnd(d.cache,t,7);CHECK(d.forwards==2&&d.queries==0);finish(&d,"foreign owner");
    fresh(&d,CB_VERIFIED);bind(&d,9);t=CriesCacheBegin(d.cache,key,7,CB_BIND_COMMAND);n=CriesCacheBegin(d.cache,key,7,CB_OTHER_COMMAND);CriesCacheBind(d.cache,7,CB_COPY_WRITE_BUFFER,9,forward,query,&d);CriesCacheEnd(d.cache,n,7);CriesCacheEnd(d.cache,t,7);CHECK(d.forwards==2&&d.queries==0);finish(&d,"nested dispatch forwards");
    fresh(&d,CB_SHADOW);bind(&d,9);CHECK(bind(&d,9)==CB_FORWARDED);CHECK(d.forwards==2&&CriesCacheGetStats(d.cache).verified_matches==1);finish(&d,"shadow never skips");
    fresh(&d,CB_VERIFIED);bind(&d,9);d.mutate_query=1;CHECK(bind(&d,9)==CB_FORWARDED);CHECK(CriesCacheGetStats(d.cache).skipped==0);finish(&d,"query invalidation prevents stale skip");
    fresh(&d,CB_VERIFIED);d.mutate_forward=1;bind(&d,9);bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"forward invalidation prevents repopulation");
    fresh(&d,CB_VERIFIED);bind(&d,9);CriesCacheSetMode(d.cache,CB_SHADOW);bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"mode change invalidates");
    fresh(&d,CB_VERIFIED);bind(&d,9);t=CriesCacheBegin(d.cache,key,7,CB_BIND_COMMAND);CriesCacheEnd(d.cache,t+1,7);bind(&d,9);CHECK(d.forwards==2&&d.queries==0);finish(&d,"bad token fails open");
    d=(Driver){0};CHECK(CriesCacheBind(NULL,7,CB_COPY_WRITE_BUFFER,9,forward,query,&d)==CB_FORWARDED);CHECK(d.forwards==1);PASS("null cache forwards");
    CHECK(CriesCacheBind(NULL,7,CB_COPY_WRITE_BUFFER,9,NULL,query,&d)==CB_INVALID_API);PASS("missing driver explicit error");
    fresh(&d,CB_VERIFIED);bind(&d,9);d.reenter=1;CHECK(bind(&d,9)==CB_FORWARDED);CHECK(CriesCacheGetStats(d.cache).skipped==0);finish(&d,"query reentry prevents skip");
    fresh(&d,CB_VERIFIED);CHECK(!CriesCacheSetMode(d.cache,99));bind(&d,9);bind(&d,9);CHECK(d.forwards==1);finish(&d,"invalid mode rejected");
    printf("RESULT %u passed\n",passed);
    return 0;
}
