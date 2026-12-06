#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "render_texture.h"
static unsigned checks,reads;static GLenum blocked;static GLint format=GL_RGBA8,alignment=4,base_width=16,base_height=8;static int mip;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void APIENTRY integer(GLenum key,GLint *v){*v=key==GL_PACK_ALIGNMENT?alignment:(key==blocked?1:0);}
static void APIENTRY level(GLuint t,GLint l,GLenum key,GLint *v){(void)t;*v=key==GL_TEXTURE_INTERNAL_FORMAT?format:(l&&!mip?0:(key==GL_TEXTURE_WIDTH?base_width:base_height)>>l);}
static void APIENTRY image(GLuint t,GLint l,GLenum f,GLenum type,GLsizei bytes,void *p){(void)t;(void)l;(void)f;(void)type;reads++;for(GLsizei i=0;i<bytes;i++)((unsigned char*)p)[i]=(unsigned char)(i%251);}
int main(void){
 CvTextureReadGl gl={integer,level,image};CvTexturePreview out;SetLastError(0x12345);
 CHECK(CvRenderTextureRead(&gl,7,&out)&&reads==1&&out.bytes==16*8*4&&out.schema==1&&!out.reason&&out.texture==7);
 CHECK(GetLastError()==0x12345&&out.pixels[5]==5&&out.preview_width==16&&out.preview_height==8);
 CHECK(!CvRenderTextureRead(NULL,7,&out)&&out.reason==1&&reads==1);CHECK(!CvRenderTextureRead(&gl,0,&out)&&reads==1);
 const GLenum unsafe[]={GL_PIXEL_PACK_BUFFER_BINDING,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_PACK_IMAGE_HEIGHT,GL_PACK_SKIP_IMAGES,GL_PACK_SWAP_BYTES,GL_PACK_LSB_FIRST};
 for(unsigned i=0;i<sizeof(unsafe)/sizeof(unsafe[0]);i++){blocked=unsafe[i];CHECK(!CvRenderTextureRead(&gl,7,&out)&&out.reason==2&&reads==1);}blocked=0;
 alignment=8;CHECK(!CvRenderTextureRead(&gl,7,&out)&&reads==1);alignment=4;
 format=GL_RGBA8UI;CHECK(!CvRenderTextureRead(&gl,7,&out)&&out.reason==3&&reads==1);format=GL_DEPTH_COMPONENT24;CHECK(!CvRenderTextureRead(&gl,7,&out)&&reads==1);format=GL_RGBA8;
 base_width=0;CHECK(!CvRenderTextureRead(&gl,7,&out)&&reads==1);base_width=20000;CHECK(!CvRenderTextureRead(&gl,7,&out)&&reads==1);
 base_width=1024;base_height=1024;CHECK(!CvRenderTextureRead(&gl,7,&out)&&reads==1);mip=1;
 CHECK(CvRenderTextureRead(&gl,7,&out)&&reads==2&&out.level==1&&out.width==512&&out.height==512&&out.base_width==1024&&out.preview_width==120&&out.bytes==57600);
 CHECK(out.pixels[0]==0&&out.pixels[4]==16&&GetLastError()==0x12345);
 printf("{\"passed\":%u,\"scope\":\"Owned bounded read-only texture preview and unsafe packing/format/budget refusal; no game filtering\"}\n",checks);return 0;
}
