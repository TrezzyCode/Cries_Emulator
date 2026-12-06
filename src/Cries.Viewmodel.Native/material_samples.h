#ifndef CRIES_MATERIAL_SAMPLES_H
#define CRIES_MATERIAL_SAMPLES_H
#include <stdint.h>
/* Diagnostic sampling only. No resource lifetime claim or draw permission. */
enum {CV_MATERIAL_MAX_PROBES=512,CV_MATERIAL_WINDOW_MS=100,CV_MATERIAL_WINDOW_PROBES=4};
typedef struct {
 uint64_t deadline,started,last,eligible,probes,random_hits,limited,window;
 uint32_t status,window_probes,rng,reserved;
} CvMaterialBudget;
typedef struct {
 uint32_t schema,type,reason,program,texture,unit,mode,indexed;
 uint64_t deadline,group,program_generation,link_generation,eligible,probes,random_hits,limited;
} CvMaterialSample;
/* Arm/poll before Select; status follows the census idle/active/expired/cancel/clock enum. */
int CvMaterialArm(CvMaterialBudget *s,uint64_t now,uint64_t deadline);
void CvMaterialPoll(CvMaterialBudget *s,uint64_t now,uint64_t requested);
int CvMaterialSelect(CvMaterialBudget *s,uint64_t now);
#endif
