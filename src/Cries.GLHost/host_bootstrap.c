#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "host_bootstrap.h"
static SRWLOCK host_gate=SRWLOCK_INIT;
static CvHostReport host={.abi=1,.read_only=1};
static const wchar_t renderer_path[]=L"C:\\Program Files\\BlueStacks_bgp64\\HD-Opengl-Native.dll";
static const unsigned char renderer_hash[32]={0xf3,0x85,0x89,0x93,0x19,0x62,0x44,0xa2,0x4f,0x55,0x84,0x5a,0xec,0x1e,0x46,0x77,0xf7,0x48,0x8a,0x41,0xd6,0x8f,0x37,0x80,0x72,0x5b,0xc9,0xc4,0x8d,0x12,0xec,0x97};
/* No DllMain work, remote process access, GL writes or driver error consumption.
   Never unload this DLL while any cached forwarded function can still be used. */
int CvHostStart(const unsigned char expected[32]){
 AcquireSRWLockExclusive(&host_gate);
 if(host.stage){ReleaseSRWLockExclusive(&host_gate);return 0;}
 host.stage=1;
 wchar_t path[MAX_PATH];DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
 if(!expected||!length||length>=MAX_PATH||_wcsicmp(path,L"C:\\Program Files\\BlueStacks_bgp64\\HD-Player.exe")||!CvHostFilesMatch(expected))goto refuse;
 host.stage=2;host.gl_before=GetModuleHandleW(L"opengl32.dll")!=NULL;
 host.renderer_preexisting=GetModuleHandleW(L"HD-Opengl-Native.dll")!=NULL;
 if(host.gl_before||host.renderer_preexisting)goto refuse;
 HMODULE renderer=LoadLibraryExW(renderer_path,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
 if(!renderer)goto refuse;
 host.stage=3;host.gl_after_renderer=GetModuleHandleW(L"opengl32.dll")!=NULL;
 if(host.gl_after_renderer)goto refuse;
 /* The binder verifies BOTH exact file hashes before touching an IAT. Starting
    producer loads the OS OpenGL library but does not create a context. Native
    loader workers are not suspended; unexpected context history loses health.
    Module absence here is an observation, NOT an all-thread cold-start proof. */
 if(!CvProducerStart(NULL,0))goto refuse;
 host.stage=4;
 if(!CvHostBindPinned(renderer,renderer_hash,expected)){
  CvImportReport binding={0};CvHostImportsReportGet(&binding,sizeof(binding));
  host.bound=binding.bound;host.patches=binding.patches;host.conflicts=binding.conflicts;
  CvProducerStop();goto refuse;
 }
 CvImportReport binding={0};CvHostImportsReportGet(&binding,sizeof(binding));
 host.bound=binding.bound;host.patches=binding.patches;host.conflicts=binding.conflicts;
 host.stage=5;ReleaseSRWLockExclusive(&host_gate);return 1;
refuse:
 host.error=GetLastError();if(!host.error)host.error=ERROR_INVALID_STATE;
 ReleaseSRWLockExclusive(&host_gate);return 0;
}
int CvHostReportGet(CvHostReport *output,size_t bytes){
 if(!output||bytes!=sizeof(*output))return 0;
 AcquireSRWLockShared(&host_gate);*output=host;ReleaseSRWLockShared(&host_gate);
 return CvProducerReportGet(&output->producer,sizeof(output->producer));
}
_Static_assert(sizeof(CvProducerReport)==104,"Managed producer report layout");
_Static_assert(sizeof(CvHostReport)==152,"Managed host report layout");
