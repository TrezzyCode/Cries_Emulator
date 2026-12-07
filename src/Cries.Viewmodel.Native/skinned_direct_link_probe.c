#include "skinned_direct_gl.h"
#include "skinned_composite.h"
/* Link-only authored DLL. Deliberately does not link OpenGL. */
__declspec(dllexport) int CvSkinDirectLinkFixture(CvSkinResolve resolve){
 if(!CvSkinDirectGlInit(resolve)||!CvSkinGlCurrentContext())return 0;
 CvSkinTarget *target=CvSkinTargetCreate(resolve,64,64);
 CvSkinComposite *composite=CvSkinCompositeCreate(resolve);
 int ready=target&&composite;
 if(composite&&!CvSkinCompositeDestroy(composite))return 0;
 if(target&&!CvSkinTargetDestroy(target))return 0;
 return ready;
}
