#include <string.h>
#include "render_texture.h"
#include "observer.h"
static int color_format(GLint n){
 switch(n){case GL_RGB8:case GL_RGBA8:case GL_SRGB8:case GL_SRGB8_ALPHA8:
 case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
 case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
 case GL_COMPRESSED_SRGB_S3TC_DXT1_EXT:case GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT:
 case GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT:case GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT:
 case GL_COMPRESSED_RGBA_BPTC_UNORM:case GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM:return 1;default:return 0;}
}
int CvRenderTextureRead(const CvTextureReadGl *g,GLuint texture,CvTexturePreview *out){
 DWORD error=GetLastError();unsigned char *pixels=NULL;int okay=0;if(!out)goto done;
 memset(out,0,sizeof(*out));out->schema=1;out->texture=texture;out->reason=1;
 if(!g||!g->integer||!g->level||!g->image||!texture)goto done;
 const GLenum zero[]={GL_PIXEL_PACK_BUFFER_BINDING,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_PACK_IMAGE_HEIGHT,GL_PACK_SKIP_IMAGES,GL_PACK_SWAP_BYTES,GL_PACK_LSB_FIRST};
 for(unsigned i=0;i<sizeof(zero)/sizeof(zero[0]);i++){GLint value=-1;g->integer(zero[i],&value);if(value!=0){out->reason=2;goto done;}}
 GLint alignment=-1;g->integer(GL_PACK_ALIGNMENT,&alignment);if(alignment!=1&&alignment!=2&&alignment!=4){out->reason=2;goto done;}
 GLint width=0,height=0,format=0;g->level(texture,0,GL_TEXTURE_WIDTH,&width);g->level(texture,0,GL_TEXTURE_HEIGHT,&height);g->level(texture,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
 out->reason=3;if(width<1||height<1||width>16384||height>16384||!color_format(format))goto done;
 out->base_width=(uint32_t)width;out->base_height=(uint32_t)height;out->format=(uint32_t)format;
 unsigned level=0;while(width>512||height>512){if(++level>14)goto done;g->level(texture,(GLint)level,GL_TEXTURE_WIDTH,&width);g->level(texture,(GLint)level,GL_TEXTURE_HEIGHT,&height);if(width<1||height<1)goto done;}
 out->level=level;out->width=(uint32_t)width;out->height=(uint32_t)height;
 size_t bytes=(size_t)width*(size_t)height*4;if(bytes>1024u*1024u)goto done;
 out->reason=4;pixels=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);if(!pixels)goto done;
 g->image(texture,(GLint)level,GL_RGBA,GL_UNSIGNED_BYTE,(GLsizei)bytes,pixels);
 if(!CvObserverHash(pixels,bytes,out->digest))goto done;
 out->preview_width=(uint32_t)(width>CV_TEXTURE_PREVIEW_SIDE?CV_TEXTURE_PREVIEW_SIDE:width);
 out->preview_height=(uint32_t)(height>CV_TEXTURE_PREVIEW_SIDE?CV_TEXTURE_PREVIEW_SIDE:height);
 for(unsigned y=0;y<out->preview_height;y++)for(unsigned x=0;x<out->preview_width;x++){
  size_t from=((size_t)(y*(unsigned)height/out->preview_height)*(unsigned)width+x*(unsigned)width/out->preview_width)*4;
  memcpy(out->pixels+((size_t)y*out->preview_width+x)*4,pixels+from,4);
 }
 out->bytes=out->preview_width*out->preview_height*4;out->reason=0;okay=1;
done:if(pixels)HeapFree(GetProcessHeap(),0,pixels);SetLastError(error);return okay;
}
