#ifndef CRIES_KNIFE_MESH_POLICY_H
#define CRIES_KNIFE_MESH_POLICY_H
#include "observer.h"
#include "render_texture.h"
/* READ-ONLY diagnostic qualification for the user-confirmed default knife.
   Sampled material digest is NOT immutable geometry identity, permission to
   render/suppress/replace a model, or a gameplay/action classifier. Caller
   must independently prove the existing bounded mesh lease/camera/GL scope. */
int CvKnifeMeshDiagnosticAllowed(const CvExecutableIdentity*,const CvTexturePreview*);
#endif
