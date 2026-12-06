#ifndef CRIES_DRAW_CENSUS_H
#define CRIES_DRAW_CENSUS_H
#include <stdint.h>
/* Diagnostic aggregation only. Caller owns serialization and clock; this
   component never calls GL, allocates, writes files, or authorizes a draw. */
enum {CV_CENSUS_CAPACITY=128,CV_CENSUS_PROBES=8};
enum {CV_CENSUS_IDLE=0,CV_CENSUS_ACTIVE=1,CV_CENSUS_EXPIRED=2,CV_CENSUS_CANCELLED=3,CV_CENSUS_CLOCK=4};
typedef struct {
 uint64_t group,context_generation,program_generation,link_generation;
 uint32_t program,mode,indexed,role;
} CvCensusKey;
typedef struct {
 CvCensusKey key;unsigned char vertex[32],fragment[32];
 uint64_t draws,submitted,nonpositive;uint32_t used,reserved;
} CvCensusEntry;
typedef struct {
 uint64_t deadline,started,last,ended,total,unattributed,overflow,saturated;
 uint32_t status,entries;CvCensusEntry table[CV_CENSUS_CAPACITY];
} CvDrawCensus;
/* Fresh request <=15s; the same deadline never rearms completed accounting. */
int CvCensusArm(CvDrawCensus *state,uint64_t now,uint64_t deadline);
void CvCensusPoll(CvDrawCensus *state,uint64_t now);
void CvCensusCancel(CvDrawCensus *state,uint64_t now);
int CvCensusRecord(CvDrawCensus *state,uint64_t now,const CvCensusKey *key,const unsigned char vertex[32],const unsigned char fragment[32],int32_t count);
#endif
