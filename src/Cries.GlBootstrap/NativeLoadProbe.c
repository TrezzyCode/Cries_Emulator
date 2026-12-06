#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* OWNED isolated child: load the pinned original host DLL once, call NO exports.
   No VM launch, external process access, memory patch, API hook or game input.
   No assertion that a calling-thread check proves all-thread context absence. */
static const wchar_t renderer[]=L"C:\\Program Files\\BlueStacks_bgp64\\HD-Opengl-Native.dll";
static const unsigned char expected[32]={0xf3,0x85,0x89,0x93,0x19,0x62,0x44,0xa2,0x4f,0x55,0x84,0x5a,0xec,0x1e,0x46,0x77,0xf7,0x48,0x8a,0x41,0xd6,0x8f,0x37,0x80,0x72,0x5b,0xc9,0xc4,0x8d,0x12,0xec,0x97};
static LONG WINAPI fault(EXCEPTION_POINTERS *p){fprintf(stderr,"OWNED_NATIVE_LOAD_EXCEPTION code=0x%lx instruction=%p\n",(unsigned long)p->ExceptionRecord->ExceptionCode,p->ExceptionRecord->ExceptionAddress);return EXCEPTION_EXECUTE_HANDLER;}
static int hash_file(unsigned char digest[32]){
 HANDLE file=CreateFileW(renderer,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(file==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;int okay=0;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&BCryptCreateHash(algorithm,&hash,NULL,0,NULL,0,0)>=0){
  unsigned char buffer[65536];DWORD size=0;BOOL read=TRUE;do{read=ReadFile(file,buffer,sizeof(buffer),&size,NULL);if(!read)break;if(size&&BCryptHashData(hash,buffer,size,0)<0){read=FALSE;break;}}while(size);
  if(read&&BCryptFinishHash(hash,digest,32,0)>=0)okay=1;
 }
 if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);return okay;
}
static unsigned threads(void){unsigned n=0;HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);if(snapshot==INVALID_HANDLE_VALUE)return 0;THREADENTRY32 entry={0};entry.dwSize=sizeof(entry);
 if(Thread32First(snapshot,&entry))do{if(entry.th32OwnerProcessID==GetCurrentProcessId())n++;}while(Thread32Next(snapshot,&entry));CloseHandle(snapshot);return n;
}
static int current_context(void){HMODULE gl=GetModuleHandleW(L"opengl32.dll");if(!gl)return 0;typedef HGLRC(WINAPI *Current)(void);Current fn=(Current)(void*)GetProcAddress(gl,"wglGetCurrentContext");return fn&&fn()!=NULL;}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);SetUnhandledExceptionFilter(fault);
 unsigned char digest[32];if(!hash_file(digest)||memcmp(digest,expected,32)){fprintf(stderr,"Pinned original renderer hash mismatch\n");return 2;}
 if(GetModuleHandleW(L"HD-Opengl-Native.dll")){fprintf(stderr,"Renderer already loaded in owned child\n");return 3;}
 unsigned before_threads=threads();int before_gl=GetModuleHandleW(L"opengl32.dll")!=NULL,before_icd=GetModuleHandleW(L"nvoglv64.dll")!=NULL,before_context=current_context();
 printf("LOAD_BEGIN pinned_original=true exports_to_be_called=0\n");
 HMODULE loaded=LoadLibraryExW(renderer,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);DWORD error=loaded?0:GetLastError();
 unsigned after_threads=threads();int after_gl=GetModuleHandleW(L"opengl32.dll")!=NULL,after_icd=GetModuleHandleW(L"nvoglv64.dll")!=NULL,after_context=current_context();
 printf("{\"pinnedHashMatched\":true,\"loaded\":%s,\"loadError\":%lu,\"beforeThreads\":%u,\"afterThreads\":%u,\"beforeOpenGLModule\":%s,\"afterOpenGLModule\":%s,\"beforeNvidiaIcd\":%s,\"afterNvidiaIcd\":%s,\"beforeCallingThreadContext\":%s,\"afterCallingThreadContext\":%s,\"rendererExportsCalled\":0,\"hostIatPatched\":false,\"gameLaunched\":false,\"runtimeInstalled\":false,\"scope\":\"Owned child loaded original renderer only; not all-thread no-context proof\"}\n",loaded?"true":"false",(unsigned long)error,before_threads,after_threads,before_gl?"true":"false",after_gl?"true":"false",before_icd?"true":"false",after_icd?"true":"false",before_context?"true":"false",after_context?"true":"false");
 /* Do not manually unload an unfamiliar module which may own callbacks/threads.
    Let the owned process exit and perform ordinary OS process teardown. */
 return loaded?0:4;
}
