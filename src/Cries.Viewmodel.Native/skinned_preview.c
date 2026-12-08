#include "skinned_preview.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#endif
#include <math.h>
#include <stddef.h>
#include <string.h>
struct CvSkinPreview {
 HGLRC context;GLuint vao,vertex,index,palette,program;uint32_t bones,indices;GLint projection,color;
 PFNGLCREATEVERTEXARRAYSPROC create_vaos;PFNGLCREATEBUFFERSPROC create_buffers;PFNGLNAMEDBUFFERDATAPROC buffer_data;PFNGLNAMEDBUFFERSUBDATAPROC buffer_subdata;
 PFNGLVERTEXARRAYVERTEXBUFFERPROC vertex_buffer;PFNGLVERTEXARRAYELEMENTBUFFERPROC element_buffer;PFNGLENABLEVERTEXARRAYATTRIBPROC enable_attrib;PFNGLVERTEXARRAYATTRIBFORMATPROC attrib_format;PFNGLVERTEXARRAYATTRIBIFORMATPROC integer_format;PFNGLVERTEXARRAYATTRIBBINDINGPROC attrib_binding;
 PFNGLCREATESHADERPROC create_shader;PFNGLSHADERSOURCEPROC shader_source;PFNGLCOMPILESHADERPROC compile_shader;PFNGLGETSHADERIVPROC shader_integer;PFNGLDELETESHADERPROC delete_shader;
 PFNGLCREATEPROGRAMPROC create_program;PFNGLATTACHSHADERPROC attach;PFNGLLINKPROGRAMPROC link;PFNGLGETPROGRAMIVPROC program_integer;PFNGLDELETEPROGRAMPROC delete_program;
 PFNGLGETUNIFORMLOCATIONPROC uniform_location;PFNGLPROGRAMUNIFORMMATRIX4FVPROC matrix;PFNGLPROGRAMUNIFORM3FVPROC color3;
 PFNGLUSEPROGRAMPROC use;PFNGLBINDVERTEXARRAYPROC bind_vao;PFNGLBINDBUFFERBASEPROC bind_base;PFNGLBINDBUFFERRANGEPROC bind_range;PFNGLBINDBUFFERPROC bind_buffer;
 PFNGLGETINTEGERI_VPROC integer_i;PFNGLGETINTEGER64I_VPROC integer64_i;PFNGLDELETEBUFFERSPROC delete_buffers;PFNGLDELETEVERTEXARRAYSPROC delete_vaos;
};
static int finite_array(const float *p,size_t n,float limit){if(!p)return 0;for(size_t i=0;i<n;i++)if(!isfinite(p[i])||fabsf(p[i])>limit)return 0;return 1;}
int CvSkinMeshValid(const CvSkinVertex *v,uint32_t n,const uint32_t *indices,uint32_t count,uint32_t bones){
 if(!v||!indices||!n||n>CV_SKIN_VERTICES||count<3||count>CV_SKIN_INDICES||count%3||!bones||bones>CV_SKIN_BONES)return 0;
 for(uint32_t i=0;i<n;i++){if(!finite_array(v[i].position,3,1000000)||!finite_array(v[i].normal,3,2))return 0;float sum=0;
  for(unsigned k=0;k<4;k++){float w=v[i].weights[k];if(!isfinite(w)||w<0||w>1||v[i].joints[k]>=bones)return 0;sum+=w;}if(fabsf(sum-1)>.002f)return 0;
 }for(uint32_t i=0;i<count;i++)if(indices[i]>=n)return 0;return 1;
}
int CvSkinPoseValid(const float *matrices,uint32_t bones,const float projection[16]){
 if(!bones||bones>CV_SKIN_BONES||!finite_array(matrices,(size_t)bones*16,1000000)||!finite_array(projection,16,1000000))return 0;
 for(uint32_t i=0;i<bones;i++){const float *m=matrices+i*16;if(fabsf(m[3])>1e-5f||fabsf(m[7])>1e-5f||fabsf(m[11])>1e-5f||fabsf(m[15]-1)>1e-5f)return 0;}return 1;
}
static GLuint shader(CvSkinPreview *p,GLenum type,const char *text){GLuint s=p->create_shader(type);if(!s)return 0;p->shader_source(s,1,&text,NULL);p->compile_shader(s);GLint okay=0;p->shader_integer(s,GL_COMPILE_STATUS,&okay);if(!okay){p->delete_shader(s);return 0;}return s;}
uint32_t CvSkinPreviewBones(const CvSkinPreview *p){return p&&p->context==wglGetCurrentContext()?p->bones:0;}
int CvSkinPreviewDestroy(CvSkinPreview *p){if(!p)return 1;if(p->context!=wglGetCurrentContext())return 0;if(p->program)p->delete_program(p->program);if(p->vao)p->delete_vaos(1,&p->vao);GLuint b[3]={p->vertex,p->index,p->palette};p->delete_buffers(3,b);HeapFree(GetProcessHeap(),0,p);return 1;}
CvSkinPreview *CvSkinPreviewCreate(CvSkinResolve resolve,const CvSkinVertex *vertices,uint32_t n,const uint32_t *indices,uint32_t count,uint32_t bones){
 DWORD saved=GetLastError();CvSkinPreview *p=NULL;if(!resolve||!wglGetCurrentContext()||!CvSkinMeshValid(vertices,n,indices,count,bones))goto done;
 GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);if(major<4||(major==4&&minor<5))goto done;
 p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));if(!p)goto done;p->context=wglGetCurrentContext();p->bones=bones;p->indices=count;
#define GET(field,type,name) p->field=(type)resolve(name);if(!p->field)goto missing
 GET(create_vaos,PFNGLCREATEVERTEXARRAYSPROC,"glCreateVertexArrays");GET(create_buffers,PFNGLCREATEBUFFERSPROC,"glCreateBuffers");GET(buffer_data,PFNGLNAMEDBUFFERDATAPROC,"glNamedBufferData");GET(buffer_subdata,PFNGLNAMEDBUFFERSUBDATAPROC,"glNamedBufferSubData");
 GET(vertex_buffer,PFNGLVERTEXARRAYVERTEXBUFFERPROC,"glVertexArrayVertexBuffer");GET(element_buffer,PFNGLVERTEXARRAYELEMENTBUFFERPROC,"glVertexArrayElementBuffer");GET(enable_attrib,PFNGLENABLEVERTEXARRAYATTRIBPROC,"glEnableVertexArrayAttrib");GET(attrib_format,PFNGLVERTEXARRAYATTRIBFORMATPROC,"glVertexArrayAttribFormat");GET(integer_format,PFNGLVERTEXARRAYATTRIBIFORMATPROC,"glVertexArrayAttribIFormat");GET(attrib_binding,PFNGLVERTEXARRAYATTRIBBINDINGPROC,"glVertexArrayAttribBinding");
 GET(create_shader,PFNGLCREATESHADERPROC,"glCreateShader");GET(shader_source,PFNGLSHADERSOURCEPROC,"glShaderSource");GET(compile_shader,PFNGLCOMPILESHADERPROC,"glCompileShader");GET(shader_integer,PFNGLGETSHADERIVPROC,"glGetShaderiv");GET(delete_shader,PFNGLDELETESHADERPROC,"glDeleteShader");
 GET(create_program,PFNGLCREATEPROGRAMPROC,"glCreateProgram");GET(attach,PFNGLATTACHSHADERPROC,"glAttachShader");GET(link,PFNGLLINKPROGRAMPROC,"glLinkProgram");GET(program_integer,PFNGLGETPROGRAMIVPROC,"glGetProgramiv");GET(delete_program,PFNGLDELETEPROGRAMPROC,"glDeleteProgram");
 GET(uniform_location,PFNGLGETUNIFORMLOCATIONPROC,"glGetUniformLocation");GET(matrix,PFNGLPROGRAMUNIFORMMATRIX4FVPROC,"glProgramUniformMatrix4fv");GET(color3,PFNGLPROGRAMUNIFORM3FVPROC,"glProgramUniform3fv");
 GET(use,PFNGLUSEPROGRAMPROC,"glUseProgram");GET(bind_vao,PFNGLBINDVERTEXARRAYPROC,"glBindVertexArray");GET(bind_base,PFNGLBINDBUFFERBASEPROC,"glBindBufferBase");GET(bind_range,PFNGLBINDBUFFERRANGEPROC,"glBindBufferRange");GET(bind_buffer,PFNGLBINDBUFFERPROC,"glBindBuffer");
 GET(integer_i,PFNGLGETINTEGERI_VPROC,"glGetIntegeri_v");GET(integer64_i,PFNGLGETINTEGER64I_VPROC,"glGetInteger64i_v");GET(delete_buffers,PFNGLDELETEBUFFERSPROC,"glDeleteBuffers");GET(delete_vaos,PFNGLDELETEVERTEXARRAYSPROC,"glDeleteVertexArrays");
#undef GET
 GLint bindings=0,block_size=0;glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS,&bindings);glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE,&block_size);if(bindings<=7||block_size<(GLint)(CV_SKIN_BONES*64))goto fail;
 const char *vs="#version 450\nlayout(location=0)in vec3 position;layout(location=1)in vec3 normal;layout(location=2)in vec4 weights;layout(location=3)in uvec4 joints;layout(std140,binding=7)uniform Skin{mat4 bones[128];};uniform mat4 projection;out vec3 litNormal;void main(){mat4 skin=bones[joints.x]*weights.x+bones[joints.y]*weights.y+bones[joints.z]*weights.z+bones[joints.w]*weights.w;gl_Position=projection*skin*vec4(position,1);litNormal=mat3(skin)*normal;}";
 const char *fs="#version 450\nin vec3 litNormal;uniform vec3 color;out vec4 pixel;void main(){float n=length(litNormal);float light=n>0?abs(dot(litNormal/n,normalize(vec3(.15,.7,-.6)))):0;pixel=vec4(color*(.28+.7*light),1);}";
 GLuint v=shader(p,GL_VERTEX_SHADER,vs),f=shader(p,GL_FRAGMENT_SHADER,fs);if(!v||!f){if(v)p->delete_shader(v);if(f)p->delete_shader(f);goto fail;}p->program=p->create_program();p->attach(p->program,v);p->attach(p->program,f);p->link(p->program);p->delete_shader(v);p->delete_shader(f);GLint linked=0;p->program_integer(p->program,GL_LINK_STATUS,&linked);if(!linked)goto fail;
 p->projection=p->uniform_location(p->program,"projection");p->color=p->uniform_location(p->program,"color");if(p->projection<0||p->color<0)goto fail;
 p->create_vaos(1,&p->vao);GLuint buffers[3]={0};p->create_buffers(3,buffers);p->vertex=buffers[0];p->index=buffers[1];p->palette=buffers[2];if(!p->vao||!p->vertex||!p->index||!p->palette)goto fail;
 p->buffer_data(p->vertex,(GLsizeiptr)n*sizeof(*vertices),vertices,GL_STATIC_DRAW);p->buffer_data(p->index,(GLsizeiptr)count*4,indices,GL_STATIC_DRAW);p->buffer_data(p->palette,CV_SKIN_BONES*64,NULL,GL_DYNAMIC_DRAW);
 p->vertex_buffer(p->vao,0,p->vertex,0,sizeof(CvSkinVertex));p->element_buffer(p->vao,p->index);
 unsigned offsets[4]={offsetof(CvSkinVertex,position),offsetof(CvSkinVertex,normal),offsetof(CvSkinVertex,weights),offsetof(CvSkinVertex,joints)};
 for(unsigned k=0;k<4;k++){p->enable_attrib(p->vao,k);p->attrib_binding(p->vao,k,0);if(k==3)p->integer_format(p->vao,k,4,GL_UNSIGNED_INT,offsets[k]);else p->attrib_format(p->vao,k,k==2?4:3,GL_FLOAT,GL_FALSE,offsets[k]);}goto done;
missing:HeapFree(GetProcessHeap(),0,p);p=NULL;goto done;
fail:CvSkinPreviewDestroy(p);p=NULL;
done:SetLastError(saved);return p;
}
int CvSkinPreviewDrawChecked(CvSkinPreview *p,const float *palette,const float projection[16],const float color[3],CvSkinDrawReport *output){
 DWORD saved=GetLastError();CvSkinDrawReport local={0};CvSkinDrawReport *report=output?output:&local;memset(report,0,sizeof(*report));int okay=0;if(!p||p->context!=wglGetCurrentContext()||!CvSkinPoseValid(palette,p->bones,projection)||!finite_array(color,3,1))goto done;for(unsigned i=0;i<3;i++)if(color[i]<0)goto done;
 GLint feedback=-1;glGetIntegerv(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);if(feedback)goto done;
 GLint program=-1,vao=-1,generic=-1,indexed=-1;GLint64 start=-1,size=-1;glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_UNIFORM_BUFFER_BINDING,&generic);p->integer_i(GL_UNIFORM_BUFFER_BINDING,7,&indexed);p->integer64_i(GL_UNIFORM_BUFFER_START,7,&start);p->integer64_i(GL_UNIFORM_BUFFER_SIZE,7,&size);if(program<0||vao<0||generic<0||indexed<0||start<0||size<0||(size==0&&start!=0))goto done;
 p->buffer_subdata(p->palette,0,(GLsizeiptr)p->bones*64,palette);p->matrix(p->program,p->projection,1,GL_FALSE,projection);p->color3(p->program,p->color,1,color);
 p->use(p->program);p->bind_vao(p->vao);p->bind_base(GL_UNIFORM_BUFFER,7,p->palette);glDrawElements(GL_TRIANGLES,(GLsizei)p->indices,GL_UNSIGNED_INT,NULL);report->drawn=1;
 if(indexed&&size)p->bind_range(GL_UNIFORM_BUFFER,7,(GLuint)indexed,(GLintptr)start,(GLsizeiptr)size);else p->bind_base(GL_UNIFORM_BUFFER,7,(GLuint)indexed);p->bind_buffer(GL_UNIFORM_BUFFER,(GLuint)generic);p->bind_vao((GLuint)vao);p->use((GLuint)program);GLint actual_program=-1,actual_vao=-1,actual_generic=-1,actual_indexed=-1;GLint64 actual_start=-1,actual_size=-1;glGetIntegerv(GL_CURRENT_PROGRAM,&actual_program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&actual_vao);glGetIntegerv(GL_UNIFORM_BUFFER_BINDING,&actual_generic);p->integer_i(GL_UNIFORM_BUFFER_BINDING,7,&actual_indexed);p->integer64_i(GL_UNIFORM_BUFFER_START,7,&actual_start);p->integer64_i(GL_UNIFORM_BUFFER_SIZE,7,&actual_size);report->restored=actual_program==program&&actual_vao==vao&&actual_generic==generic&&actual_indexed==indexed&&actual_start==start&&actual_size==size;okay=report->restored;
done:SetLastError(saved);return okay;
}

int CvSkinPreviewDraw(CvSkinPreview *p,const float *palette,const float projection[16],const float color[3]){return CvSkinPreviewDrawChecked(p,palette,projection,color,NULL);}
