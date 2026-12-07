#ifndef CRIES_LOCAL_MATERIAL_POLICY_H
#define CRIES_LOCAL_MATERIAL_POLICY_H
#include "render_trim.h"
/* Private 12.5s preview: one observed stock-rifle material fingerprint, not a
   user skin ID, object-name allowlist or permission to suppress any draw.
   Uses the existing conservative mutation/alias epoch tracker for lifetime. */
int CvLocalMaterialSeed(CvRenderTrim *lifetime,const CvExecutableIdentity *identity,const CvTexturePreview *texture,uint64_t now);
#endif
