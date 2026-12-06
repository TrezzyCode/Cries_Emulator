#ifndef CV_PROGRAM_AUDIT_H
#define CV_PROGRAM_AUDIT_H
#include <stdint.h>
#include <stddef.h>
#include <wchar.h>
#include "observer.h"
#include "reset_packet.h"
void CvProgramAuditInitialize(const wchar_t *channel,uint32_t owner);
void CvProgramAuditSource(uint32_t shader,uint64_t context,const void *source,size_t length);
void CvProgramAuditLink(uint32_t program,const CvExecutableIdentity *identity,int success);
void CvProgramAuditBinary(uint32_t program);
void CvProgramAuditDraw(const CvProgramDiagnostic *diagnostic);
void CvProgramCatalogRefresh(CvObserver *observer);
void CvProgramAuditCache(CvResetCache *cache);
void CvProgramAuditResetPacket(const CvResetPacket *packet,int hit,int can_learn);
#endif
