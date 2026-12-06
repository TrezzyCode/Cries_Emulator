#ifndef CV_RENDER_TEXTURE_H
#define CV_RENDER_TEXTURE_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <stdint.h>
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
enum {CV_TEXTURE_PREVIEW_SIDE=120,CV_TEXTURE_PREVIEW_BYTES=120*120*4};
typedef struct {
 void(APIENTRY *integer)(GLenum,GLint*);
 PFNGLGETTEXTURELEVELPARAMETERIVPROC level;
 PFNGLGETTEXTUREIMAGEPROC image;
} CvTextureReadGl;
typedef struct {
 uint32_t schema,texture,program,unit,base_width,base_height,level,width,height,preview_width,preview_height,format,bytes,reason,blend_source,blend_destination;
 unsigned char digest[32],pixels[CV_TEXTURE_PREVIEW_BYTES];
} CvTexturePreview;
/* Diagnostic only: caller proves a live, bound sampler2D and serialized GL4.5+
   scope. No bind/setter/error consumption; nondefault packing/PBOs refuse.
   Uses <=1MiB temporary CPU memory and <=57,600 preview bytes, never a game
   asset write or permission to suppress this texture's draws. */
int CvRenderTextureRead(const CvTextureReadGl *gl,GLuint texture,CvTexturePreview *out);
#endif
