#ifndef CRIES_OBSERVER_OVERLAP_POLICY_H
#define CRIES_OBSERVER_OVERLAP_POLICY_H
#include <stdint.h>
#include <string.h>

/* Only an ordering policy for the READ-ONLY observer. This is NOT a resource
   permit for temporary uniform edits or proof of independent GPU work. Names
   are exact GL API semantics, never game shader/program/draw identifiers. */
enum { CV_OVERLAP_UNKNOWN=0, CV_OVERLAP_LOCAL_STATE=1, CV_OVERLAP_BOUNDARY=2 };
static inline unsigned CvOverlapDomain(const char *name){
 static const char *const local[]={"glViewport","glEnable","glDisable",
  "glDepthFunc","glDepthMask","glColorMask","glClearDepth","glScissor",NULL};
 if(!name)return CV_OVERLAP_UNKNOWN;
 for(unsigned i=0;local[i];i++)if(!strcmp(name,local[i]))return CV_OVERLAP_LOCAL_STATE;
 if(!strcmp(name,"SwapBuffers")||!strcmp(name,"wglSwapLayerBuffers"))return CV_OVERLAP_BOUNDARY;
 return CV_OVERLAP_UNKNOWN;
}
static inline int CvOverlapIndependent(uint64_t ta,uint64_t ca,uint64_t ga,unsigned da,
                                      uint64_t tb,uint64_t cb,uint64_t gb,unsigned db){
 /* Lifecycle operations, unknown bindings, reentrancy and shared-object APIs
    remain conflicts. Shared group equality does NOT grant uniform access. */
 if(!ta||!tb||ta==tb||!ca||!cb||ca==cb||!ga||!gb)return 0;
 if(da==CV_OVERLAP_LOCAL_STATE&&db==CV_OVERLAP_LOCAL_STATE)return 1;
 if(da==CV_OVERLAP_LOCAL_STATE&&db==CV_OVERLAP_BOUNDARY)return 1;
 if(da==CV_OVERLAP_BOUNDARY&&db==CV_OVERLAP_LOCAL_STATE)return 1;
 return 0;
}
#endif
