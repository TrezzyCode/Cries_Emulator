#ifndef CRIES_LOCAL_SKIN_CHANNEL_H
#define CRIES_LOCAL_SKIN_CHANNEL_H
#include <stdint.h>
#include <wchar.h>
enum {CV_SKIN_PIXELS=256*256*4,CV_SKIN_HEADER=128};
typedef struct {uint64_t revision,deadline;uint32_t width,height,bytes,target;unsigned char digest[32],pack[32];unsigned char *pixels;} CvLocalSkinPixels;
/* Called only after the existing pinned controller/player trust checks. */
void CvLocalSkinInitialize(const wchar_t *channel,uint32_t owner);
/* Cold path: copy once and verify the exact immutable RGBA snapshot. No GL,
   disk, PNG decoder or game data access. Caller releases with CvLocalSkinFree. */
int CvLocalSkinCopy(uint64_t deadline,uint64_t now,CvLocalSkinPixels *out);
int CvLocalSkinReady(uint64_t revision,uint64_t deadline,uint64_t now);
void CvLocalSkinFree(CvLocalSkinPixels *pixels);
#endif
