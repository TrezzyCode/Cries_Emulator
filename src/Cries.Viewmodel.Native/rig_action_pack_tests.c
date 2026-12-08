#include "rig_action_pack.h"
#include "observer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static uint32_t blob[4096];static size_t scene_bytes,second_offset;
static void put32(size_t at,uint32_t value){memcpy((unsigned char*)blob+at,&value,4);}
static void put64(size_t at,uint64_t value){memcpy((unsigned char*)blob+at,&value,8);}
static void rehash(unsigned which){size_t record=32+which*64,start=which?second_offset:160;CHECK(CvObserverHash((unsigned char*)blob+start,scene_bytes,(unsigned char*)blob+record+24));}
static size_t fixture(void){
 memset(blob,0,sizeof(blob));const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};unsigned char *s=(unsigned char*)blob+160;
 uint32_t h[8]={0x31534743,1,1,2,720,480,0,0};memcpy(s,h,32);memcpy(s+32,identity,64);uint32_t p[4]={3,3,1,0x9ed8f2};memcpy(s+96,p,16);
 CvSkinVertex v[3]={0};for(unsigned i=0;i<3;i++){v[i].position[0]=(float)i/4;v[i].normal[2]=1;v[i].weights[0]=1;}memcpy(s+112,v,sizeof(v));uint32_t indices[3]={0,1,2};size_t at=112+sizeof(v);memcpy(s+at,indices,12);at+=12;memcpy(s+at,identity,64);memcpy(s+at+64,identity,64);scene_bytes=at+128;
 second_offset=(160+scene_bytes+15)&~(size_t)15;memcpy((unsigned char*)blob+second_offset,s,scene_bytes);size_t bytes=second_offset+scene_bytes;
 put32(0,0x31504b43);put32(4,1);put32(8,2);put32(12,64);put64(16,bytes);
 for(unsigned i=0;i<2;i++){size_t r=32+i*64;put32(r,i+1);put32(r+4,2000);put64(r+8,i?second_offset:160);put32(r+16,(uint32_t)scene_bytes);put32(r+20,i?0:1);rehash(i);}return bytes;
}
static void refused(size_t bytes){CvRigActionPack p,before;memset(&p,0xa5,sizeof(p));before=p;CHECK(!CvRigActionPackDecode(blob,bytes,&p));CHECK(!memcmp(&p,&before,sizeof(p)));}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);size_t bytes=fixture();CvRigActionPack p;CHECK(CvRigActionPackDecode(blob,bytes,&p));CHECK(p.count==2&&CvRigActionFind(&p,1)&&CvRigActionFind(&p,2)&&!CvRigActionFind(&p,3));uint32_t f=99,mask=99;unsigned ended=99;
 CHECK(CvRigActionSample(CvRigActionFind(&p,1),2000,&f,&mask,&ended)&&f==0&&mask==1&&!ended);CHECK(CvRigActionSample(CvRigActionFind(&p,2),2000,&f,&mask,&ended)&&f==1&&mask==1&&ended);CHECK(!CvRigActionSample(NULL,0,&f,&mask,&ended));
 refused(bytes-1);refused(bytes+1);CHECK(!CvRigActionPackDecode((unsigned char*)blob+1,bytes,&p));
 for(unsigned i=0;i<8;i++){uint32_t old=blob[i];blob[i]=UINT32_MAX;refused(bytes);blob[i]=old;}
 for(unsigned i=0;i<32;i++){((unsigned char*)blob)[56+i]^=1;refused(bytes);((unsigned char*)blob)[56+i]^=1;}
 const size_t bad[]={32,36,40,44,48,52,88,92,96,100,104,108,112,116,152,156};
 for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++){uint32_t old;memcpy(&old,(unsigned char*)blob+bad[i],4);put32(bad[i],UINT32_MAX);refused(bytes);put32(bad[i],old);}
 put32(96,1);refused(bytes);put32(96,2);put32(36,0);refused(bytes);put32(36,2000);
 if(second_offset>160+scene_bytes){((unsigned char*)blob)[160+scene_bytes]=1;refused(bytes);((unsigned char*)blob)[160+scene_bytes]=0;}
 CvSkinVertex *v=(CvSkinVertex*)((unsigned char*)blob+second_offset+112);v[1].position[0]+=.1f;rehash(1);refused(bytes);bytes=fixture();
 for(int i=1;i<argc;i++){FILE *file=fopen(argv[i],"rb");CHECK(file);CHECK(!fseek(file,0,SEEK_END));long size=ftell(file);CHECK(size>0&&(unsigned long)size<=CV_RIG_BYTES);rewind(file);void *data=malloc((size_t)size);CHECK(data);CHECK(fread(data,1,(size_t)size,file)==(size_t)size);CHECK(!fclose(file));CHECK(CvRigActionPackDecode(data,(size_t)size,&p));CHECK(p.count==6);for(unsigned id=1;id<=6;id++){const CvRigAction *a=CvRigActionFind(&p,id);CHECK(a);CHECK(CvRigActionSample(a,0,&f,&mask,&ended)&&f==0&&mask&&!ended);CHECK(CvRigActionSample(a,a->duration_ms,&f,&mask,&ended)&&ended==(id!=1));}free(data);}
 printf("{\"rigActionPackChecks\":%u,\"privatePacks\":%d,\"runtimeInstalled\":false,\"gameActionSynchronization\":false}\n",checks,argc-1);return 0;
}
