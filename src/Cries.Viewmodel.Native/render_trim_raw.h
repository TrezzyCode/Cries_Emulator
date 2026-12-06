#ifndef CV_RENDER_TRIM_RAW_H
#define CV_RENDER_TRIM_RAW_H
#include "reset_reader.h"
#include "render_trim.h"
typedef struct {const CvResetGl *gl;PFNGLGETUNIFORMIVPROC uniform_i;PFNGLGETQUERYIVPROC query_i;void(APIENTRY *pointer)(GLenum,void**);} CvTrimRawGl;
/* Read-only last check for the additive visual experiment. No setters or
   error consumption; active queries/feedback/stencil writes/debug callback refuse. */
int CvTrimRawAccept(const CvTrimRawGl *gl,GLuint program,GLint location,GLuint unit,GLuint texture);
/* Caller proves a live GL4.5+ context and serial ownership. Query the ACTUAL
   target binding, never infer READ_FRAMEBUFFER from DRAW_FRAMEBUFFER. */
int CvTrimRawFramebuffer(const CvTrimRawGl *gl,GLenum target,uint32_t *framebuffer);
int CvTrimRawCopy2D(const CvTrimRawGl *gl,GLenum target,uint32_t *texture);
typedef struct {const CvTrimRawGl *raw;PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC attachment;PFNGLCHECKFRAMEBUFFERSTATUSPROC status;} CvTrimFramebufferGl;
/* Caller proves current GL4.5+ context/serialization and excludes storage
   aliases. All attachments checked, with no binding/error/state changes. */
void CvTrimRawFramebufferProof(const CvTrimFramebufferGl *gl,GLuint selected,CvTrimFramebufferProof *proof);
#endif
