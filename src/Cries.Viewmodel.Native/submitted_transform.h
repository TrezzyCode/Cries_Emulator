#ifndef CRIES_SUBMITTED_TRANSFORM_H
#define CRIES_SUBMITTED_TRANSFORM_H
#include <stdint.h>

/* Isolated diagnostic prototype: no GL API, allocation, input, game state,
   transform admission or animation output. Caller must serialize complete
   observed lifecycle/write events. Not linked into the product runtime. */
typedef struct {
 uint64_t context_generation,share_group,program_generation,link_generation;
 uint32_t program;
} CvSubmittedKey;
typedef struct {
 CvSubmittedKey key;
 uint64_t sequence,clock,deadline,last_submit;
 unsigned bound,bad,interface_known,location_mask,columns,other_count;
 int locations[4],other_locations[32];
 float matrix[16];
} CvSubmittedTransform;
typedef struct {CvSubmittedKey key;uint64_t sequence,last_submit;float matrix[16];} CvSubmittedSnapshot;

int CvSubmittedBind(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now);
/* Metadata can be retained while the diagnostic value lease is OFF. A fresh
   <=12.5s lease clears values and never extends an active lease implicitly. */
int CvSubmittedBegin(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now,uint64_t deadline);
void CvSubmittedEnd(CvSubmittedTransform *c);
/* Link/binary/delete/context/history loss revokes metadata as well as values.
   Rebinding requires the caller to establish a fresh valid executable owner. */
void CvSubmittedInvalidate(CvSubmittedTransform *c);
/* Only a caller-proven shared PROGRAM object may retain interface metadata
   across contexts. Values are always discarded, with the same lease deadline.
   This does not create sharing or validate the caller's event coverage. */
int CvSubmittedRecontext(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now);
void CvSubmittedInterface(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,const char *name,unsigned type,int size);
void CvSubmittedLocation(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,const char *name,int location);
/* Original API arguments only. Disabled/expired/unrelated/invalid count paths
   never dereference values. Unknown aliases/direct-program writes must call
   Unknown only for value writes in the SAME verified linked executable. Other
   lifecycle/coverage loss requires Invalidate. No driver success is inferred. */
void CvSubmittedUniform4(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,int location,int count,const float *values);
void CvSubmittedUnknown(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now);
int CvSubmittedRead(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now,CvSubmittedSnapshot *out);
#endif
