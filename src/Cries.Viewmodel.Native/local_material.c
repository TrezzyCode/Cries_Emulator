#include "local_material.h"
#include <string.h>
static _Thread_local unsigned inflight,reentered;
static int target(const CvLocalMaterialRequest *r,const CvLocalMaterialGl *g){
 if((uint64_t)(uintptr_t)g->current()!=r->context)return 0;GLint program=-1;g->integer(GL_CURRENT_PROGRAM,&program);return program>0&&(GLuint)program==r->program;
}
static int invariant(const CvLocalMaterialRequest *r,const CvLocalMaterialGl *g,GLint active,GLint sampler){
 if(!target(r,g))return 0;GLint a=-1,s=-1;g->integer(GL_ACTIVE_TEXTURE,&a);g->indexed(GL_SAMPLER_BINDING,r->unit,&s);return a==active&&s==sampler;
}
static int restore(const CvLocalMaterialRequest *r,const CvLocalMaterialGl *g,GLint active,GLint sampler){
 /* Context loss is not permission to bind into whichever context is current. */
 if(!r->validate(r->owner,3)||(uint64_t)(uintptr_t)g->current()!=r->context||!g->is_texture(r->original))return 0;
 g->bind_unit(r->unit,r->original);GLint texture=-1;g->indexed(GL_TEXTURE_BINDING_2D,r->unit,&texture);
 return texture>0&&(GLuint)texture==r->original&&invariant(r,g,active,sampler);
}
static int original(CvDrawDispatch draw,void *argument,CvLocalMaterialReport *report,DWORD error){inflight=0;SetLastError(error);draw(argument);report->drawn=1;return 0;}
int CvLocalMaterialDraw(const CvLocalMaterialRequest *r,const CvLocalMaterialGl *g,CvDrawDispatch draw,void *argument,CvLocalMaterialReport *output){
 DWORD entry=GetLastError();CvLocalMaterialReport local={0},*report=output?output:&local;memset(report,0,sizeof(*report));
 if(inflight){reentered=1;report->faulted=1;report->reason=CV_LOCAL_REENTRY;SetLastError(entry);return 0;}
 if(!draw){report->reason=CV_LOCAL_ARGUMENT;SetLastError(entry);return 0;}
 if(!r||!g||!g->current||!g->integer||!g->indexed||!g->bind_unit||!g->is_texture||!r->validate||!r->context||!r->group||!r->context_generation||!r->program_generation||!r->link_generation||!r->resource_generation||!r->program||!r->original||!r->replacement||r->replacement==r->original||r->max_units<1||r->max_units>4096||r->unit>=r->max_units){report->reason=CV_LOCAL_ARGUMENT;return original(draw,argument,report,entry);}
 if(r->qualified!=1){report->reason=CV_LOCAL_UNQUALIFIED;return original(draw,argument,report,entry);}
 if(!r->validate(r->owner,0)){report->reason=CV_LOCAL_IDENTITY;return original(draw,argument,report,entry);}
 if(!target(r,g)){report->reason=CV_LOCAL_CONTEXT;return original(draw,argument,report,entry);}
 GLint bound=-1,active=-1,sampler=-1;g->indexed(GL_TEXTURE_BINDING_2D,r->unit,&bound);g->integer(GL_ACTIVE_TEXTURE,&active);g->indexed(GL_SAMPLER_BINDING,r->unit,&sampler);
 if(bound<1||(GLuint)bound!=r->original||active<GL_TEXTURE0||active>=GL_TEXTURE0+(GLint)r->max_units||sampler<0||!g->is_texture(r->original)||!g->is_texture(r->replacement)){report->reason=CV_LOCAL_SNAPSHOT;return original(draw,argument,report,entry);}
 inflight=1;reentered=0;g->bind_unit(r->unit,r->replacement);bound=-1;g->indexed(GL_TEXTURE_BINDING_2D,r->unit,&bound);
 if(bound<1||(GLuint)bound!=r->replacement||!invariant(r,g,active,sampler)||!r->validate(r->owner,1)||reentered){
  report->reason=CV_LOCAL_BIND;report->restored=(uint32_t)restore(r,g,active,sampler);report->faulted=1;
  if(!report->restored){report->reason|=CV_LOCAL_RESTORE;inflight=0;SetLastError(entry);return 0;}return original(draw,argument,report,entry);
 }
 SetLastError(entry);draw(argument);DWORD draw_error=GetLastError();report->drawn=report->applied=1;
 int identity=r->validate(r->owner,2);report->restored=(uint32_t)restore(r,g,active,sampler);
 if(!identity||!report->restored||!r->validate(r->owner,4)||reentered){report->faulted=1;report->reason=(!identity?CV_LOCAL_IDENTITY:0)|(!report->restored?CV_LOCAL_RESTORE:0)|(reentered?CV_LOCAL_REENTRY:0);if(!report->reason)report->reason=CV_LOCAL_IDENTITY;}
 inflight=0;SetLastError(draw_error);return report->restored&&!report->faulted;
}
int CvLocalTextureCreatePixels(const CvLocalTextureGl *g,uint64_t context,uint64_t group,uint64_t generation,uint32_t out_width,uint32_t out_height,const unsigned char *pixels,size_t bytes,CvLocalTexture *out){
 DWORD saved=GetLastError();if(!out)return 0;
 if(!pixels||out_width<1||out_height<1||out_width>512||out_height>512||bytes!=(size_t)out_width*out_height*4){SetLastError(saved);return 0;}
 /* Never overwrite a live ownership record (would leak its resource). */
 if(out->live||out->texture||!g||!g->binding.current||!g->binding.integer||!g->binding.is_texture||!g->create||!g->storage||!g->upload||!g->parameter||!g->level||!g->delete_textures||!g->image||!context||!group||!generation||(uint64_t)(uintptr_t)g->binding.current()!=context){SetLastError(saved);return 0;}
 const GLenum zero[]={GL_PIXEL_UNPACK_BUFFER_BINDING,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SWAP_BYTES,GL_UNPACK_LSB_FIRST,GL_PIXEL_PACK_BUFFER_BINDING,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_PACK_IMAGE_HEIGHT,GL_PACK_SKIP_IMAGES,GL_PACK_SWAP_BYTES,GL_PACK_LSB_FIRST};
 for(unsigned i=0;i<sizeof(zero)/sizeof(zero[0]);i++){GLint v=-1;g->binding.integer(zero[i],&v);if(v){SetLastError(saved);return 0;}}
 GLint alignment=0;g->binding.integer(GL_UNPACK_ALIGNMENT,&alignment);if((alignment!=1&&alignment!=2&&alignment!=4&&alignment!=8)||(out_width*4)%(unsigned)alignment!=0){SetLastError(saved);return 0;}
 g->binding.integer(GL_PACK_ALIGNMENT,&alignment);if((alignment!=1&&alignment!=2&&alignment!=4&&alignment!=8)||(out_width*4)%(unsigned)alignment!=0){SetLastError(saved);return 0;}
 GLuint texture=0;g->create(GL_TEXTURE_2D,1,&texture);if(!texture){SetLastError(saved);return 0;}
 *out=(CvLocalTexture){context,group,generation,texture,2};
 g->storage(texture,1,GL_RGBA8,(GLsizei)out_width,(GLsizei)out_height);g->upload(texture,0,0,0,(GLsizei)out_width,(GLsizei)out_height,GL_RGBA,GL_UNSIGNED_BYTE,pixels);g->parameter(texture,GL_TEXTURE_BASE_LEVEL,0);g->parameter(texture,GL_TEXTURE_MAX_LEVEL,0);g->parameter(texture,GL_TEXTURE_MIN_FILTER,GL_NEAREST);g->parameter(texture,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 GLint width=-1,height=-1,format=-1;g->level(texture,0,GL_TEXTURE_WIDTH,&width);g->level(texture,0,GL_TEXTURE_HEIGHT,&height);g->level(texture,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
 if((uint64_t)(uintptr_t)g->binding.current()!=context){SetLastError(saved);return 0;} /* do not delete in an unverified context */
 if(!g->binding.is_texture(texture)||width!=(GLint)out_width||height!=(GLint)out_height||format!=GL_RGBA8){if(g->binding.is_texture(texture)){g->delete_textures(1,&texture);if(!g->binding.is_texture(texture))memset(out,0,sizeof(*out));}SetLastError(saved);return 0;}
 unsigned char *verified=HeapAlloc(GetProcessHeap(),0,bytes);int exact=0;if(verified){for(size_t i=0;i<bytes;i++)verified[i]=(unsigned char)~pixels[i];g->image(texture,0,GL_RGBA,GL_UNSIGNED_BYTE,(GLsizei)bytes,verified);exact=!memcmp(pixels,verified,bytes);HeapFree(GetProcessHeap(),0,verified);}
 if((uint64_t)(uintptr_t)g->binding.current()!=context){SetLastError(saved);return 0;}
 if(!exact){g->delete_textures(1,&texture);if(!g->binding.is_texture(texture))memset(out,0,sizeof(*out));SetLastError(saved);return 0;}
 *out=(CvLocalTexture){context,group,generation,texture,1};SetLastError(saved);return 1;
}
int CvLocalTextureCreate(const CvLocalTextureGl *g,uint64_t context,uint64_t group,uint64_t generation,CvLocalTexture *out){
 unsigned char pixels[64];for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++){unsigned i=(y*4+x)*4;pixels[i]=(x+y)%2?24:230;pixels[i+1]=(x+y)%2?210:40;pixels[i+2]=220;pixels[i+3]=255;}
 return CvLocalTextureCreatePixels(g,context,group,generation,4,4,pixels,sizeof(pixels),out);
}
int CvLocalTextureDestroy(const CvLocalTextureGl *g,uint64_t context,uint64_t group,uint64_t generation,CvLocalTexture *t){
 DWORD saved=GetLastError();int okay=0;
 if(!g||!g->binding.current||!g->binding.is_texture||!g->delete_textures||!t||!t->live||!t->texture||!context||!group||group!=t->group||generation!=t->generation||(uint64_t)(uintptr_t)g->binding.current()!=context)goto done;
 /* Quiescent verified owner only: a missing object is a stale ownership token,
    not proof that its numeric name was never reused. Never delete that name. */
 if(!g->binding.is_texture(t->texture))goto done;
 g->delete_textures(1,&t->texture);if(g->binding.is_texture(t->texture))goto done;memset(t,0,sizeof(*t));okay=1;
done:SetLastError(saved);return okay;
}
