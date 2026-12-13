#ifndef CRIES_RIG_INTENT_H
#define CRIES_RIG_INTENT_H
#include <stdint.h>
/* Cosmetic input intent only. Not confirmation of a game action or its
   cooldown. No input API, renderer, game state, file or network access. */
#define CV_RIG_INTENT_ABSENCE_MS 1500u
enum {CV_RIG_INTENT_LEFT=1,CV_RIG_INTENT_RESERVED=2,CV_RIG_INTENT_INSPECT=4};
typedef struct {uint64_t revision,last,started;uint32_t action,buttons,rng,engaged,last_attack;} CvRigIntent;
/* Double-tap detector for the game's own inspect gesture (slot key pressed
   twice). Pure state machine: no input API, no timing side effects. */
typedef struct {int down;uint64_t last;} CvRigKeyTap;
int CvRigIntentDoubleTap(CvRigKeyTap*,uint64_t now,int down,uint64_t window);
/* True when the knife has been away (more than 100 ms) and another weapon was drawn after its last frame (30 ms later, so a second mesh in the same frame does not count). The next knife frame is then a draw, never an inspect. */
int CvRigIntentSwitched(uint64_t now,uint64_t last_knife,uint64_t last_other);
int CvRigIntentSample(CvRigIntent*,uint64_t revision,uint64_t now,unsigned allowed,
 uint32_t buttons,const uint32_t durations[7],uint32_t *action,uint64_t *time);
#endif
