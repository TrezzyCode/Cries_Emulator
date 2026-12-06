#include "material_binding.h"
int CvMaterialBindingRead(const CvMaterialBindingGl *g,GLuint program,GLint location,GLint max_units,GLuint *unit,GLuint *texture){
 if(unit)*unit=UINT32_MAX;if(texture)*texture=0;
 if(!g||!g->uniform||!g->indexed||!program||location<0||max_units<1||max_units>4096||!unit||!texture)return 0;
 GLint u=-1,t=0;g->uniform(program,location,&u);if(u<0||u>=max_units)return 0;
 g->indexed(GL_TEXTURE_BINDING_2D,(GLuint)u,&t);if(t<=0)return 0;
 *unit=(GLuint)u;*texture=(GLuint)t;return 1;
}
