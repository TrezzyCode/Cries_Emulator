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
int CvProgramAuditTextureRequested(void);
uint64_t CvProgramAuditTextureDeadline(void);
void CvProgramAuditTexture(const CvExecutableIdentity *identity,const CvTexturePreview *texture);
uint64_t CvProgramAuditTrimDeadline(void);
void CvProgramAuditTrim(const CvRenderTrim *state);
void CvProgramAuditTrimInvalidated(const char *name);
void CvProgramCatalogRefresh(CvObserver *observer);
void CvProgramAuditCache(CvResetCache *cache);
void CvProgramAuditResetPacket(const CvResetPacket *packet,int hit,int can_learn);
#endif
