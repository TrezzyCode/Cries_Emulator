#ifndef CRIES_KNIFE_PREVIEW_CHANNEL_H
#define CRIES_KNIFE_PREVIEW_CHANNEL_H
#include <stdint.h>
#include <wchar.h>
enum {CV_KNIFE_PREVIEW_BYTES=128,CV_KNIFE_PREVIEW_MAGIC=0x43564b50};
const wchar_t *CvKnifeChannelName(void);
void CvKnifePreviewPublishDigest(const void *digest);
void CvKnifePreviewInitialize(const wchar_t*,uint32_t);
/* A zero deadline is a single-memory-read fast path, with no clock/GL call. */
int CvKnifePreviewRequest(uint64_t*,uint64_t*,uint32_t*);
int CvKnifePreviewLease(uint64_t,uint64_t);
/* Schema 2 explicitly selects cosmetic intent; schema 1 remains demo only. */
int CvKnifePreviewIntent(uint64_t,uint64_t);
void CvKnifePreviewDrawInfo(uint32_t,uint32_t,uint32_t);
/* Diagnostic only: publishes the cosmetic action id in the top four bits of the
   existing draw-info word so a live trial can prove which clip was drawn. */
void CvKnifePreviewDrawAction(uint32_t);
void CvKnifePreviewRecord(uint64_t,uint64_t,uint32_t,int);
#endif


