#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "reset_reader.h"
static _Thread_local unsigned reset_read_failure;
static _Thread_local int reset_last_profile=-1;
unsigned CvResetLastFailureLine(void){return reset_read_failure;}
int CvResetLastProfile(void){return reset_last_profile;}
static int functions(const CvResetGl *g){return g&&g->current&&g->draw_dc&&g->read_dc&&g->integer&&g->doubles&&g->enabled&&g->string&&g->string_i&&g->program_i&&g->active_uniform&&g->uniform_location&&g->uniform_f&&g->attrib_location&&g->attrib_i&&g->attrib_pointer&&g->integer_i&&g->integer64_i&&g->buffer_i64&&g->buffer_i&&g->buffer_bytes;}
static int read_caps(const CvResetGl *g,uint64_t generation,unsigned legacy_creation,CvResetCaps *out){
 DWORD error=GetLastError();int okay=0;reset_read_failure=0;if(!out){reset_read_failure=__LINE__;goto done;}memset(out,0,sizeof(*out));if(!functions(g)||!generation||!g->current()){reset_read_failure=__LINE__;goto done;}
 const char *version=(const char*)g->string(GL_VERSION);unsigned major=0,minor=0;
 if(!version||strnlen(version,128)>=128||sscanf(version,"%u.%u",&major,&minor)!=2||major<4||(major==4&&minor<5)){reset_read_failure=__LINE__;goto done;}
 GLint profile=-1,count=-1,clips=-1;g->integer(GL_CONTEXT_PROFILE_MASK,&profile);reset_last_profile=profile;
 if(legacy_creation>1||(profile!=GL_CONTEXT_COMPATIBILITY_PROFILE_BIT&&profile!=GL_CONTEXT_CORE_PROFILE_BIT&&!(profile==0&&legacy_creation==1))||(profile==GL_CONTEXT_CORE_PROFILE_BIT&&(!g->framebuffer_attachment||legacy_creation))){reset_read_failure=__LINE__;goto done;}
 g->integer(GL_MAX_CLIP_DISTANCES,&clips);if(clips<1||clips>32){reset_read_failure=__LINE__;goto done;}
 g->integer(GL_NUM_EXTENSIONS,&count);if(count<0||count>4096){reset_read_failure=__LINE__;goto done;}unsigned bounds=0,compatibility=0;
 for(GLint i=0;i<count;i++){const char *name=(const char*)g->string_i(GL_EXTENSIONS,(GLuint)i);if(!name||strnlen(name,256)>=256){reset_read_failure=__LINE__;goto done;}if(!strcmp(name,"GL_EXT_depth_bounds_test"))bounds=1;if(!strcmp(name,"GL_ARB_compatibility"))compatibility=1;}
 if(profile==0){GLint flags=-1;g->integer(GL_CONTEXT_FLAGS,&flags);if(!legacy_creation||!compatibility||flags<0||(flags&GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT)){reset_read_failure=__LINE__;goto done;}profile=GL_CONTEXT_COMPATIBILITY_PROFILE_BIT;} /* Effective API class, raw mask remains separately reported. */
 *out=(CvResetCaps){1,major,minor,(uint32_t)profile,bounds,(uint32_t)clips,(uint64_t)(uintptr_t)g->current(),generation};okay=1;
done:SetLastError(error);return okay;
}
int CvResetReadCaps(const CvResetGl *g,uint64_t generation,CvResetCaps *out){return read_caps(g,generation,0,out);}
int CvResetReadCapsObserved(const CvResetGl *g,uint64_t generation,unsigned legacy_creation,CvResetCaps *out){return read_caps(g,generation,legacy_creation,out);}
static int scope_valid(const CvResetGl *g,const CvResetCaps *c,const CvResetScope *s){
 if(!functions(g)||!c||c->abi!=1||(c->profile!=1&&c->profile!=2)||(c->profile==1&&!g->framebuffer_attachment)||c->major<4||(c->major==4&&c->minor<5)||c->depth_bounds>1||c->clip_distances<1||c->clip_distances>32||!s||!s->executable||!s->context||!s->binding_generation||s->conditional_inactive!=1||
    c->context!=s->context||c->generation!=s->executable->identity.context_generation||s->context!=(uint64_t)(uintptr_t)g->current()||
    !s->program_read||s->program_read->mode!=CV_GATE_READ||!s->geometry_read||s->geometry_read->mode!=CV_GATE_READ||s->program_read->gate==s->geometry_read->gate)return 0;
 const CvProgramIdentity *id=&s->executable->identity;
 if(!CvProgramGateMatches(s->program_read,id->share_group,id->program_generation,id->link_generation)||
    !CvProgramGateMatches(s->geometry_read,id->share_group,s->geometry_generation,s->geometry_epoch)||!CvResetSourceSupported(s->executable))return 0;
 HDC dc=g->draw_dc();if(!dc||dc!=g->read_dc())return 0;GLint program=-1;g->integer(GL_CURRENT_PROGRAM,&program);return program>0&&(uint32_t)program==id->program;
}
int CvResetPrepare(const CvResetGl *g,const CvResetCaps *c,const CvResetScope *s,CvResetInterface *out){
 DWORD error=GetLastError();int okay=0;reset_read_failure=0;if(!out){reset_read_failure=__LINE__;goto done;}memset(out,0,sizeof(*out));if(!scope_valid(g,c,s)){reset_read_failure=__LINE__;goto done;}
 GLuint program=s->executable->identity.program;GLint linked=0,count=-1;g->program_i(program,GL_LINK_STATUS,&linked);if(!linked){reset_read_failure=__LINE__;goto done;}
 g->program_i(program,GL_ACTIVE_UNIFORMS,&count);if(count!=2){reset_read_failure=__LINE__;goto done;}unsigned seen=0;
 for(unsigned i=0;i<2;i++){
  char name[128]={0};GLsizei length=-1;GLint size=-1;GLenum type=0;
  g->active_uniform(program,i,sizeof(name),&length,&size,&type,name);
  if(length<1||length>=(GLsizei)sizeof(name)||name[length]||type!=GL_FLOAT_VEC4||size!=4){reset_read_failure=__LINE__;goto done;}
  if(!strcmp(name,"hlslcc_mtx4x4unity_ObjectToWorld[0]")||!strcmp(name,"hlslcc_mtx4x4unity_ObjectToWorld"))seen|=1;
  else if(!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP[0]")||!strcmp(name,"hlslcc_mtx4x4unity_MatrixVP"))seen|=2;
  else {reset_read_failure=__LINE__;goto done;}
 }
 if(seen!=3){reset_read_failure=__LINE__;goto done;}
 for(unsigned i=0;i<4;i++){
  char name[96];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_ObjectToWorld[%u]",i);out->world[i]=g->uniform_location(program,name);
  snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);out->vp[i]=g->uniform_location(program,name);
  if(out->world[i]<0||out->vp[i]<0){reset_read_failure=__LINE__;goto done;}
  for(unsigned j=0;j<i;j++)if(out->world[j]==out->world[i]||out->vp[j]==out->vp[i]){reset_read_failure=__LINE__;goto done;}
 }
 for(unsigned i=0;i<4;i++)for(unsigned j=0;j<4;j++)if(out->world[i]==out->vp[j]){reset_read_failure=__LINE__;goto done;}
 out->position=g->attrib_location(program,"in_POSITION0");GLint max=-1;g->integer(GL_MAX_VERTEX_ATTRIBS,&max);if(out->position<0||out->position>=max){reset_read_failure=__LINE__;goto done;}
 out->executable=*s->executable;out->abi=1;okay=1;
done:if(!okay&&out)memset(out,0,sizeof(*out));SetLastError(error);return okay;
}
static int uniform(const CvResetGl *g,GLuint program,const int locations[4],float out[16]){
 for(unsigned i=0;i<4;i++){float temp[16];for(unsigned j=0;j<16;j++)temp[j]=NAN;g->uniform_f(program,locations[i],temp);
  for(unsigned j=0;j<4;j++)if(!isfinite(temp[j]))return 0;
  for(unsigned j=4;j<16;j++)if(!isnan(temp[j]))return 0;
  memcpy(out+i*4,temp,4*sizeof(float));
 }return 1;
}
int CvResetReadPacket(const CvResetGl *g,const CvResetCaps *c,const CvResetInterface *f,const CvResetScope *scope,GLenum mode,GLsizei count,GLenum type,const void *indices,CvResetPacket *out){
 DWORD error=GetLastError();int okay=0;reset_read_failure=0;CvResetPacket p={0};if(!out){reset_read_failure=__LINE__;goto done;}memset(out,0,sizeof(*out));
 if(!scope_valid(g,c,scope)||!f||f->abi!=1||mode!=GL_TRIANGLES||count!=6||type!=GL_UNSIGNED_SHORT||indices){reset_read_failure=__LINE__;goto done;}
 const CvProgramIdentity *id=&scope->executable->identity,*old=&f->executable.identity;
 if(id->share_group!=old->share_group||id->program!=old->program||id->program_generation!=old->program_generation||id->link_generation!=old->link_generation||
    memcmp(f->executable.vertex,scope->executable->vertex,32)||memcmp(f->executable.fragment,scope->executable->fragment,32)){reset_read_failure=__LINE__;goto done;}
 p.abi=1;p.bytes=sizeof(p);p.id[CR_CONTEXT]=scope->context;p.id[CR_CONTEXT_GENERATION]=id->context_generation;p.id[CR_GROUP]=id->share_group;p.id[CR_PROGRAM_GENERATION]=id->program_generation;p.id[CR_LINK_GENERATION]=id->link_generation;
 p.id[CR_DRAWABLE]=(uint64_t)(uintptr_t)g->draw_dc();p.id[CR_BINDING_GENERATION]=scope->binding_generation;
 memcpy(p.vertex,scope->executable->vertex,32);memcpy(p.fragment,scope->executable->fragment,32);
 int32_t *s=p.state;for(unsigned i=0;i<CR_STATE_COUNT;i++)s[i]=INT_MIN;
#define GET(slot,pname) g->integer(pname,&s[slot])
#define ENABLED(slot,pname) s[slot]=g->enabled(pname)?1:0
 GET(CR_DRAW_FBO,GL_DRAW_FRAMEBUFFER_BINDING);GET(CR_READ_FBO,GL_READ_FRAMEBUFFER_BINDING);if(s[CR_DRAW_FBO]||s[CR_READ_FBO]){reset_read_failure=__LINE__;goto done;}
 if(c->profile==2){GLint render_mode=-1;g->integer(GL_RENDER_MODE,&render_mode);if(render_mode!=GL_RENDER||g->enabled(GL_POLYGON_SMOOTH)){reset_read_failure=__LINE__;goto done;}}
 GET(CR_PROGRAM,GL_CURRENT_PROGRAM);GET(CR_VBO,GL_ARRAY_BUFFER_BINDING);GET(CR_EBO,GL_ELEMENT_ARRAY_BUFFER_BINDING);GET(CR_VAO,GL_VERTEX_ARRAY_BINDING);
 g->integer(GL_VIEWPORT,&s[CR_VX]);g->integer(GL_SCISSOR_BOX,&s[CR_SX]);g->integer(GL_COLOR_WRITEMASK,&s[CR_COLOR_R]);
 ENABLED(CR_SCISSOR,GL_SCISSOR_TEST);ENABLED(CR_DEPTH_TEST,GL_DEPTH_TEST);GET(CR_DEPTH_FUNC,GL_DEPTH_FUNC);GET(CR_DEPTH_WRITE,GL_DEPTH_WRITEMASK);
 if(c->profile==1)g->framebuffer_attachment(GL_DRAW_FRAMEBUFFER,GL_DEPTH,GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,&s[CR_DEPTH_BITS]);else GET(CR_DEPTH_BITS,GL_DEPTH_BITS);
 ENABLED(CR_STENCIL,GL_STENCIL_TEST);GET(CR_STENCIL_FRONT,GL_STENCIL_FUNC);GET(CR_STENCIL_BACK,GL_STENCIL_BACK_FUNC);
 ENABLED(CR_CULL,GL_CULL_FACE);g->integer(GL_POLYGON_MODE,&s[CR_POLYGON_FRONT]);if(c->profile==1)s[CR_POLYGON_BACK]=s[CR_POLYGON_FRONT]; /* Core has one FRONT_AND_BACK mode; compatibility returns two. */
 ENABLED(CR_DISCARD,GL_RASTERIZER_DISCARD);
 ENABLED(CR_DEPTH_CLAMP,GL_DEPTH_CLAMP);s[CR_DEPTH_BOUNDS]=c->depth_bounds?(g->enabled(0x8890)?1:0):0;
 if(c->profile==2){ENABLED(CR_ALPHA_TEST,GL_ALPHA_TEST);ENABLED(CR_STIPPLE,GL_POLYGON_STIPPLE);}else{s[CR_ALPHA_TEST]=s[CR_STIPPLE]=0;} /* Absent in verified core profile. */
 ENABLED(CR_RESTART,GL_PRIMITIVE_RESTART);ENABLED(CR_FIXED_RESTART,GL_PRIMITIVE_RESTART_FIXED_INDEX);
 GET(CR_SAMPLE_BUFFERS,GL_SAMPLE_BUFFERS);ENABLED(CR_ALPHA_COVERAGE,GL_SAMPLE_ALPHA_TO_COVERAGE);ENABLED(CR_SAMPLE_COVERAGE,GL_SAMPLE_COVERAGE);ENABLED(CR_SAMPLE_MASK,GL_SAMPLE_MASK);ENABLED(CR_SAMPLE_SHADING,GL_SAMPLE_SHADING);ENABLED(CR_POLYGON_OFFSET,GL_POLYGON_OFFSET_FILL);
 s[CR_CLIP_MASK]=0;for(unsigned i=0;i<c->clip_distances;i++)if(g->enabled(GL_CLIP_DISTANCE0+i))s[CR_CLIP_MASK]|=(int32_t)(1u<<i);
 GET(CR_CLIP_ORIGIN,GL_CLIP_ORIGIN);GET(CR_CLIP_DEPTH,GL_CLIP_DEPTH_MODE);
 s[CR_ATTRIBUTE]=f->position;
#define ATTR(slot,pname) g->attrib_i((GLuint)f->position,pname,&s[slot])
 ATTR(CR_ATTRIBUTE_ENABLED,GL_VERTEX_ATTRIB_ARRAY_ENABLED);ATTR(CR_ATTRIBUTE_SIZE,GL_VERTEX_ATTRIB_ARRAY_SIZE);ATTR(CR_ATTRIBUTE_TYPE,GL_VERTEX_ATTRIB_ARRAY_TYPE);ATTR(CR_ATTRIBUTE_NORMALIZED,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED);ATTR(CR_ATTRIBUTE_INTEGER,GL_VERTEX_ATTRIB_ARRAY_INTEGER);ATTR(CR_ATTRIBUTE_DIVISOR,GL_VERTEX_ATTRIB_ARRAY_DIVISOR);ATTR(CR_RELATIVE_OFFSET,GL_VERTEX_ATTRIB_RELATIVE_OFFSET);ATTR(CR_BINDING,GL_VERTEX_ATTRIB_BINDING);
 GLint buffer=-1,legacy_stride=-1;g->attrib_i(f->position,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,&buffer);g->attrib_i(f->position,GL_VERTEX_ATTRIB_ARRAY_STRIDE,&legacy_stride);
 if(s[CR_BINDING]!=f->position||s[CR_RELATIVE_OFFSET]||buffer<=0||buffer!=s[CR_VBO]||s[CR_EBO]<=0){reset_read_failure=__LINE__;goto done;}
 g->integer_i(GL_VERTEX_BINDING_STRIDE,(GLuint)s[CR_BINDING],&s[CR_STRIDE]);GLint64 offset=-1;g->integer64_i(GL_VERTEX_BINDING_OFFSET,(GLuint)s[CR_BINDING],&offset);
 GLint divisor=-1,feedback=-1;g->integer_i(GL_VERTEX_BINDING_DIVISOR,(GLuint)s[CR_BINDING],&divisor);g->integer(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);if(divisor||feedback){reset_read_failure=__LINE__;goto done;}
 void *pointer=(void*)(uintptr_t)~(uintptr_t)0;g->attrib_pointer(f->position,GL_VERTEX_ATTRIB_ARRAY_POINTER,&pointer);
 if(offset!=0||pointer||s[CR_STRIDE]<12||s[CR_STRIDE]>1024||(legacy_stride==0?s[CR_STRIDE]!=12:legacy_stride!=s[CR_STRIDE])){reset_read_failure=__LINE__;goto done;}
 s[CR_VERTEX_MAPPED]=s[CR_INDEX_MAPPED]=-1;g->buffer_i(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&s[CR_VERTEX_MAPPED]);g->buffer_i(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_MAPPED,&s[CR_INDEX_MAPPED]);if(s[CR_VERTEX_MAPPED]||s[CR_INDEX_MAPPED]){reset_read_failure=__LINE__;goto done;}
 s[CR_CONDITIONAL_INACTIVE]=(int32_t)scope->conditional_inactive;s[CR_MODE]=(int32_t)mode;s[CR_COUNT]=count;s[CR_TYPE]=(int32_t)type;s[CR_PROFILE]=(int32_t)c->profile;s[CR_MAJOR]=(int32_t)c->major;s[CR_MINOR]=(int32_t)c->minor;
 if(!uniform(g,id->program,f->world,p.matrices)||!uniform(g,id->program,f->vp,p.matrices+16)){reset_read_failure=__LINE__;goto done;}
 GLdouble range[2]={NAN,NAN};g->doubles(GL_DEPTH_RANGE,range);if(range[0]!=0||range[1]!=1){reset_read_failure=__LINE__;goto done;}p.matrices[32]=0;p.matrices[33]=1;
 GLint64 vertex_size=-1,index_size=-1;g->buffer_i64(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&vertex_size);g->buffer_i64(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_SIZE,&index_size);
 size_t bytes=(size_t)s[CR_STRIDE]*3+12;if(vertex_size<(GLint64)bytes||index_size<12||bytes>4096){reset_read_failure=__LINE__;goto done;}
 unsigned char vertices[4096];memset(vertices,0xff,sizeof(vertices));memset(p.indices,0xff,sizeof(p.indices));
 g->buffer_bytes(GL_ARRAY_BUFFER,0,(GLsizeiptr)bytes,vertices);g->buffer_bytes(GL_ELEMENT_ARRAY_BUFFER,0,12,p.indices);
 for(unsigned i=0;i<4;i++)memcpy(p.positions+i*3,vertices+(size_t)i*s[CR_STRIDE],12);
 uint32_t why;if(!CvResetPacketEligible(&p,&why)){
#ifdef CV_RESET_READER_TEST_DIAGNOSTICS
  fprintf(stderr,"OWNED_PACKET_REFUSAL reason=%u state=",why);for(unsigned i=0;i<CR_STATE_COUNT;i++)fprintf(stderr,"%u:%d,",i,p.state[i]);fprintf(stderr,"\n");
#endif
  reset_read_failure=__LINE__;goto done;
 }
 *out=p;okay=1;
done:SetLastError(error);return okay;
#undef GET
#undef ENABLED
#undef ATTR
}
