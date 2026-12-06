#ifndef CRIES_MATERIAL_BINDING_H
#define CRIES_MATERIAL_BINDING_H
#include "render_texture.h"
typedef struct {PFNGLGETUNIFORMIVPROC uniform;PFNGLGETINTEGERI_VPROC indexed;} CvMaterialBindingGl;
/* GL 4.5+ indexed texture query; caller proves interface, actual context and
   serialized scope. No setter, pixel readback or error-queue consumption. */
int CvMaterialBindingRead(const CvMaterialBindingGl *gl,GLuint program,GLint location,GLint max_units,GLuint *unit,GLuint *texture);
#endif
