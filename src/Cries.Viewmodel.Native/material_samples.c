#include "material_samples.h"
#include <string.h>
_Static_assert(sizeof(CvMaterialSample)==96,"Material diagnostic wire size");
int CvMaterialArm(CvMaterialBudget *s,uint64_t now,uint64_t deadline){
 if(!s||!now||deadline<=now||deadline-now>15000||s->deadline==deadline||s->status==1)return 0;
 memset(s,0,sizeof(*s));s->deadline=deadline;s->started=s->last=s->window=now;s->status=1;
 s->rng=(uint32_t)(deadline^(deadline>>32)^now^UINT64_C(0xa341316c));if(!s->rng)s->rng=1;return 1;
}
void CvMaterialPoll(CvMaterialBudget *s,uint64_t now,uint64_t requested){
 if(!s||s->status!=1)return;
 if(now<s->last){s->status=4;return;}s->last=now;
 if(now>=s->deadline)s->status=2;else if(requested!=s->deadline)s->status=3;
}
int CvMaterialSelect(CvMaterialBudget *s,uint64_t now){
 if(!s||s->status!=1)return 0;CvMaterialPoll(s,now,s->deadline);if(s->status!=1)return 0;
 if(s->eligible==UINT64_MAX){s->status=4;return 0;}s->eligible++;
 uint32_t x=s->rng;x^=x<<13;x^=x>>17;x^=x<<5;s->rng=x;
 if((x&63u)!=0)return 0;s->random_hits++;
 if(now-s->window>=CV_MATERIAL_WINDOW_MS){s->window=now;s->window_probes=0;}
 if(s->probes>=CV_MATERIAL_MAX_PROBES||s->window_probes>=CV_MATERIAL_WINDOW_PROBES){s->limited++;return 0;}
 s->probes++;s->window_probes++;return 1;
}
