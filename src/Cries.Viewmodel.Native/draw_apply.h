#ifndef CRIES_DRAW_APPLY_H
#define CRIES_DRAW_APPLY_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include "viewmodel.h"

typedef struct CvProgramGate CvProgramGate;
typedef struct { CvProgramGate *gate;uint64_t serial;uint32_t thread,mode; } CvProgramPermit;
enum {CV_GATE_READ=1,CV_GATE_WRITE=2,CV_GATE_APPLY=3};
/* One gate per actual share-group/program object generation, shared by ALL
   contexts. Keep the SAME gate across relinks. Callers must route every relevant
   draw/query/write/relink/delete through it before enabling FOV for that object.
   Unknown API coverage is NOT permission to create/use an application gate.
   Gates are in-process coordination, NOT an object-identity verifier. */
CV_API CvProgramGate *CvProgramGateCreate(uint64_t group,uint64_t program,uint64_t link);
CV_API int CvProgramGateEnter(CvProgramGate *gate,unsigned mode,int try_only,CvProgramPermit *permit);
CV_API int CvProgramGateLeave(CvProgramPermit *permit);
CV_API int CvProgramGateSetLink(CvProgramPermit *permit,uint64_t link);
CV_API int CvProgramGateMatches(CvProgramPermit *permit,uint64_t group,uint64_t program,uint64_t link);
CV_API void CvProgramGatePoison(CvProgramGate *gate);
CV_API int CvProgramGatePoisoned(CvProgramGate *gate);
/* Destroy only after the owner has removed all possible future users. Refuses
   while any reader/writer/waiter is registered. Never evicts live resources. */
CV_API int CvProgramGateDestroy(CvProgramGate *gate);

typedef struct {
 HGLRC(WINAPI *current)(void);
 void(APIENTRY *get_integer)(GLenum,GLint*);
 void(APIENTRY *get_uniform)(GLuint,GLint,GLfloat*);
 void(APIENTRY *uniform4)(GLint,GLsizei,const GLfloat*);
 void(APIENTRY *front_face)(GLenum);
} CvDrawGl;
typedef struct {
 CvProgramGate *gate;
 uint64_t share_group,context;
 uint32_t program;
 int locations[4];
 CvFacts facts;
 CvSettings settings;
} CvDrawRequest;
typedef void (*CvDrawDispatch)(void *argument);
enum {CV_APPLY_ARGUMENT=1,CV_APPLY_PLAN_REJECTED=2,CV_APPLY_GATE=4,
 CV_APPLY_STALE_TARGET=8,CV_APPLY_SNAPSHOT=16,CV_APPLY_UPLOAD=32,
 CV_APPLY_RESTORE=64,CV_APPLY_CONTEXT=128};
typedef struct {
 uint32_t planned,applied,restored,drawn,poisoned,reason;
 CvResult plan;
} CvApplyReport;
/* A normal-return draw transaction, not a host hook or game classifier.
   The provider must supply accepted, contemporaneous facts and complete routing.
   No driver fault handler, glGetError, glUseProgram or game memory access.
   Original dispatch happens exactly once on normal/recoverable paths when a
   valid gate can be acquired. An unrecoverable partial-upload restore fault
   before dispatch returns drawn=0; the owner must handle that rendering fault.
   A recursive/invalid gate lease returns without dispatch; the provider must
   treat that as a routing fault, never issue an unprotected fallback draw.
   Null request/gate is allowed ONLY for a provider's unguarded/no-feature path.
   Normal fallback takes the same program's READ lease, so it cannot race with
   another context's temporary adjustment. Write/restore holds APPLY exclusive.
   Success means adjusted draw AND exact VP readback restoration, not game
   acceptance. Abnormal driver termination/SEH is outside this contract. */
CV_API int CvApplyDraw(const CvDrawRequest *request,const CvDrawGl *gl,
 CvDrawDispatch dispatch,void *argument,CvApplyReport *report);
#endif
