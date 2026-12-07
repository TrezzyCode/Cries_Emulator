#include "mesh_channel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int wmain(int argc,wchar_t **argv){
 if(argc!=4)return 2;uint32_t actor=(uint32_t)wcstoul(argv[2],NULL,10);CvMeshChannelInitialize(argv[1],actor);uint64_t deadline=0,request=0;if(!CvMeshChannelRequest(&deadline,&request))return 3;
 CvExecutableIdentity e={0};e.identity.share_group=e.identity.context_generation=e.identity.program_generation=e.identity.link_generation=1;e.identity.program=4;e.vertex[0]=11;e.fragment[0]=22;
 unsigned char bytes[72]={0},digest[32]={33};float vertices[15]={0,0,0,0,0,1,0,0,1,0,0,1,0,0,1};uint32_t indices[3]={0,1,2};memcpy(bytes,vertices,60);memcpy(bytes+60,indices,12);
 CvMeshSnapshot s={0};s.vao=1;s.ebo=2;s.vertex_count=s.index_count=3;s.vertex_bytes=60;s.index_bytes=12;s.payload=bytes;s.position=(CvMeshAttribute){7,GL_FLOAT,3,20,0,0,0};s.uv=(CvMeshAttribute){7,GL_FLOAT,2,20,12,0,0};
 CvMeshRequest draw={0};draw.context=1;draw.program=4;draw.mode=GL_TRIANGLES;draw.count=3;draw.type=GL_UNSIGNED_SHORT;
 s.state[0]=4;s.state[1]=1;s.state[2]=0;s.state[3]=16;s.state[4]=2;
 CvMeshPart part={0};part.ordinal=(uint32_t)wcstoul(argv[3],NULL,10);for(unsigned i=0;i<4;i++)part.object_to_world[i*5]=1;part.object_to_world[12]=2;part.scene=11;part.reset=12;part.draw=13+part.ordinal;
 float st[4]={1,1,0,0};if(!CvMeshChannelReady()||!CvMeshChannelPublish(deadline,request,&e,9,digest,st,&draw,&s,&part))return 4;
 if(CvMeshChannelReady()||CvMeshChannelPublish(deadline,request,&e,9,digest,st,&draw,&s,&part))return 5;return 0;
}
