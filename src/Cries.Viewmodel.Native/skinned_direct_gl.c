#include "skinned_direct_gl.h"
#include <string.h>
typedef struct {
 HGLRC(WINAPI *context)(void);
 void(APIENTRY *bind_texture)(GLenum,GLuint);
 void(APIENTRY *delete_textures)(GLsizei,const GLuint*);
 void(APIENTRY *depth_func)(GLenum);
 void(APIENTRY *depth_mask)(GLboolean);
 void(APIENTRY *disable)(GLenum);
 void(APIENTRY *draw)(GLenum,GLsizei,GLenum,const void*);
 void(APIENTRY *enable)(GLenum);
 void(APIENTRY *get_bool)(GLenum,GLboolean*);
 void(APIENTRY *get_double)(GLenum,GLdouble*);
 void(APIENTRY *get_integer)(GLenum,GLint*);
 GLboolean(APIENTRY *is_enabled)(GLenum);
} DirectGl;
static void *volatile installed;
static DirectGl *backend(void){return InterlockedCompareExchangePointer(&installed,NULL,NULL);}
static int usable(void *p){const void *self[]={(void*)CvSkinGlCurrentContext,(void*)CvSkinGlBindTexture,(void*)CvSkinGlDeleteTextures,(void*)CvSkinGlDepthFunc,(void*)CvSkinGlDepthMask,(void*)CvSkinGlDisable,(void*)CvSkinGlDrawElements,(void*)CvSkinGlEnable,(void*)CvSkinGlGetBooleanv,(void*)CvSkinGlGetDoublev,(void*)CvSkinGlGetIntegerv,(void*)CvSkinGlIsEnabled};if(!p||(uintptr_t)p<=3||(uintptr_t)p==UINTPTR_MAX)return 0;for(unsigned i=0;i<sizeof(self)/sizeof(*self);i++)if(p==self[i])return 0;return 1;}
int CvSkinDirectGlInit(CvSkinResolve resolve){
 DWORD error=GetLastError();int okay=0;DirectGl value={0};if(!resolve)goto done;
#define GET(field,type,name) value.field=(type)resolve(name);if(!usable((void*)value.field))goto done
 GET(context,HGLRC(WINAPI*)(void),"wglGetCurrentContext");
 GET(bind_texture,void(APIENTRY*)(GLenum,GLuint),"glBindTexture");
 GET(delete_textures,void(APIENTRY*)(GLsizei,const GLuint*),"glDeleteTextures");
 GET(depth_func,void(APIENTRY*)(GLenum),"glDepthFunc");
 GET(depth_mask,void(APIENTRY*)(GLboolean),"glDepthMask");
 GET(disable,void(APIENTRY*)(GLenum),"glDisable");
 GET(draw,void(APIENTRY*)(GLenum,GLsizei,GLenum,const void*),"glDrawElements");
 GET(enable,void(APIENTRY*)(GLenum),"glEnable");
 GET(get_bool,void(APIENTRY*)(GLenum,GLboolean*),"glGetBooleanv");
 GET(get_double,void(APIENTRY*)(GLenum,GLdouble*),"glGetDoublev");
 GET(get_integer,void(APIENTRY*)(GLenum,GLint*),"glGetIntegerv");
 GET(is_enabled,GLboolean(APIENTRY*)(GLenum),"glIsEnabled");
#undef GET
 DirectGl *old=backend();if(old){okay=!memcmp(old,&value,sizeof(value));goto done;}
 DirectGl *copy=HeapAlloc(GetProcessHeap(),0,sizeof(value));if(!copy)goto done;*copy=value;
 old=InterlockedCompareExchangePointer(&installed,copy,NULL);
 if(old){HeapFree(GetProcessHeap(),0,copy);okay=!memcmp(old,&value,sizeof(value));}else okay=1;
done:SetLastError(error);return okay;
}
HGLRC WINAPI CvSkinGlCurrentContext(void){DirectGl *p=backend();return p?p->context():NULL;}
void APIENTRY CvSkinGlBindTexture(GLenum a,GLuint b){DirectGl *p=backend();if(p)p->bind_texture(a,b);}
void APIENTRY CvSkinGlDeleteTextures(GLsizei a,const GLuint *b){DirectGl *p=backend();if(p)p->delete_textures(a,b);}
void APIENTRY CvSkinGlDepthFunc(GLenum a){DirectGl *p=backend();if(p)p->depth_func(a);}
void APIENTRY CvSkinGlDepthMask(GLboolean a){DirectGl *p=backend();if(p)p->depth_mask(a);}
void APIENTRY CvSkinGlDisable(GLenum a){DirectGl *p=backend();if(p)p->disable(a);}
void APIENTRY CvSkinGlDrawElements(GLenum a,GLsizei b,GLenum c,const void *d){DirectGl *p=backend();if(p)p->draw(a,b,c,d);}
void APIENTRY CvSkinGlEnable(GLenum a){DirectGl *p=backend();if(p)p->enable(a);}
void APIENTRY CvSkinGlGetBooleanv(GLenum a,GLboolean *b){DirectGl *p=backend();if(p)p->get_bool(a,b);}
void APIENTRY CvSkinGlGetDoublev(GLenum a,GLdouble *b){DirectGl *p=backend();if(p)p->get_double(a,b);}
void APIENTRY CvSkinGlGetIntegerv(GLenum a,GLint *b){DirectGl *p=backend();if(p)p->get_integer(a,b);}
GLboolean APIENTRY CvSkinGlIsEnabled(GLenum a){DirectGl *p=backend();return p?p->is_enabled(a):GL_FALSE;}
