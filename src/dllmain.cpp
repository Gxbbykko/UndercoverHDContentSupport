#include "Runtime.h"
#if !defined(_M_IX86)
#error This project requires the MSVC Win32 target.
#endif
namespace {
HMODULE selfModule{};
LONG started{};
}
// Requires an ASI loader that invokes InitializeASI outside the loader lock.
#pragma comment(linker,"/EXPORT:InitializeASI=_InitializeASI")
extern "C" void __cdecl InitializeASI() {
    if(selfModule && InterlockedCompareExchange(&started,1,0)==0)
        undercover::runtime::start(selfModule);
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason == DLL_PROCESS_ATTACH) selfModule=module;
    return TRUE;
}