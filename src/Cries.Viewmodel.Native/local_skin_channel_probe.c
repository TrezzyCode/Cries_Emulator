#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "local_skin_channel.h"
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
int wmain(int argc,wchar_t **argv){
 CHECK(argc==5);uint32_t owner=(uint32_t)wcstoul(argv[2],NULL,10);uint64_t deadline=_wcstoui64(argv[3],NULL,10);wchar_t name[160];CHECK(swprintf(name,160,L"%ls-local-skin",argv[1])>0);HANDLE mapping=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name);CHECK(mapping);unsigned char *bytes=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,CV_SKIN_HEADER+CV_SKIN_PIXELS);CHECK(bytes);
 CvLocalSkinInitialize(argv[1],owner);CvLocalSkinPixels p={0};SetLastError(0x1717);CHECK(CvLocalSkinCopy(deadline,GetTickCount64(),&p)&&p.width==256&&p.height==256&&p.bytes==CV_SKIN_PIXELS&&GetLastError()==0x1717);uint64_t revision=p.revision;
 FILE *file=_wfopen(argv[4],L"wb");CHECK(file);CHECK(fwrite(p.pixels,1,p.bytes,file)==p.bytes);fclose(file);CHECK(CvLocalSkinReady(revision,deadline,GetTickCount64()));CHECK(!CvLocalSkinReady(revision+1,deadline,GetTickCount64()));CHECK(!CvLocalSkinReady(revision,deadline,deadline));CHECK(!CvLocalSkinReady(revision,deadline+1,GetTickCount64()));CvLocalSkinFree(&p);CHECK(!p.pixels&&!p.revision);
 const unsigned offsets[]={0,4,8,12,16,20,40,44,48,52,56,60};for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);i++){uint32_t *field=(uint32_t*)(bytes+offsets[i]),saved=*field;*field=offsets[i]==16?1:0xffffffff;CHECK(!CvLocalSkinCopy(deadline,GetTickCount64(),&p)&&!p.pixels);*field=saved;}
 unsigned char saved=bytes[CV_SKIN_HEADER+123];bytes[CV_SKIN_HEADER+123]^=1;CHECK(!CvLocalSkinCopy(deadline,GetTickCount64(),&p)&&!p.pixels);bytes[CV_SKIN_HEADER+123]=saved;
 CHECK(CvLocalSkinCopy(deadline,GetTickCount64(),&p));CvLocalSkinFree(&p);CHECK(!CvLocalSkinCopy(deadline,deadline,&p));
 UnmapViewOfFile(bytes);CloseHandle(mapping);printf("{\"passed\":%u,\"scope\":\"Owned C# publisher to actual read-only native pixel snapshot, SHA256, expiry, revision, corruption and header refusal; no game\"}\n",checks);return 0;
}
