/* TEST-ONLY: compiled solely into separately marked owned-fixture artifacts.
   The baked main-image SHA256/name cannot admit HD-Player or a game renderer.
   No game signature is accepted by this module. Not a deployment policy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <string.h>
#include "producer.h"
#include "owned_application_pin.h"
static SRWLOCK owned_gate=SRWLOCK_INIT;
static CvObservedCatalog owned_catalog[16];static unsigned owned_count;static int frozen;
static const char matrix_name[]="hlslcc_mtx4x4unity_MatrixVP";
static int owned_image(void){
 wchar_t path[MAX_PATH];DWORD size=GetModuleFileNameW(NULL,path,MAX_PATH);if(!size||size>=MAX_PATH)return 0;
 const wchar_t *name=wcsrchr(path,L'\\');if(!name||_wcsicmp(name+1,L"proxy-application-probe.exe"))return 0;
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(file==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE algorithm=NULL;BCRYPT_HASH_HANDLE hash=NULL;int okay=0;
 if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&BCryptCreateHash(algorithm,&hash,NULL,0,NULL,0,0)>=0){
  unsigned char buffer[65536],digest[32];DWORD bytes=0;BOOL read=TRUE;
  do{read=ReadFile(file,buffer,sizeof(buffer),&bytes,NULL);if(!read||!bytes)break;if(BCryptHashData(hash,buffer,bytes,0)<0){read=FALSE;break;}}while(bytes);
  if(read&&BCryptFinishHash(hash,digest,sizeof(digest),0)>=0)okay=!memcmp(digest,owned_image_sha256,32);
 }
 if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);return okay;
}
CV_API int CvProxyOwnedFixtureConfigure(const CvObservedCatalog *catalog,size_t count){
 DWORD saved=GetLastError();int okay=0;if(!catalog||!count||count>16||!owned_image())goto done;
 for(size_t i=0;i<count;i++)if(!catalog[i].matrix_name||strcmp(catalog[i].matrix_name,matrix_name)||catalog[i].transform_accepted!=1||((catalog[i].role&CV_ROLE_BASE_MASK)!=CV_WEAPON&&(catalog[i].role&CV_ROLE_BASE_MASK)!=CV_ARMS)||(catalog[i].role&~(CV_ROLE_BASE_MASK|CV_ROLE_PASS_CAPS)))goto done;
 AcquireSRWLockExclusive(&owned_gate);
 if(!frozen&&!owned_count){for(size_t i=0;i<count;i++){owned_catalog[i]=catalog[i];owned_catalog[i].matrix_name=matrix_name;}owned_count=(unsigned)count;okay=1;}
 ReleaseSRWLockExclusive(&owned_gate);
done:SetLastError(saved);return okay;
}
unsigned CvOwnedFixtureCatalogGet(CvObservedCatalog *out,size_t capacity){
 AcquireSRWLockExclusive(&owned_gate);frozen=1;unsigned n=owned_count;if(!out||capacity<n)n=0;else memcpy(out,owned_catalog,n*sizeof(*out));ReleaseSRWLockExclusive(&owned_gate);return n;
}
int CvOwnedFixtureCatalogAccepted(const CvObservedCatalog *entries,size_t count){
 AcquireSRWLockShared(&owned_gate);int okay=frozen&&owned_count&&count==owned_count&&entries;
 if(okay)for(size_t i=0;i<count;i++)if(memcmp(entries[i].vertex,owned_catalog[i].vertex,32)||memcmp(entries[i].fragment,owned_catalog[i].fragment,32)||entries[i].role!=owned_catalog[i].role||entries[i].transform_accepted!=1||!entries[i].matrix_name||strcmp(entries[i].matrix_name,matrix_name)){okay=0;break;}
 ReleaseSRWLockShared(&owned_gate);return okay;
}
int CvOwnedFixtureAdmitted(void){AcquireSRWLockShared(&owned_gate);int okay=frozen&&owned_count;ReleaseSRWLockShared(&owned_gate);return okay;}
