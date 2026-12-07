#ifndef CRIES_SKINNED_DIRECT_GL_H
#define CRIES_SKINNED_DIRECT_GL_H
#include "skinned_preview.h"
/* Process-lifetime, immutable raw core-GL dispatch. Caller must resolve the
   actual driver/system entry points, never the proxy's own exports. This
   removes eager OpenGL imports; it grants no game/context admission. */
int CvSkinDirectGlInit(CvSkinResolve);
HGLRC WINAPI CvSkinGlCurrentContext(void);
void APIENTRY CvSkinGlBindTexture(GLenum,GLuint);
void APIENTRY CvSkinGlDeleteTextures(GLsizei,const GLuint*);
void APIENTRY CvSkinGlDepthFunc(GLenum);
void APIENTRY CvSkinGlDepthMask(GLboolean);
void APIENTRY CvSkinGlDisable(GLenum);
void APIENTRY CvSkinGlDrawElements(GLenum,GLsizei,GLenum,const void*);
void APIENTRY CvSkinGlEnable(GLenum);
void APIENTRY CvSkinGlGetBooleanv(GLenum,GLboolean*);
void APIENTRY CvSkinGlGetDoublev(GLenum,GLdouble*);
void APIENTRY CvSkinGlGetIntegerv(GLenum,GLint*);
GLboolean APIENTRY CvSkinGlIsEnabled(GLenum);
#ifdef CV_SKIN_DIRECT_GL
#define wglGetCurrentContext CvSkinGlCurrentContext
#define glBindTexture CvSkinGlBindTexture
#define glDeleteTextures CvSkinGlDeleteTextures
#define glDepthFunc CvSkinGlDepthFunc
#define glDepthMask CvSkinGlDepthMask
#define glDisable CvSkinGlDisable
#define glDrawElements CvSkinGlDrawElements
#define glEnable CvSkinGlEnable
#define glGetBooleanv CvSkinGlGetBooleanv
#define glGetDoublev CvSkinGlGetDoublev
#define glGetIntegerv CvSkinGlGetIntegerv
#define glIsEnabled CvSkinGlIsEnabled
#endif
#endif
