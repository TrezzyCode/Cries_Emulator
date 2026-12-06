#ifndef CV_SESSION_SNAPSHOT_H
#define CV_SESSION_SNAPSHOT_H
#include "session_contract.h"
#include "viewmodel.h"
typedef struct {uint32_t flags,present;uint64_t lease,revision;CvSettings settings;} CvSessionSnapshot;
/* In-progress seqlock writes cannot revoke a committed value. Never renew
   its lease. Stable disable/stop/invalid values immediately replace it. */
static inline int CvSessionSnapshotSelect(int stable,const CvSessionSnapshot *read,CvSessionSnapshot *cache,uint64_t now,CvSessionSnapshot *out){
 if(!cache||!out)return 0;if(stable){if(!read)return 0;*cache=*read;cache->present=1;}
 if(!cache->present||!CvSessionLeaseValid(cache->flags,cache->lease,cache->revision,now))return 0;
 *out=*cache;return 1;
}
#endif
