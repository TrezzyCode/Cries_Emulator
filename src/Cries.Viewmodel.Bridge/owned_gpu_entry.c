/* OWNED QA library entry, never built into/loaded by the emulator. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
extern int main(int argc,char **argv);
__declspec(dllexport) int WINAPI CvRunOwnedProfileGpu(char *directory){
 char name[]="owned-profile-gpu";char *arguments[]={name,directory,NULL};
 return main(2,arguments);
}
