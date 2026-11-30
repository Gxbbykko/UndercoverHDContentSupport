#include "FontHooks.h"
#include "EngineProfile.h"
#include "FontMetrics.h"
#include <TlHelp32.h>
#include <array>
#include <cstring>
#include <cstdint>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Native font bridges require MSVC x86.
#endif
namespace {
using namespace undercover;
// Separate pending height per renderer and per thread. No shared mutable
// scale across renderers; stock/unknown resources reset to unity.
thread_local std::uint32_t pendingA = 1, pendingB = 1;
std::uintptr_t resumeWidthA{}, resumeHeightA{}, resumeWidthB{}, resumeHeightB{};

// Native context is valid at the width sites (the original routine already
// dereferences this descriptor). Guard the additional metadata reads.
struct Atlas { std::uint32_t hash; std::int16_t w, h; };
bool readAtlas(const void* context, Atlas* out) noexcept {
    __try {
        if (!context) return false;
        const auto* descriptor = *reinterpret_cast<const unsigned char* const*>(
            static_cast<const unsigned char*>(context) + engine::descriptorFromFontContext);
        if (!descriptor) return false;
        std::memcpy(&out->hash, descriptor + engine::descriptorHash, 4);
        std::memcpy(&out->w, descriptor + engine::descriptorWidth, 2);
        std::memcpy(&out->h, descriptor + engine::descriptorHeight, 2);
        return out->w > 0 && out->h > 0;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ||
                GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}
std::uint32_t widthFactor(const void* context, std::uint32_t& pending) noexcept {
    pending = 1;
    Atlas a{};
    if (!readAtlas(context, &a)) return fonts::inverseFloatBits(1);
    const auto scale = fonts::fengScale(a.hash, {static_cast<unsigned>(a.w), static_cast<unsigned>(a.h)});
    if (!scale) return fonts::inverseFloatBits(1);
    pending = scale->y;
    return fonts::inverseFloatBits(scale->x);
}
std::uint64_t consumeHeight(std::uint32_t& pending) noexcept {
    const auto bits = fonts::inverseDoubleBits(pending);
    pending = 1;
    return bits;
}
__declspec(noinline) std::uint32_t __cdecl widthA(const void* p) noexcept { return widthFactor(p,pendingA); }
__declspec(noinline) std::uint32_t __cdecl widthB(const void* p) noexcept { return widthFactor(p,pendingB); }
__declspec(noinline) std::uint64_t __cdecl heightA() noexcept { return consumeHeight(pendingA); }
__declspec(noinline) std::uint64_t __cdecl heightB() noexcept { return consumeHeight(pendingB); }

// The bridge saves all general registers, flags, x87, MXCSR and all eight
// XMM registers across C++ calls. EBP holds the original save-frame address;
// FXSAVE needs 16-byte alignment. The reserved slot is not game stack data.
// Replay the exact displaced operations, with the one logical-size correction.

__declspec(naked) void bridgeWidthA() {
    __asm {
        pushfd
        sub esp, 4
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        push ecx
        call widthA
        add esp, 4
        mov [ebp+32], eax
        fxrstor [esp]
        mov esp, ebp
        popad
        cvtsi2ss xmm0, esi
        cmp dword ptr [esp], 3F800000h
        je stockWidthA
        mulss xmm0, dword ptr [esp]
    stockWidthA:
        lea esp, [esp+4]
        popfd
        comiss xmm1, xmm0
        jmp dword ptr [resumeWidthA]
    }
}

__declspec(naked) void bridgeHeightA() {
    __asm {
        pushfd
        sub esp, 8
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        call heightA
        mov [ebp+32], eax
        mov [ebp+36], edx
        fxrstor [esp]
        mov esp, ebp
        popad
        cvtsi2sd xmm3, edx
        cmp dword ptr [esp+4], 3FF00000h
        je stockHeightA
        mulsd xmm3, qword ptr [esp]
    stockHeightA:
        lea esp, [esp+8]
        popfd
        fld dword ptr [esp+48h]
        jmp dword ptr [resumeHeightA]
    }
}

__declspec(naked) void bridgeWidthB() {
    __asm {
        pushfd
        sub esp, 4
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        push ecx
        call widthB
        add esp, 4
        mov [ebp+32], eax
        fxrstor [esp]
        mov esp, ebp
        popad
        cvtsi2ss xmm0, esi
        cmp dword ptr [esp], 3F800000h
        je stockWidthB
        mulss xmm0, dword ptr [esp]
    stockWidthB:
        lea esp, [esp+4]
        popfd
        comiss xmm1, xmm0
        jmp dword ptr [resumeWidthB]
    }
}

__declspec(naked) void bridgeHeightB() {
    __asm {
        pushfd
        sub esp, 8
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        call heightB
        mov [ebp+32], eax
        mov [ebp+36], edx
        fxrstor [esp]
        mov esp, ebp
        popad
        cvtsi2sd xmm7, edx
        cmp dword ptr [esp+4], 3FF00000h
        je stockHeightB
        mulsd xmm7, qword ptr [esp]
    stockHeightB:
        lea esp, [esp+8]
        popfd
        cvtss2sd xmm0, xmm2
        jmp dword ptr [resumeHeightB]
    }
}

// Acquire handles before suspending; no allocations, logging or file I/O
// while other game threads are suspended. Refuse if a thread is inside either
// glyph routine, so a width/height pair cannot straddle hook installation.
class ThreadPause {
    struct Entry { HANDLE handle{}; bool paused{}; };
    std::array<Entry,256> entries{};
    std::size_t count{};
public:
    ~ThreadPause() {
        for (std::size_t i=count; i>0; --i) {
            auto& e=entries[i-1];
            if(e.paused) ResumeThread(e.handle);
            CloseHandle(e.handle);
        }
    }
    bool acquire(std::uintptr_t base) noexcept {
        const HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
        if(snapshot==INVALID_HANDLE_VALUE) return false;
        THREADENTRY32 entry{}; entry.dwSize=sizeof(entry);
        bool ok=Thread32First(snapshot,&entry)!=FALSE;
        if(ok) do {
            if(entry.th32OwnerProcessID!=GetCurrentProcessId() || entry.th32ThreadID==GetCurrentThreadId()) continue;
            if(count==entries.size()) { ok=false; break; }
            const HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,entry.th32ThreadID);
            if(!h) { ok=false; break; }
            entries[count++].handle=h;
        } while(Thread32Next(snapshot,&entry));
        if(ok && GetLastError()!=ERROR_NO_MORE_FILES) ok=false;
        CloseHandle(snapshot);
        if(!ok) return false;
        for(std::size_t i=0;i<count;++i) {
            auto& e=entries[i];
            if(SuspendThread(e.handle)==DWORD(-1)) return false;
            e.paused=true;
            CONTEXT c{}; c.ContextFlags=CONTEXT_CONTROL;
            if(!GetThreadContext(e.handle,&c)) return false;
            // Conservative interval covering both verified native routines.
            if(c.Eip>=base+0x150520 && c.Eip<base+0x150900) return false;
        }
        return true;
    }
};
}
namespace undercover::fonts {
InstallResult install(HMODULE game, HMODULE self) noexcept {
    const auto base=reinterpret_cast<std::uintptr_t>(game);
    if(base!=engine::preferredBase || !IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE)) return InstallResult::refused;
    const std::array<void(*)(),4> bridges{bridgeWidthA,bridgeHeightA,bridgeWidthB,bridgeHeightB};
    std::array<std::uintptr_t*,4> returns{&resumeWidthA,&resumeHeightA,&resumeWidthB,&resumeHeightB};
    std::array<std::array<unsigned char,8>,4> patches{};
    for(std::size_t i=0;i<patches.size();++i) {
        const auto& site=engine::fengSites[i];
        const auto addr=base+site.rva;
        *returns[i]=addr+site.length;
        patches[i].fill(0x90);
        patches[i][0]=0xE9;
        // x86 EIP arithmetic wraps modulo 2^32. Avoid signed overflow.
        const auto rel=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(bridges[i]))-
                       static_cast<std::uint32_t>(addr+5);
        std::memcpy(patches[i].data()+1,&rel,4);
    }
    HMODULE pinned{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(self),&pinned)) return InstallResult::refused;
    ThreadPause pause;
    if(!pause.acquire(base)) return InstallResult::busy;
    const auto first=base+engine::fengSites.front().rva;
    const auto last=base+engine::fengSites.back().rva+engine::fengSites.back().length;
    SYSTEM_INFO si{}; GetSystemInfo(&si);
    if(!si.dwPageSize || first/si.dwPageSize!=(last-1)/si.dwPageSize) return InstallResult::refused;
    MEMORY_BASIC_INFORMATION mbi{};
    if(!VirtualQuery(reinterpret_cast<void*>(first),&mbi,sizeof(mbi)) || mbi.AllocationBase!=game ||
       mbi.State!=MEM_COMMIT || (mbi.Protect&(PAGE_GUARD|PAGE_NOACCESS)) ||
       ((mbi.Protect&0xff)!=PAGE_EXECUTE_READ && (mbi.Protect&0xff)!=PAGE_EXECUTE_READWRITE &&
        (mbi.Protect&0xff)!=PAGE_EXECUTE_WRITECOPY)) return InstallResult::refused;
    for(const auto& s:engine::fengSites) {
        if(std::memcmp(reinterpret_cast<const void*>(base+s.rva),s.original.data(),s.length)!=0)
            return InstallResult::refused;
    }
    auto* start=reinterpret_cast<void*>(first);
    const auto length=last-first;
    DWORD original{};
    if(!VirtualProtect(start,length,PAGE_EXECUTE_READWRITE,&original)) return InstallResult::refused;
    for(std::size_t i=0;i<patches.size();++i) {
        const auto& s=engine::fengSites[i];
        std::memcpy(reinterpret_cast<void*>(base+s.rva),patches[i].data(),s.length);
    }
    DWORD ignored{};
    if(FlushInstructionCache(GetCurrentProcess(),start,length) && VirtualProtect(start,length,original,&ignored))
        return InstallResult::installed;
    // Protection is still writable if restoration failed or was not attempted.
    for(const auto& s:engine::fengSites)
        std::memcpy(reinterpret_cast<void*>(base+s.rva),s.original.data(),s.length);
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),start,length)!=FALSE;
    const bool restored=VirtualProtect(start,length,original,&ignored)!=FALSE;
    return flushed && restored ? InstallResult::rolledBack : InstallResult::rollbackFailed;
}
const char* describe(InstallResult r) noexcept {
    switch(r) {
    case InstallResult::installed: return "INSTALLED";
    case InstallResult::busy: return "REFUSED_THREAD_STATE";
    case InstallResult::refused: return "REFUSED_PROFILE_OR_PROTECTION";
    case InstallResult::rolledBack: return "ROLLED_BACK";
    case InstallResult::rollbackFailed: return "ROLLBACK_ERROR_EXIT_GAME";
    }
    return "UNKNOWN";
}
}