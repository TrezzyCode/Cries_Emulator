#ifndef CRIES_RESET_READER_H
#define CRIES_RESET_READER_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include "reset_packet.h"
/* Read-only TLS failure site for the owning host's diagnostics. No permission. */
CV_API unsigned CvResetLastFailureLine(void);
CV_API int CvResetLastProfile(void);
/* legacy_creation=1 is supplied only for the observed, same-generation legacy
   WGL factory. Raw mask0 additionally requires actual ARB_compatibility and no
   forward-compatible flag. Default CvResetReadCaps stays strict without it. */
#include "draw_apply.h"
typedef struct {
 HGLRC(WINAPI *current)(void);HDC(WINAPI *draw_dc)(void);HDC(WINAPI *read_dc)(void);
 void(APIENTRY *integer)(GLenum,GLint*);void(APIENTRY *doubles)(GLenum,GLdouble*);
 GLboolean(APIENTRY *enabled)(GLenum);const GLubyte*(APIENTRY *string)(GLenum);
 PFNGLGETSTRINGIPROC string_i;PFNGLGETPROGRAMIVPROC program_i;
 PFNGLGETACTIVEUNIFORMPROC active_uniform;PFNGLGETUNIFORMLOCATIONPROC uniform_location;
 PFNGLGETUNIFORMFVPROC uniform_f;PFNGLGETATTRIBLOCATIONPROC attrib_location;
 PFNGLGETVERTEXATTRIBIVPROC attrib_i;PFNGLGETVERTEXATTRIBPOINTERVPROC attrib_pointer;
 PFNGLGETINTEGERI_VPROC integer_i;PFNGLGETINTEGER64I_VPROC integer64_i;
 PFNGLGETBUFFERPARAMETERI64VPROC buffer_i64;PFNGLGETBUFFERPARAMETERIVPROC buffer_i;
 PFNGLGETBUFFERSUBDATAPROC buffer_bytes;
 PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC framebuffer_attachment;
} CvResetGl;
typedef struct {uint32_t abi,major,minor,profile,depth_bounds,clip_distances;uint64_t context,generation;} CvResetCaps;
typedef struct {uint32_t abi;CvExecutableIdentity executable;int position,world[4],vp[4];} CvResetInterface;
typedef struct CvResetScope {
 const CvExecutableIdentity *executable;
 CvProgramPermit *program_read,*geometry_read;
 uint64_t context,binding_generation,geometry_generation,geometry_epoch;
 /* Must be established by complete producer tracking, not GL-state guessing.
    Gate possession alone does NOT prove all host API paths are routed. */
 uint32_t conditional_inactive;
} CvResetScope;
/* Owned caller loads original ABI-typed getters. Initially supports GL4.5+
   compatibility contexts only; unsupported profiles refuse without querying
   legacy enums or consuming GL errors. Caps/interface preparation is per
   actual context generation/program link, not on each draw. */
CV_API int CvResetReadCaps(const CvResetGl *gl,uint64_t context_generation,CvResetCaps *out);
CV_API int CvResetReadCapsObserved(const CvResetGl *gl,uint64_t context_generation,unsigned legacy_creation,CvResetCaps *out);
CV_API int CvResetPrepare(const CvResetGl *gl,const CvResetCaps *caps,const CvResetScope *scope,CvResetInterface *out);
/* GETTERS ONLY: no Bind*, UseProgram, uniform upload, draw, depth ReadPixels,
   error consumption or file I/O. Reads at most 4096 vertex bytes +12 index
   bytes; actual supported reset uses276+12. Does not authorize the draw.
   Owner retains program+geometry READ permits across packet, original draw and
   calibration/lookup. Source identities must be freshly observed and healthy.
   Shared uploads/maps/copies/delete, relinks, conditionals and WGL changes
   must all be routed before a real host can trust this scope. */
CV_API int CvResetReadPacket(const CvResetGl *gl,const CvResetCaps *caps,const CvResetInterface *interface,
 const CvResetScope *scope,GLenum mode,GLsizei count,GLenum type,const void *indices,CvResetPacket *out);
#endif
