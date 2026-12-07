#ifndef CV_MESH_CAPTURE_H
#define CV_MESH_CAPTURE_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#define CV_MESH_CAPACITY 2097152u
#define CV_MESH_HEADER 512u
#define CV_MESH_PARTS 8u
enum {CV_MESH_OK=0,CV_MESH_REQUEST=1,CV_MESH_STATE=2,CV_MESH_LAYOUT=3,CV_MESH_BUFFER=4,CV_MESH_BOUNDS=5,CV_MESH_VALUES=6,CV_MESH_OWNER=7};
typedef struct {
 HGLRC(WINAPI *current)(void);void(APIENTRY *integer)(GLenum,GLint*);GLboolean(APIENTRY *enabled)(GLenum);
 PFNGLGETVERTEXATTRIBIVPROC attribute;PFNGLGETINTEGERI_VPROC indexed;PFNGLGETINTEGER64I_VPROC indexed64;
 PFNGLGETNAMEDBUFFERPARAMETERIVPROC buffer_i;PFNGLGETNAMEDBUFFERPARAMETERI64VPROC buffer_i64;PFNGLGETNAMEDBUFFERSUBDATAPROC read;
} CvMeshGl;
typedef struct {uint32_t buffer,type,size,stride,relative,binding;uint64_t offset;} CvMeshAttribute;
typedef struct {uint64_t context;uint32_t program,mode,count,type;uint64_t offset;int32_t first,position,uv;int(*validate)(void*);void *owner;unsigned legacy_creation;} CvMeshRequest;
/* Payload: vertex_count tightly packed float XYZUV records, followed by
   index_count uint32 indices rebased to source_first. Submitted draw space;
   not necessarily an undeformed mesh or a whole assembled weapon. */
typedef struct {uint32_t reason,vao,ebo,vertex_count,index_count,source_first,vertex_bytes,index_bytes;CvMeshAttribute position,uv;unsigned char *payload;int32_t state[6];} CvMeshSnapshot;
/* Layout-only key: identifies submitted buffer ranges within ONE short request.
   Does not promise immutable storage, an undeformed mesh or assembly identity. */
typedef struct {uint64_t context,context_generation,program_generation,link_generation,offset;uint32_t program,vao,ebo,mode,count,type,texture;int32_t first;uint32_t reserved[2];CvMeshAttribute position,uv;} CvMeshKey;
typedef struct {CvMeshKey keys[CV_MESH_PARTS];uint32_t count;uint64_t bytes;} CvMeshSet;
int CvMeshDescribe(const CvMeshGl*,const CvMeshRequest*,CvMeshSnapshot*);
int CvMeshSetContains(const CvMeshSet*,const CvMeshKey*);
int CvMeshSetAdd(CvMeshSet*,const CvMeshKey*,uint32_t bytes);
int CvMeshRead(const CvMeshGl*,const CvMeshRequest*,CvMeshSnapshot*);
void CvMeshFree(CvMeshSnapshot*);
#endif
