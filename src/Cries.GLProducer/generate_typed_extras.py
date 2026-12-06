"""Generate ABI-typed diagnostic forwarders from pinned compiler declarations.

The input contains observed resolver NAMES only, not signatures or game identity.
Unknown/missing declarations fail compilation; never guess a varargs signature.
Only selected framebuffer-invalidation/2D-copy/parameter/upload wrappers pass their typed target to the
optional resource guard. Arguments/results and GL/game state are preserved.
"""
from pathlib import Path
import json
import sys

root=Path(__file__).parent
profile=json.loads((root/'typed-extra-names.json').read_text(encoding='utf-8'))
names=profile['names']+profile.get('additionalOwnedProbeNames',[])+profile.get('additionalProxyNames',[])
pixel_aliases={
    'wglChoosePixelFormat':'ChoosePixelFormat',
    'wglDescribePixelFormat':'DescribePixelFormat',
    'wglGetPixelFormat':'GetPixelFormat',
    'wglSetPixelFormat':'SetPixelFormat',
}
assert len(names)<448 and len(names)==len(set(names))
for name in names:
    assert name.isascii() and name.isidentifier() and (name.startswith('gl') or name.startswith('wgl'))

prefix=r'''#define WIN32_LEAN_AND_MEAN
#define GL_GLEXT_PROTOTYPES 1
#define WGL_WGLEXT_PROTOTYPES 1
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#include <type_traits>
#include <cstring>

/* ABI is derived from the Khronos declarations shipped by the pinned Zig
   archive, including exact return type, pointer levels and calling convention.
   No dynamic constructors, GL calls in DllMain, exceptions or runtime STL.
   Each invocation is diagnostic-only and preserves original arguments/results.
   Coverage classification is independent of merely resolving this trampoline. */
extern "C" unsigned CvProducerExtraEnter(const char *name,unsigned tag);
extern "C" unsigned CvProducerExtraTargetEnter(const char *name,unsigned tag,unsigned target);
extern "C" void CvProducerExtraLeave(unsigned lease);

static const char *const names[]={NAMES};
template<class F,unsigned Index>struct Forward;
template<unsigned Index>struct TypedTarget {inline static constexpr bool value=false;};
TARGETS
template<class First,class... Rest>static unsigned first_enum(First first,Rest...){return static_cast<unsigned>(first);}
template<unsigned Index,class R,class... Args>
struct Forward<R(APIENTRY*)(Args...),Index>{
 using Fn=R(APIENTRY*)(Args...);
 inline static PVOID volatile original=nullptr;
 static R APIENTRY call(Args... args){
  DWORD entry=GetLastError();unsigned lease;
  if constexpr(TypedTarget<Index>::value)lease=CvProducerExtraTargetEnter(names[Index],64+Index,first_enum(args...));
  else lease=CvProducerExtraEnter(names[Index],64+Index);
  Fn fn=reinterpret_cast<Fn>(InterlockedCompareExchangePointer(&original,nullptr,nullptr));
  SetLastError(entry);
  if constexpr(std::is_void_v<R>){fn(args...);DWORD error=GetLastError();CvProducerExtraLeave(lease);SetLastError(error);}
  else{R result=fn(args...);DWORD error=GetLastError();CvProducerExtraLeave(lease);SetLastError(error);return result;}
 }
 static FARPROC resolve(FARPROC value,int *tag){
  Fn typed=&call;FARPROC wrapper;
  static_assert(sizeof(typed)==sizeof(wrapper),"Windows procedure pointer representation");
  // Erase only for GetProcAddress's return/storage ABI, never for invocation.
  std::memcpy(&wrapper,&typed,sizeof(wrapper));
  *tag=64+Index;if(value==wrapper)return value;
  PVOID previous=InterlockedCompareExchangePointer(&original,reinterpret_cast<PVOID>(value),nullptr);
  if(!previous||previous==reinterpret_cast<PVOID>(value))return wrapper;
  *tag=-1;return value;
 }
};

extern "C" FARPROC CvExtraResolve(const char *name,FARPROC value,int *tag){
 *tag=0;
CASES
 return value;
}
'''
cases=[]
for index,name in enumerate(names):
    # These four OpenGL32/GDI dispatch aliases are not named in Khronos headers.
    # Use the matching documented GDI declaration, not a guessed varargs call.
    # Owned proxy tests exercise the actual OS GDI->WGL alias path and outputs.
    declaration=pixel_aliases.get(name,name)
    cases.append(f' if(!std::strcmp(name,"{name}"))return Forward<decltype(&::{declaration}),{index}>::resolve(value,tag);')
targets='\n'.join(f'template<>struct TypedTarget<{names.index(name)}> {{inline static constexpr bool value=true;}};' for name in ('glInvalidateFramebuffer','glInvalidateSubFramebuffer','glCopyTexSubImage2D','glTexParameterf','glTexParameterfv','glTexParameteri','glTexParameteriv','glTexSubImage2D'))
source=prefix.replace('NAMES',','.join(json.dumps(name) for name in names)).replace('CASES','\n'.join(cases)).replace('TARGETS',targets)
(Path(sys.argv[1]) if len(sys.argv)>1 else root/'typed_extras.cpp').write_text(source,encoding='utf-8')
print(f'Generated {len(names)} diagnostic trampolines using compiler-verified API types')
