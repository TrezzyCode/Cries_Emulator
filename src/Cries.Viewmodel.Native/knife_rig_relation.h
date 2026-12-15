#ifndef CRIES_KNIFE_RIG_RELATION_H
#define CRIES_KNIFE_RIG_RELATION_H
#include "observer.h"
/* READ-ONLY capture affinity. This token never grants draw suppression,
   resource ownership, immutable geometry or a rig/action identity. */
typedef struct {CvExecutableIdentity knife;uint64_t scene,reset,draw,request,deadline;unsigned valid;} CvKnifeRigCapture;
int CvKnifeRigKnifePayload(const unsigned char digest[32]);
/* Reviewed payload + exact mesh shape, both read from the generated table. */
int CvKnifeRigKnifeCounts(const unsigned char digest[32],unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,unsigned index_bytes);
int CvKnifeRigKnifeSource(const CvExecutableIdentity*);
unsigned CvKnifeRigShaderMatch(const CvExecutableIdentity*);
int CvKnifeRigArmSource(const CvExecutableIdentity*);
int CvKnifeRigCaptureObserve(CvKnifeRigCapture*,const CvExecutableIdentity*,const CvFacts*,uint64_t request,uint64_t deadline,uint64_t now);
int CvKnifeRigCaptureMatches(const CvKnifeRigCapture*,const CvExecutableIdentity*,const CvFacts*,uint64_t request,uint64_t deadline,uint64_t now);
#endif
