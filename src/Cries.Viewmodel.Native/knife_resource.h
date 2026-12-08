#ifndef CRIES_KNIFE_RESOURCE_H
#define CRIES_KNIFE_RESOURCE_H
#include "skinned_preview.h"
typedef struct {const CvSkinVertex *vertices;const uint32_t *indices;uint32_t vertex_count,index_count;float grip[16];} CvKnifeResource;
/* Only a baked, immutable private candidate blob. Not a public pack importer. */
int CvKnifeResourceDecode(const unsigned char*,size_t,CvKnifeResource*);
#endif
