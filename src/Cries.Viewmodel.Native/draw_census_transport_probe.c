#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "program_audit.h"
#include "training_policy.h"
/* Owned transport fixture supplies unused external diagnostic dependencies.
   It loads no GL/renderer module and invokes only the census entry point. */
int CvObserverHash(const void *p,size_t n,unsigned char d[32]){(void)p;(void)n;(void)d;return 0;}
int CvTrainingReplaceVariants(CvObserver *o,const CvObservedCatalog *e,size_t n){(void)o;(void)e;(void)n;return 0;}
int CvResetCacheGetStats(CvResetCache *c,CvResetCacheStats *s,size_t n){(void)c;(void)s;(void)n;return 0;}
unsigned CriesViewmodelForegroundRelation(const float a[16],const float b[16],CvCameraRelation *r){(void)a;(void)b;(void)r;return 99;}
static unsigned passed;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed line %d: %s\n",__LINE__,#x);return 1;}passed++;}while(0)
static double bench(unsigned iterations,const CvExecutableIdentity *identity){LARGE_INTEGER a,b,f;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);for(unsigned i=0;i<iterations;i++)CvProgramAuditCensusDraw(identity,0,4,6,0);QueryPerformanceCounter(&b);return (double)(b.QuadPart-a.QuadPart)*1e9/(double)f.QuadPart/iterations;}
static void sort(double *v){for(unsigned i=0;i<7;i++)for(unsigned j=i+1;j<7;j++)if(v[j]<v[i]){double n=v[i];v[i]=v[j];v[j]=n;}}
int main(int argc,char **argv){
 CHECK(argc==2);wchar_t channel[96],name[128];swprintf(channel,96,L"Local\\CriesCensusProbe-%lu",GetCurrentProcessId());swprintf(name,128,L"%ls-programs",channel);
 HANDLE map=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,64+256*65664,name);CHECK(map!=NULL);
 unsigned char *bytes=MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,0);CHECK(bytes!=NULL);uint32_t *header=(uint32_t*)bytes;header[0]=0x43565041u;header[1]=1;header[2]=GetCurrentProcessId();header[3]=256;header[4]=65664;header[5]=1;
 CvProgramAuditInitialize(channel,GetCurrentProcessId());CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,5,0};e.vertex[0]=1;e.fragment[0]=2;
 CvProgramAuditCensusDraw(&e,0,4,6,0);CHECK(*(uint64_t*)(bytes+24)==0);
 uint64_t deadline=GetTickCount64()+12500;InterlockedExchange64((volatile LONG64*)(bytes+56),(LONG64)deadline);
 for(unsigned i=0;i<1000;i++)CvProgramAuditCensusDraw(&e,0,4,6,0);CvProgramAuditCensusDraw(NULL,0,4,6,0);
 InterlockedExchange64((volatile LONG64*)(bytes+56),0);CvProgramAuditCensusDraw(&e,0,4,6,0);
 uint64_t serial=*(uint64_t*)(bytes+24);CHECK(serial>0);unsigned char *row=bytes+64+(size_t)((serial-1)%256)*65664;CHECK(*(uint32_t*)(row+16)==11&&*(uint32_t*)(row+36)==224);
 CHECK(*(uint32_t*)(row+132)==3&&*(uint64_t*)(row+176)==1001&&*(uint64_t*)(row+184)==1);
 FILE *file=fopen(argv[1],"wb");CHECK(file!=NULL);CHECK(fwrite(row+128,1,224,file)==224);fclose(file);
 CHECK(*(uint64_t*)(bytes+40)==0&&*(uint64_t*)(bytes+48)==0);
#ifdef CV_LOCAL_MATERIAL_PREVIEW
 uint64_t local_counts[6]={3,2,2,1,0,deadline};uint32_t local_state[4]={8,0,0,0};CvProgramAuditLocalMaterial(local_counts,local_state);serial=*(uint64_t*)(bytes+24);row=bytes+64+(size_t)((serial-1)%256)*65664;
 CHECK(*(uint32_t*)(row+16)==13&&*(uint32_t*)(row+36)==64&&!memcmp(row+128,local_counts,48)&&!memcmp(row+176,local_state,16));
 char local_path[32768];CHECK(snprintf(local_path,sizeof(local_path),"%s.local",argv[1])>0);file=fopen(local_path,"wb");CHECK(file!=NULL);CHECK(fwrite(row+128,1,64,file)==64);fclose(file);
#endif
#ifdef CV_LOCAL_SKIN_PACKS
 CvLocalSkinPixels skin={0};skin.revision=1;skin.deadline=deadline;skin.width=skin.height=256;skin.bytes=CV_SKIN_PIXELS;skin.target=1;memset(skin.digest,0xa5,32);memset(skin.pack,0xb6,32);CvProgramAuditLocalSkin(&skin,9,0);serial=*(uint64_t*)(bytes+24);row=bytes+64+(size_t)((serial-1)%256)*65664;
 CHECK(*(uint32_t*)(row+16)==14&&*(uint32_t*)(row+36)==104&&*(uint32_t*)(row+20)==9&&!memcmp(row+168,skin.digest,32));
 char skin_path[32768];CHECK(snprintf(skin_path,sizeof(skin_path),"%s.skin",argv[1])>0);file=fopen(skin_path,"wb");CHECK(file!=NULL);CHECK(fwrite(row+128,1,104,file)==104);fclose(file);
#endif
#ifdef CV_MATERIAL_SAMPLES
 CvMaterialSample material={1,0,0,5,21,3,4,1,deadline,1,3,4,100,1,1,0};
 CvProgramAuditMaterialSample(&e,&material);serial=*(uint64_t*)(bytes+24);row=bytes+64+(size_t)((serial-1)%256)*65664;
 CHECK(*(uint32_t*)(row+16)==12&&*(uint32_t*)(row+36)==96&&!memcmp(row+128,&material,96));
 char material_path[32768];CHECK(snprintf(material_path,sizeof(material_path),"%s.material",argv[1])>0);file=fopen(material_path,"wb");CHECK(file!=NULL);CHECK(fwrite(row+128,1,96,file)==96);fclose(file);
#endif
 double disabled[7],active[7];for(unsigned i=0;i<7;i++)disabled[i]=bench(1000000,&e);
 deadline=GetTickCount64()+12500;InterlockedExchange64((volatile LONG64*)(bytes+56),(LONG64)deadline);
 for(unsigned i=0;i<7;i++)active[i]=bench(1000000,&e);
 InterlockedExchange64((volatile LONG64*)(bytes+56),0);CvProgramAuditCensusDraw(&e,0,4,6,0);sort(disabled);sort(active);
 CHECK(disabled[3]>0&&active[3]>0);
 printf("{\"passed\":%u,\"disabledMedianNsPerCall\":%.3f,\"activeMedianNsPerCall\":%.3f,\"scope\":\"Owned actual native MMF writer and bounded aggregation microbenchmark, not per-frame/game FPS or complete Hook overhead\"}\n",passed,disabled[3],active[3]);
 UnmapViewOfFile(bytes);CloseHandle(map);return 0;
}
