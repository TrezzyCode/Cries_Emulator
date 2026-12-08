#ifndef CRIES_RIG_INTENT_H
#define CRIES_RIG_INTENT_H
#include <stdint.h>
/* Cosmetic input intent only. Not confirmation of a game action or its
   cooldown. No input API, renderer, game state, file or network access. */
enum {CV_RIG_INTENT_LEFT=1,CV_RIG_INTENT_RIGHT=2,CV_RIG_INTENT_INSPECT=4};
typedef struct {uint64_t revision,last,started;uint32_t action,buttons,alternate,engaged;} CvRigIntent;
int CvRigIntentSample(CvRigIntent*,uint64_t revision,uint64_t now,unsigned allowed,
 uint32_t buttons,const uint32_t durations[7],uint32_t *action,uint64_t *time);
#endif
