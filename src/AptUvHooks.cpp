#include "AptUvHooks.h"
#include "AptUvPolicy.h"
#include "UvTrace.h"
#include <cstring>
#if !defined(_M_IX86)
#error Requires MSVC Win32
#endif
// Export only diagnostic data (no callable entry point). External reader uses
// the PE export's RVA plus the actual loaded ASI base.
extern "C" {
__declspec(dllexport) constinit undercover::uvtrace::Block HDCS_UV_TRACE_V1=undercover::uvtrace::initial();
}
namespace {
using namespace undercover;
std::uintptr_t resumeAddress = 0x00835982u;
template<class T> T read(const unsigned char* p, unsigned off) noexcept {
    T value{}; std::memcpy(&value,p+off,sizeof(value)); return value;
}
std::uint32_t address(const void* p) noexcept { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
// SEH guards native resource reads; the only writes are to the two verified stack locals.
// This helper has no destructible C++ locals, no allocation and no floating point math.
__declspec(noinline) void __cdecl normalize(const unsigned char* res, unsigned char* stack) noexcept {
    auto& trace=HDCS_UV_TRACE_V1;
    uvtrace::count(trace,uvtrace::entered);
    uvtrace::Row* row=nullptr;
    const unsigned char* d=nullptr;
    apt::Evidence e{};
    __try {
        if(!res){uvtrace::count(trace,uvtrace::nullResource);return;}
        e.vtable=read<std::uint32_t>(res,0);
        if(e.vtable!=0x00C2F110u){uvtrace::count(trace,uvtrace::wrongClass);return;}
        uvtrace::count(trace,uvtrace::expectedClass);
        d=read<const unsigned char*>(res,0x24);
        e.resourceId=read<std::uint32_t>(res,0x1C);
        row=uvtrace::find(trace,e.resourceId);
        if(!d){
            uvtrace::count(trace,uvtrace::missingDescriptor);
            uvtrace::observe(row,uvtrace::noDescriptor,e,address(res),0);
            return;
        }
        // Exactly the same native evidence and UV decision as the profile test.
        e={e.vtable,read<std::uint32_t>(res,0x10),e.resourceId,read<std::uint32_t>(res,0x14),read<std::uint32_t>(res,0x18),
            read<std::uint32_t>(d,0x0C),read<std::uint32_t>(d,0x10),read<std::uint32_t>(d,0x28),
            read<std::uint16_t>(d,0x2C),read<std::uint32_t>(d,0x1C),read<std::uint32_t>(d,0x24),
            read<std::uint8_t>(d,0x32),read<std::uint8_t>(d,0x58),
            read<std::uint32_t>(stack,0x0C),read<std::uint32_t>(stack,0x08),{}};
        if(!row)row=uvtrace::find(trace,e.hash);
        if(!row)uvtrace::count(trace,uvtrace::untracked);
        if(!e.nameLength || e.nameLength>sizeof(e.name)){
            uvtrace::count(trace,uvtrace::invalidName);
            uvtrace::observe(row,uvtrace::badName,e,address(res),address(d));
            return;
        }
        std::memcpy(e.name,d+0x59,e.nameLength);
        const auto fix=apt::correction(e);
        if(!fix.width || !fix.height){
            if(row)uvtrace::observe(row,uvtrace::rejection(*row,e),e,address(res),address(d));
            return;
        }
        const std::uint32_t corrected[2]{fix.height,fix.width};
        std::memcpy(stack+8,corrected,sizeof(corrected));
        uvtrace::observe(row,uvtrace::corrected,e,address(res),address(d));
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        uvtrace::count(trace,uvtrace::exception);
        uvtrace::observe(row,uvtrace::readException,e,address(res),address(d));
    }
}
// ESI=APT resource, original ESP+08/+0C=height/width locals, ST(0) live.
// Save all GPRs/flags and x87/MMX/XMM/MXCSR around the helper. Replay BOTH
// displaced instructions, restoring original stack before native FDIV.
__declspec(naked) void uvDetour() {
    __asm {
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        cld
        lea eax, [ebp+36]
        push eax
        push esi
        call normalize
        add esp, 8
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        fdiv dword ptr [esp+0Ch]
        mov eax, [esi]
        jmp dword ptr [resumeAddress]
    }
}
}
namespace undercover::apt {
native::Result install(HMODULE game, HMODULE self) noexcept {
    const native::Patch patch{0x0083597Cu,6,{0xD8,0x74,0x24,0x0C,0x8B,0x06},reinterpret_cast<std::uintptr_t>(&uvDetour)};
    // Refuse to patch while another thread is inside the normalization function.
    const native::Range range{0x00835910u,0x00835BA0u};
    return native::install(game,self,&patch,1,&range,1);
}
}