/* Owned diagnostic transport fixture: no game, GL context or injected process.
   Expected stream was captured from the pre-optimization implementation.
   Hash every emitted record, not just the surviving ring-buffer tail. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "program_audit.h"
uint64_t CvAuditOwnedRelationCalls(void);
enum { CAP=256, STRIDE=128+65536 };
static unsigned char *mapped;
static uint64_t digest=UINT64_C(14695981039346656037),records,draws;
static void projection(float m[16],double degrees){
 memset(m,0,64);double y=1/tan(degrees*3.141592653589793/360);
 m[0]=(float)(y*.75);m[5]=(float)y;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;
}
static void send_draw(CvProgramDiagnostic *d){
 uint64_t before;memcpy(&before,mapped+24,8);CvProgramAuditDraw(d);draws++;
 uint64_t after;memcpy(&after,mapped+24,8);
 if(after==before)return;
 if(after!=before+1){fprintf(stderr,"invalid serial\n");ExitProcess(2);}
 unsigned char record[312];memcpy(record,mapped+64+(size_t)((after-1)%CAP)*STRIDE,sizeof(record));
 memset(record+8,0,8);memset(record+32,0,4); /* wall clock and process ID */
 for(size_t j=0;j<sizeof(record);j++){digest^=record[j];digest*=UINT64_C(1099511628211);}
 records++;
}
static CvProgramDiagnostic diagnostic(unsigned identity){
 CvProgramDiagnostic d;memset(&d,0,sizeof(d));
 d.executable.identity.context_generation=1;d.executable.identity.program_generation=identity;
 d.executable.identity.link_generation=1;d.executable.identity.program=identity+100;
 memset(d.executable.vertex,(int)(identity&255),32);memset(d.executable.fragment,(int)((identity+9)&255),32);
 d.flags=4|8|16|32|64;d.raw_known=1023;d.depth_test=1;d.depth_function=0x203;d.depth_write=1;
 for(unsigned k=0;k<4;k++)d.color[k]=1;
 d.facts.current_viewport[2]=1280;d.facts.current_viewport[3]=720;
 projection(d.facts.scene_vp,60);projection(d.facts.candidate_vp,60);return d;
}
int main(void){
 wchar_t channel[120],name[160];DWORD owner=GetCurrentProcessId();
 swprintf(channel,120,L"Local\\CriesOwnedAudit-%lu",owner);swprintf(name,160,L"%ls-programs",channel);
 HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,64+CAP*STRIDE,name);
 if(!h)return 2;mapped=MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,64+CAP*STRIDE);if(!mapped)return 2;
 uint32_t *head=(uint32_t*)mapped;head[0]=0x43565041;head[1]=1;head[2]=owner;head[3]=CAP;head[4]=STRIDE;
 CvProgramAuditInitialize(channel,owner);
 CvProgramDiagnostic stable[64];for(unsigned i=0;i<64;i++){stable[i]=diagnostic(i+1);send_draw(&stable[i]);}
 uint64_t calls_before=CvAuditOwnedRelationCalls();LARGE_INTEGER frequency,start,end;
 QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start);
 for(unsigned i=0;i<1000000;i++)send_draw(&stable[i%64]);
 QueryPerformanceCounter(&end);uint64_t bench_calls=CvAuditOwnedRelationCalls()-calls_before;
 /* Qualifying lens arriving AFTER identical world draws must still emit. */
 for(unsigned i=0;i<64;i++){
  CvProgramDiagnostic d=stable[i];projection(d.facts.candidate_vp,40);send_draw(&d);send_draw(&d);
  d.depth_write=0;send_draw(&d);d.depth_function=0x207;send_draw(&d);
  d.executable.identity.link_generation++;send_draw(&d);
  d.flags=0;send_draw(&d);d.flags=4|64;send_draw(&d);
 }
 /* Vary category arrival, source relink, invalid cameras and signed zeros.
    Seed is fixed so old/new streams are exactly comparable. */
 uint32_t rng=0x43524945;
 for(unsigned id=65;id<=540;id++){
  CvProgramDiagnostic d=diagnostic(id);
  for(unsigned j=0;j<48;j++){
   rng=rng*1664525u+1013904223u;uint32_t x=rng;
   d.flags=(x>>8)&127;d.depth_write=(int)(x&1);d.depth_function=(x&2)?0x203:0x207;
   projection(d.facts.scene_vp,60);projection(d.facts.candidate_vp,(x&4)?40:60);
   if((x&31)==0)d.facts.candidate_vp[12]=.1f;
   if((x&63)==1)d.facts.candidate_vp[0]=NAN;
   if((x&63)==2)memset(d.facts.candidate_vp,0,64);
   if((x&63)==3){memset(d.facts.scene_vp,0,64);memcpy(d.facts.candidate_vp,d.facts.scene_vp,64);}
   if((x&63)==4){d.facts.scene_vp[12]=-0.f;d.facts.candidate_vp[12]=0.f;}
   if(j==24)d.executable.identity.link_generation++;
   send_draw(&d);send_draw(&d);
  }
 }
 printf("{\"draws\":%llu,\"records\":%llu,\"streamHash\":\"%016llx\",\"relationCalls\":%llu,\"stableDraws\":1000000,\"stableRelationCalls\":%llu,\"stableMilliseconds\":%.4f}\n",
  (unsigned long long)draws,(unsigned long long)records,(unsigned long long)digest,
  (unsigned long long)CvAuditOwnedRelationCalls(),(unsigned long long)bench_calls,
  (end.QuadPart-start.QuadPart)*1000.0/frequency.QuadPart);
 if(draws!=1046208||records!=1934||digest!=UINT64_C(0xd8e1245709ca72a7)){
  fprintf(stderr,"Diagnostic stream differs from pre-optimization reference\n");return 1;
 }
#ifndef CV_AUDIT_REFERENCE
 if(bench_calls!=0){fprintf(stderr,"Redundant stable-world camera math was not skipped\n");return 1;}
#endif
 if(CvProgramAuditTextureRequested()){fprintf(stderr,"Texture capture enabled by default\n");return 1;}
 InterlockedExchange64((volatile LONG64*)(mapped+40),(LONG64)(GetTickCount64()+20000));if(CvProgramAuditTextureRequested()){fprintf(stderr,"Unbounded texture lease accepted\n");return 1;}
 InterlockedExchange64((volatile LONG64*)(mapped+40),(LONG64)(GetTickCount64()+5000));if(!CvProgramAuditTextureRequested()){fprintf(stderr,"Bounded explicit texture lease refused\n");return 1;}
 _Static_assert(offsetof(CvTexturePreview,pixels)==96,"Texture diagnostic wire layout");
 CvTexturePreview texture={0};texture.schema=1;texture.texture=23;texture.program=99;texture.preview_width=2;texture.preview_height=1;texture.bytes=8;for(unsigned i=0;i<8;i++)texture.pixels[i]=(unsigned char)(i+1);
 CvExecutableIdentity executable={0};executable.identity.context_generation=5;uint64_t before;memcpy(&before,mapped+24,8);CvProgramAuditTexture(&executable,&texture);uint64_t after;memcpy(&after,mapped+24,8);unsigned char *record=mapped+64+(size_t)((after-1)%CAP)*STRIDE;uint32_t kind,length;memcpy(&kind,record+16,4);memcpy(&length,record+36,4);
 if(after!=before+1||kind!=8||length!=104||memcmp(record+224,texture.pixels,8)){fprintf(stderr,"Native texture payload differs from managed layout\n");return 1;}
 texture.bytes=9;CvProgramAuditTexture(&executable,&texture);uint64_t rejected;memcpy(&rejected,mapped+24,8);if(rejected!=after){fprintf(stderr,"Malformed preview published\n");return 1;}
 InterlockedExchange64((volatile LONG64*)(mapped+40),0);if(CvProgramAuditTextureRequested()){fprintf(stderr,"Texture capture lease not revoked\n");return 1;}
 _Static_assert(offsetof(CvRenderTrim,executable)==64,"Trim diagnostic wire prefix");CvRenderTrim trim={0};trim.epoch=2;trim.zeroed=7;trim.copy=(CvTrimCopyInfo){11,9,2,0x1234567887654321ull,71,1};trim.parameters=(CvTrimCopyInfo){41,40,1,0x8765432112345678ull,91,1};trim.framebuffer=(CvTrimFramebufferInfo){91,1,0xfedcba9876543210ull,19,1};trim.attachment=(CvTrimAttachmentInfo){3,50,45,1,4,2,2};trim.upload=(CvTrimCopyInfo){101,100,1,0x9876543210abcdefull,81,1};CvProgramAuditTrim(&trim);memcpy(&after,mapped+24,8);record=mapped+64+(size_t)((after-1)%CAP)*STRIDE;memcpy(&kind,record+16,4);memcpy(&length,record+36,4);uint64_t zeroed;memcpy(&zeroed,record+168,8);if(kind!=9||length!=264||zeroed!=7||memcmp(record+192,&trim.copy,40)||memcmp(record+232,&trim.parameters,40)||memcmp(record+272,&trim.framebuffer,32)||memcmp(record+304,&trim.attachment,48)||memcmp(record+352,&trim.upload,40)){fprintf(stderr,"Trim resource wire differs\n");return 1;}
 return 0;
}
