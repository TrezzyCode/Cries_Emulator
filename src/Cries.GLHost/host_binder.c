#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <string.h>
#include "host_bootstrap.h"

/* Separate developer host diagnostic binder. Current process only, fixed original renderer path/hash, exact caller host hash, before producer GL activity. Never compiled into or substituted for the fixture-only QA binder. */
typedef FARPROC(WINAPI *KernelGetFn)(HMODULE,LPCSTR);
static KernelGetFn kernel_get;
static SRWLOCK binder_gate=SRWLOCK_INIT;
typedef struct {PVOID volatile *cell;PVOID before,after;DWORD protection;int installed;} Patch;
static Patch patches[96];static unsigned patch_count;
static CvImportReport report={1,0,0,0,0};
extern int CvProducerAcceptModule(HMODULE module);
static HMODULE gdi_module;
static FARPROC WINAPI import_get(HMODULE module,LPCSTR name){
 FARPROC result=kernel_get(module,name);DWORD error=GetLastError();
 if((uintptr_t)name>65535&&result&&(CvProducerAcceptModule(module)||(module==gdi_module&&!strcmp(name,"SwapBuffers"))))result=CvProducerResolve(name,result);
 SetLastError(error);return result;
}
static int file_hash(const wchar_t *path,unsigned char output[32]){
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(file==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;int okay=0;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&BCryptCreateHash(algorithm,&hash,NULL,0,NULL,0,0)>=0){
  unsigned char buffer[65536];DWORD size=0;BOOL read=TRUE;
  do{read=ReadFile(file,buffer,sizeof(buffer),&size,NULL);if(!read)break;if(size&&BCryptHashData(hash,buffer,size,0)<0){read=FALSE;break;}}while(size);
  if(read&&BCryptFinishHash(hash,output,32,0)>=0)okay=1;
 }
 if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);return okay;
}
int CvHostFilesMatch(const unsigned char expected[32]){
 if(!expected)return 0;
 wchar_t path[MAX_PATH];unsigned char digest[32];DWORD size=GetModuleFileNameW(NULL,path,MAX_PATH);
 if(!size||size>=MAX_PATH||_wcsicmp(path,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Player.exe")||!file_hash(path,digest)||memcmp(digest,expected,32))return 0;
 const unsigned char pinned[32]={0xf3,0x85,0x89,0x93,0x19,0x62,0x44,0xa2,0x4f,0x55,0x84,0x5a,0xec,0x1e,0x46,0x77,0xf7,0x48,0x8a,0x41,0xd6,0x8f,0x37,0x80,0x72,0x5b,0xc9,0xc4,0x8d,0x12,0xec,0x97};
 return file_hash(L"C:\\Program Files\\BlueStacks_bgp64\\HD-Opengl-Native.dll",digest)&&!memcmp(digest,pinned,32);
}
static int range(DWORD rva,size_t bytes,DWORD size){return rva<size&&bytes<=size-rva;}
static int replace(Patch *patch,PVOID expected,PVOID value){
 DWORD old=0;if(!VirtualProtect((void*)patch->cell,sizeof(PVOID),PAGE_READWRITE,&old))return 0;
 PVOID before=InterlockedCompareExchangePointer(patch->cell,value,expected);
 if(before==expected)patch->installed=value==patch->after;
 DWORD desired=patch->protection?patch->protection:old;
 DWORD ignored=0;BOOL restored=VirtualProtect((void*)patch->cell,sizeof(PVOID),desired,&ignored);
 if(!restored){patch->protection=desired;report.conflicts++;return 0;}patch->protection=0;
 return before==expected;
}
static int revert(void){int okay=1;
 for(unsigned i=patch_count;i>0;i--){Patch *p=&patches[i-1];
  if(p->installed&&!replace(p,p->after,p->before)){report.conflicts++;okay=0;}
  if(!p->installed&&p->protection){DWORD ignored=0;if(!VirtualProtect((void*)p->cell,sizeof(PVOID),p->protection,&ignored)){report.conflicts++;okay=0;}else p->protection=0;}
 }
 if(okay){patch_count=0;report.bound=0;report.patches=0;}else{report.bound=1;report.patches=patch_count;}return okay;
}
int CvHostBindPinned(HMODULE target,const unsigned char expected[32],const unsigned char host_expected[32]){
 if(!target||!expected||!host_expected||target==GetModuleHandleW(NULL))return 0;
 wchar_t host_path[MAX_PATH]; unsigned char host_actual[32];
 DWORD host_length=GetModuleFileNameW(NULL,host_path,MAX_PATH);
 if(!host_length||host_length>=MAX_PATH||_wcsicmp(host_path,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Player.exe")||!file_hash(host_path,host_actual)||memcmp(host_actual,host_expected,32))return 0;
 wchar_t path[MAX_PATH];DWORD length=GetModuleFileNameW(target,path,MAX_PATH);if(!length||length>=MAX_PATH)return 0;
 const wchar_t *base=wcsrchr(path,L'\\');base=base?base+1:path;if(_wcsicmp(base,L"HD-Opengl-Native.dll")||_wcsicmp(path,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Opengl-Native.dll"))return 0;
 const unsigned char pinned[32]={0xf3,0x85,0x89,0x93,0x19,0x62,0x44,0xa2,0x4f,0x55,0x84,0x5a,0xec,0x1e,0x46,0x77,0xf7,0x48,0x8a,0x41,0xd6,0x8f,0x37,0x80,0x72,0x5b,0xc9,0xc4,0x8d,0x12,0xec,0x97};
 if(memcmp(expected,pinned,32))return 0;
 unsigned char actual[32];if(!file_hash(path,actual)||memcmp(actual,expected,32))return 0;
 CvProducerReport producer;if(!CvProducerReportGet(&producer,sizeof(producer))||!producer.recording||producer.calls||producer.created_contexts||producer.history_lost)return 0;
 AcquireSRWLockExclusive(&binder_gate);if(report.bound||patch_count){ReleaseSRWLockExclusive(&binder_gate);return 0;}
 unsigned char *image=(unsigned char*)target;IMAGE_DOS_HEADER *dos=(IMAGE_DOS_HEADER*)image;
 if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<64||dos->e_lfanew>1024*1024){ReleaseSRWLockExclusive(&binder_gate);return 0;}
 IMAGE_NT_HEADERS64 *nt=(IMAGE_NT_HEADERS64*)(image+dos->e_lfanew);if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC){ReleaseSRWLockExclusive(&binder_gate);return 0;}
 DWORD size=nt->OptionalHeader.SizeOfImage;IMAGE_DATA_DIRECTORY directory=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
 if(!range(directory.VirtualAddress,directory.Size,size)){ReleaseSRWLockExclusive(&binder_gate);return 0;}
 kernel_get=(KernelGetFn)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetProcAddress");if(!kernel_get){ReleaseSRWLockExclusive(&binder_gate);return 0;}
 gdi_module=GetModuleHandleW(L"gdi32.dll");
 IMAGE_IMPORT_DESCRIPTOR *imports=(IMAGE_IMPORT_DESCRIPTOR*)(image+directory.VirtualAddress);int found_get=0;
 for(unsigned n=0;n<directory.Size/sizeof(*imports)&&imports[n].Name;n++){
  IMAGE_IMPORT_DESCRIPTOR *entry=&imports[n];if(!range(entry->Name,1,size)||!memchr(image+entry->Name,0,size-entry->Name))goto invalid;
  const char *module=(const char*)image+entry->Name;int kernel=!_stricmp(module,"KERNEL32.dll"),gl=!_stricmp(module,"OPENGL32.dll"),gdi=!_stricmp(module,"GDI32.dll");if(!kernel&&!gl&&!gdi)continue;
  if(!entry->OriginalFirstThunk)goto invalid;
  for(unsigned index=0;;index++){
   uint64_t lookup_rva=(uint64_t)entry->OriginalFirstThunk+index*sizeof(IMAGE_THUNK_DATA64),cell_rva=(uint64_t)entry->FirstThunk+index*sizeof(IMAGE_THUNK_DATA64);
   if(lookup_rva>MAXDWORD||cell_rva>MAXDWORD||!range((DWORD)lookup_rva,8,size)||!range((DWORD)cell_rva,8,size))goto invalid;
   IMAGE_THUNK_DATA64 *lookup=(IMAGE_THUNK_DATA64*)(image+(DWORD)lookup_rva);if(!lookup->u1.AddressOfData)break;if(IMAGE_SNAP_BY_ORDINAL64(lookup->u1.Ordinal))continue;
   uint64_t name_rva=lookup->u1.AddressOfData+2;if(name_rva>MAXDWORD||!range((DWORD)name_rva,1,size)||!memchr(image+(DWORD)name_rva,0,size-(DWORD)name_rva))goto invalid;
   /* Reading an IAT cell must not issue CMPXCHG: even a failed comparison is
      a write-class instruction and faults on read-only image pages. Aligned
      volatile pointer reads are sufficient here; mutation uses protected CAS. */
   const char *name=(const char*)image+(DWORD)name_rva;PVOID volatile *cell=(PVOID volatile*)(image+(DWORD)cell_rva);PVOID original=*cell,replacement=NULL;
   if(kernel&&!strcmp(name,"GetProcAddress")){if(original!=(PVOID)kernel_get)goto invalid;replacement=(void*)import_get;found_get=1;}
   else if(gl){replacement=(PVOID)CvProducerResolve(name,(FARPROC)original);}
   else if(gdi&&!strcmp(name,"SwapBuffers")){replacement=(PVOID)CvProducerResolve(name,(FARPROC)original);}
   if(replacement&&replacement!=original){if(patch_count==96)goto invalid;patches[patch_count++]=(Patch){cell,original,replacement,0,0};}
  }
 }
 if(!found_get||patch_count!=2)goto invalid;
 for(unsigned i=0;i<patch_count;i++)if(!replace(&patches[i],patches[i].before,patches[i].after)){
  unsigned planned=patch_count;patch_count=i+1;revert();if(!patch_count)memset(patches,0,planned*sizeof(*patches));ReleaseSRWLockExclusive(&binder_gate);return 0;
 }
 report.bound=1;report.patches=patch_count;ReleaseSRWLockExclusive(&binder_gate);return 1;
invalid:
 patch_count=0;memset(patches,0,sizeof(patches));ReleaseSRWLockExclusive(&binder_gate);return 0;
}
int CvHostUnbindPinned(void){AcquireSRWLockExclusive(&binder_gate);int okay=revert();ReleaseSRWLockExclusive(&binder_gate);return okay;}
int CvHostImportsReportGet(CvImportReport *output,size_t bytes){if(!output||bytes!=sizeof(*output))return 0;AcquireSRWLockShared(&binder_gate);*output=report;ReleaseSRWLockShared(&binder_gate);return 1;}
