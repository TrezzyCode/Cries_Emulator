#ifndef CRIES_PROGRAM_ROUTER_H
#define CRIES_PROGRAM_ROUTER_H
#include "observer.h"
#include "draw_apply.h"
typedef struct CvProgramRouter CvProgramRouter;
typedef struct {
 CvProgramRouter *router;CvProgramGate *gate;
 uint64_t serial;uint32_t slot,thread;
} CvRouteReference;
/* One router for the actual producer's observed program namespace. Identity
   comes from complete lifecycle observations, NOT shader IDs or preferences.
   References retain the SAME resource gate across contexts and relinks. They
   do NOT themselves acquire a read/write permit or grant draw eligibility. */
CV_API CvProgramRouter *CvProgramRouterCreate(void);
CV_API int CvProgramRouterRegister(CvProgramRouter *router,const CvProgramIdentity *identity);
CV_API int CvProgramRouterReference(CvProgramRouter *router,const CvProgramIdentity *identity,CvRouteReference *reference);
/* End any gate permit BEFORE dropping its reference. Reference storage is
   address/thread-bound and may not be copied/moved while retained. */
CV_API int CvProgramRouterRelease(CvRouteReference *reference);
CV_API int CvProgramRouterRelink(CvRouteReference *reference,CvProgramPermit *write,uint64_t link_generation);
/* ONLY after actual object death and deregistering future users, never just
   glDeleteProgram's pending-delete flag. Requires the sole retained reference
   plus WRITE permit; no live/waiting reference is silently evicted. */
CV_API int CvProgramRouterRetire(CvRouteReference *reference,CvProgramPermit *write);
/* Owner must stop future callers. Refuses outstanding retained references. */
CV_API int CvProgramRouterDestroy(CvProgramRouter *router);
/* Builds a gate from a current observed identity; never invents verified bits.
   Request.gate must be NULL. Unknown/unregistered routing returns drawn=0:
   owner must handle that fault, not issue an unprotected fallback. Stale facts
   with a valid current route dispatch the original draw under that route. */
CV_API int CvApplyRoutedDraw(CvProgramRouter *router,const CvProgramIdentity *identity,
 const CvDrawRequest *request,const CvDrawGl *gl,CvDrawDispatch dispatch,void *argument,CvApplyReport *report);
#endif
