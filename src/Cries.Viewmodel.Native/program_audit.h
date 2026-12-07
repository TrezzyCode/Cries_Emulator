#ifndef CV_PROGRAM_AUDIT_H
#define CV_PROGRAM_AUDIT_H
#include <stdint.h>
#include <stddef.h>
#include <wchar.h>
#include "observer.h"
#include "reset_packet.h"
#include "render_texture.h"
#include "render_trim.h"
void CvProgramAuditInitialize(const wchar_t *channel,uint32_t owner);
void CvProgramAuditSource(uint32_t shader,uint64_t context,const void *source,size_t length);
void CvProgramAuditLink(uint32_t program,const CvExecutableIdentity *identity,int success);
void CvProgramAuditBinary(uint32_t program);
void CvProgramAuditDraw(const CvProgramDiagnostic *diagnostic);
#ifdef CV_DRAW_CENSUS
int CvProgramAuditCensusRequested(void);
void CvProgramAuditCensusDraw(const CvExecutableIdentity *identity,unsigned role,unsigned mode,int count,int indexed);
uint64_t CvProgramAuditCensusDeadline(void);
#ifdef CV_MATERIAL_SAMPLES
#include "material_samples.h"
void CvProgramAuditMaterialSample(const CvExecutableIdentity *identity,const CvMaterialSample *sample);
#endif
#endif
int CvProgramAuditTextureRequested(void);
uint64_t CvProgramAuditTextureDeadline(void);
void CvProgramAuditTexture(const CvExecutableIdentity *identity,const CvTexturePreview *texture);
uint64_t CvProgramAuditTrimDeadline(void);
void CvProgramAuditTrim(const CvRenderTrim *state);
void CvProgramAuditTrimInvalidated(const char *name);
#ifdef CV_LOCAL_MATERIAL_PREVIEW
void CvProgramAuditLocalMaterial(const uint64_t counters[6],const uint32_t state[4]);
#ifdef CV_LOCAL_SKIN_PACKS
#include "local_skin_channel.h"
void CvProgramAuditLocalSkin(const CvLocalSkinPixels *pixels,uint32_t texture,uint32_t reason);
#endif
#endif
void CvProgramCatalogRefresh(CvObserver *observer);
void CvProgramAuditCache(CvResetCache *cache);
void CvProgramAuditResetPacket(const CvResetPacket *packet,int hit,int can_learn);
#endif
