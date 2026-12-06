#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <string.h>
#include "runtime_profile.h"
static SRWLOCK profile_gate=SRWLOCK_INIT;
static CvProfileSnapshot profile={2,0,0,{0,0,0,0,0}};
int CvProfileRead(CvProfileSnapshot *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;
 AcquireSRWLockShared(&profile_gate);*out=profile;ReleaseSRWLockShared(&profile_gate);return 1;
}
int CvProfilePublish(const CvSettings *settings,size_t bytes,uint64_t expected){
 if(!settings||bytes!=sizeof(*settings))return 0;CvSettings value=*settings;
 if((value.enabled!=0&&value.enabled!=1&&value.enabled!=3)||!isfinite(value.offset_x)||!isfinite(value.offset_y)||!isfinite(value.target_vertical_degrees)||
    fabsf(value.offset_x)>1||fabsf(value.offset_y)>1||!isfinite(value.offset_z)||fabsf(value.offset_z)>1||
    (value.target_vertical_degrees!=0&&(value.target_vertical_degrees<35||value.target_vertical_degrees>120)))return 0;
 AcquireSRWLockExclusive(&profile_gate);
 int okay=profile.revision==expected&&expected!=UINT64_MAX;
 if(okay){profile.settings=value;profile.revision++;}
 ReleaseSRWLockExclusive(&profile_gate);return okay;
}
