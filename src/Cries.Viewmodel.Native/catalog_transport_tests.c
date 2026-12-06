#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "program_audit.h"
#include "training_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"transport line %d\n",__LINE__);return 1;}passed++;}while(0)
int main(void){unsigned passed=0;wchar_t channel[100],name[140];DWORD pid=GetCurrentProcessId();swprintf(channel,100,L"Local\\OwnedCatalogTransport-%lu",pid);swprintf(name,140,L"%ls-catalog",channel);HANDLE policy=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,8192,name);unsigned char *catalog=MapViewOfFile(policy,FILE_MAP_ALL_ACCESS,0,0,8192);CHECK(policy&&catalog);uint32_t *h=(uint32_t*)catalog;h[0]=0x43565043u;h[1]=2;h[2]=pid;h[3]=2;h[4]=62;
 for(unsigned i=0;i<62;i++){unsigned char *p=catalog+32+i*72;memset(p,(int)(i+1),64);uint32_t role=CV_WEAPON|(i==61?CV_ROLE_ALLOW_DEPTH_ONLY:0);memcpy(p+64,&role,4);}
 swprintf(name,140,L"%ls-programs",channel);size_t bytes=64+256u*65664u;HANDLE audit=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,(DWORD)bytes,name);unsigned char *buffer=MapViewOfFile(audit,FILE_MAP_ALL_ACCESS,0,0,bytes);CHECK(audit&&buffer);uint32_t *a=(uint32_t*)buffer;a[0]=0x43565041u;a[1]=1;a[2]=pid;a[3]=256;a[4]=65664;
 CvObservedCatalog base[2];CHECK(CvTrainingCatalog(base,2)==2);CvObserver *o=CvObserverCreate(base,2);CHECK(o);CvProgramAuditInitialize(channel,pid);CvProgramCatalogRefresh(o);CvObservedCatalog all[64];CHECK(CvTrainingCatalog(all,64)==64&&all[63].vertex[0]==62&&all[63].role==(CV_WEAPON|CV_ROLE_ALLOW_DEPTH_ONLY));CHECK(*(uint64_t*)(buffer+24)==1);CvProgramAuditSource(9,1,"abc",3);CHECK(*(uint64_t*)(buffer+24)==2);unsigned char *record=buffer+64+65664;CHECK(*(uint32_t*)(record+16)==1&&*(uint32_t*)(record+36)==3&&!memcmp(record+128,"abc",3));
 h[3]=4;h[4]=63;Sleep(105);CvProgramCatalogRefresh(o);CHECK(CvTrainingCatalog(all,64)==64);h[3]=6;h[4]=0;Sleep(105);CvProgramCatalogRefresh(o);CHECK(CvTrainingCatalog(all,64)==2);CvObserverDestroy(o);UnmapViewOfFile(buffer);UnmapViewOfFile(catalog);CloseHandle(audit);CloseHandle(policy);printf("{\"passed\":%u,\"scope\":\"Native schema2 catalog62 and schema1 source audit transport coexist; invalid count rejected and policy revoked\"}\n",passed);return 0;
}
