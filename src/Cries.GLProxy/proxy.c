#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "producer.h"
#include "proxy_exports.h"
/* No DllMain initialization or GL import dependency. Initialization is deferred
   to the first actual exported invocation; a normal call path outside the
   loader lock still needs verification in the real host. Unknown signatures
   are never called from C: export assembly preserves ABI and tail dispatches.
   This module stays pinned while the renderer may retain forwarded pointers. */
static INIT_ONCE initial_once=INIT_ONCE_STATIC_INIT;
static PVOID volatile actual_module;
static FARPROC originals[CV_PROXY_EXPORTS];
static volatile LONG initialized,recording,initial_error,routed;
typedef struct {uint32_t abi,initialized,recording,error,exports,routed;uint64_t original_module;} CvProxyStatus;
CV_API int CvProxyReportGet(CvProxyStatus *out,size_t bytes){
 DWORD error=GetLastError();if(!out||bytes!=sizeof(*out))return 0;
 *out=(CvProxyStatus){1,(uint32_t)InterlockedCompareExchange(&initialized,0,0),(uint32_t)InterlockedCompareExchange(&recording,0,0),
  (uint32_t)InterlockedCompareExchange(&initial_error,0,0),CV_PROXY_EXPORTS,(uint32_t)InterlockedCompareExchange(&routed,0,0),
  (uint64_t)(uintptr_t)InterlockedCompareExchangePointer(&actual_module,NULL,NULL)};
 SetLastError(error);return 1;
}
static BOOL CALLBACK initialize(PINIT_ONCE once,PVOID parameter,PVOID *context){
 (void)once;(void)parameter;(void)context;
 wchar_t path[MAX_PATH],loaded[MAX_PATH];UINT n=GetSystemDirectoryW(path,MAX_PATH);
 if(!n||n+14>=MAX_PATH)goto fail;
 wcscat(path,L"\\opengl32.dll");
 HMODULE original=LoadLibraryExW(path,NULL,LOAD_LIBRARY_SEARCH_SYSTEM32),self=NULL;
 if(!original)goto fail;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)(const void*)&initialize,&self)||self==original)goto fail;
 DWORD size=GetModuleFileNameW(original,loaded,MAX_PATH);if(!size||size>=MAX_PATH||_wcsicmp(path,loaded))goto fail;
 for(unsigned i=0;i<CV_PROXY_EXPORTS;i++){originals[i]=GetProcAddress(original,export_names[i]);if(!originals[i])goto fail;}
 InterlockedExchangePointer(&actual_module,original);
 /* Failure to start observation must preserve normal original rendering. */
#if defined(CV_TRAINING_PREVIEW)
 extern void CvTrainingInitialize(void);extern unsigned CvTrainingCatalog(CvObservedCatalog*,size_t);
 CvTrainingInitialize();CvObservedCatalog catalog[16];unsigned count=CvTrainingCatalog(catalog,16);
 InterlockedExchange(&recording,CvProducerStart(catalog,count)!=0);
#elif defined(CV_OWNED_APPLICATION_FIXTURE)
 extern unsigned CvOwnedFixtureCatalogGet(CvObservedCatalog*,size_t);CvObservedCatalog catalog[16];unsigned count=CvOwnedFixtureCatalogGet(catalog,16);
 InterlockedExchange(&recording,CvProducerStart(catalog,count)!=0);
#else
 InterlockedExchange(&recording,CvProducerStart(NULL,0)!=0);
#endif
 InterlockedExchange(&initialized,1);return TRUE;
fail:
 InterlockedExchange(&initial_error,(LONG)(GetLastError()?GetLastError():ERROR_INVALID_DLL));return TRUE;
}
void *CvProxyResolveExport(unsigned index){
 DWORD error=GetLastError();
 if(index>=CV_PROXY_EXPORTS||!InitOnceExecuteOnce(&initial_once,initialize,NULL,NULL)||!originals[index]||!InterlockedCompareExchange(&initialized,0,0)){
  /* A missing original system export has no ABI-correct generic return. This
     is a loader failure, never a silent null-call or fabricated GL result.
     Owned preflight verifies all exports before any deployment is considered. */
  TerminateProcess(GetCurrentProcess(),ERROR_PROC_NOT_FOUND);return NULL;
 }
 FARPROC original=originals[index];
 FARPROC target=InterlockedCompareExchange(&recording,0,0)?CvProducerResolve(export_names[index],original):original;
 /* The initial cell is its unique lazy stub, not the original function. Lazy
    resolvers may race; each computes the same typed route from the same raw
    system export. Atomic exchange is safe and dispatches original exactly once. */
 InterlockedExchangePointer(&CvProxyDispatch[index],(PVOID)target);InterlockedIncrement(&routed);
 SetLastError(error);return (void*)target;
}
