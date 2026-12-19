#include "NativeGpuTrace.h"
#include "GpuTrace.h"
#include <cstring>
#if !defined(_M_IX86)
#error Requires MSVC Win32
#endif
extern "C" {
__declspec(dllexport) constinit undercover::gputrace::Block HDCS_GPU_TRACE_V1=undercover::gputrace::initial();
}
namespace {
using namespace undercover;
using Word=gputrace::Word;
struct Registers { Word edi,esi,ebp,esp,ebx,edx,ecx,eax; };
static_assert(sizeof(Registers)==32 && offsetof(Registers,eax)==28);
std::uintptr_t resumeCreate=0x0077C6AAu,resumeLock=0x0077C74Eu,resumeUnlock=0x0077C798u,resumeBind=0x00767517u;
template<class T> T read(const unsigned char* p,unsigned at) noexcept {
    T v{};std::memcpy(&v,p+at,sizeof v);return v;
}
const unsigned char* ptr(Word a) noexcept {return reinterpret_cast<const unsigned char*>(a);}
Word addr(const unsigned char* p) noexcept {return static_cast<Word>(reinterpret_cast<std::uintptr_t>(p));}
bool identity(const unsigned char* d,const gputrace::Row& r) noexcept {
    if(read<Word>(d,0x10)!=0x001A93CFu)return false;
    apt::Evidence e{};e.hash=r.target.id;e.nameLength=read<std::uint8_t>(d,0x58);
    if(!e.nameLength||e.nameLength>sizeof(e.name))return false;
    std::memcpy(e.name,d+0x59,e.nameLength);
    unsigned lo=0,hi=sizeof(apt::registry)/sizeof(apt::registry[0]);
    while(lo<hi){unsigned mid=lo+(hi-lo)/2;if(apt::registry[mid].hash<e.hash)lo=mid+1;else hi=mid;}
    for(unsigned i=lo;i<sizeof(apt::registry)/sizeof(apt::registry[0])&&apt::registry[i].hash==e.hash;++i){
        const auto& x=apt::registry[i];
        if((static_cast<Word>(x.logicalWidth)|(static_cast<Word>(x.logicalHeight)<<16))==r.target.stock&&apt::sameName(e,x.name))return true;
    }
    return false;
}
// Register/stack observations exactly at the verified instructions. All reads
// of native game memory are guarded; no calls into Direct3D and no game writes.
__declspec(noinline) void __cdecl capture(Word stageWord,const Registers* regs,const unsigned char* stack) noexcept {
    if(stageWord>=gputrace::stageCount)return;
    const auto stage=static_cast<gputrace::Stage>(stageWord);
    auto& b=HDCS_GPU_TRACE_V1;
    uvtrace::inc(b.header.entries[stage]);
    gputrace::Row* row=nullptr;
    gputrace::Sample e{};
    __try {
        const auto* d=stage==gputrace::bind?read<const unsigned char*>(stack,0x14):read<const unsigned char*>(ptr(regs->ebp),8);
        if(!d){uvtrace::inc(b.header.untracked[stage]);return;}
        row=gputrace::find(b,read<Word>(d,0x0C));
        if(!row){uvtrace::inc(b.header.untracked[stage]);return;}
        uvtrace::inc(b.header.matched[stage]);
        e.descriptor=addr(d);e.hr=stage==gputrace::bind?0u:regs->eax;
        if(!identity(d,*row)){
            e.flags=gputrace::flag(gputrace::identityMismatch);
            gputrace::observe(row,stage,e);return;
        }
        e.dimensions=read<Word>(d,0x28);e.length=read<Word>(d,0x1C);e.mipZero=read<Word>(d,0x24);
        e.descriptorMips=read<std::uint8_t>(d,0x32);e.primary=read<Word>(d,0x50);
        if(stage==gputrace::bind){
            // Before the actual D3D SetTexture call (cache miss), not its result.
            e.object=regs->eax;e.bindStage=regs->ecx;e.actualDimensions=e.dimensions;
        }else{
            // Original function's local width/height and descriptor loop count.
            e.actualDimensions=(read<Word>(stack,0x24)&65535u)|((read<Word>(stack,0x20)&65535u)<<16);
            e.loopMips=read<Word>(ptr(regs->ebp),0x0C);e.format=regs->ebx;
            if(!gputrace::failed(e.hr)){
                if(stage==gputrace::create){
                    if(regs->esi)e.object=read<Word>(ptr(regs->esi),0);
                }else {
                    Word wrapper=read<Word>(d,0);if(wrapper)e.object=read<Word>(ptr(wrapper),0x10);
                }
            }
            if(stage==gputrace::lock||stage==gputrace::unlock){
                e.level=regs->esi;e.copyBytes=regs->edi;
                if(stage==gputrace::lock){
                    // From lea edx,[esp+34h] after two pushes at 0077C73C:
                    // original ESP+2Ch = D3DLOCKED_RECT.Pitch; +30h = pBits.
                    if(!gputrace::failed(e.hr)){
                        e.pitch=read<Word>(stack,0x2C);e.bits=read<Word>(stack,0x30);
                    }
                    e.zeroed=read<std::uint8_t>(stack,0x17);
                    e.source=read<Word>(stack,0x18);
                }
            }
        }
        gputrace::classify(stage,e);gputrace::observe(row,stage,e);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        uvtrace::inc(b.header.faults[stage]);e.flags|=gputrace::flag(gputrace::readFault);
        gputrace::observe(row,stage,e);
    }
}
// Save flags, all integer registers and x87/MMX/XMM/MXCSR. capture() sees
// the pre-detour register block and original ESP. Then replay displaced ops.
__declspec(naked) void afterCreate() {
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        fninit
        cld
        lea eax,[ebp+36]
        push eax
        push ebp
        push 0
        call capture
        add esp,12
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        xor esi,esi
        cmp dword ptr [ebp+0Ch],esi
        jmp dword ptr [resumeCreate]
    }
}
__declspec(naked) void afterLock() {
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        fninit
        cld
        lea eax,[ebp+36]
        push eax
        push ebp
        push 1
        call capture
        add esp,12
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        cmp byte ptr [esp+17h],0
        push edi
        jmp dword ptr [resumeLock]
    }
}
__declspec(naked) void afterUnlock() {
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        fninit
        cld
        lea eax,[ebp+36]
        push eax
        push ebp
        push 2
        call capture
        add esp,12
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        add dword ptr [esp+1Ch],2
        jmp dword ptr [resumeUnlock]
    }
}
__declspec(naked) void beforeBind() {
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        fninit
        cld
        lea eax,[ebp+36]
        push eax
        push ebp
        push 3
        call capture
        add esp,12
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        mov ecx,[esi+104h]
        jmp dword ptr [resumeBind]
    }
}
struct Check { std::uintptr_t va; unsigned len; unsigned char bytes[16]; };
bool contextsMatch() noexcept {
    // Additional captured surrounding instructions substantiate the stack layout.
    constexpr Check checks[]{
        {0x0077C643u,11,{0x8B,0x45,0x08,0x0F,0xBF,0x78,0x28,0x0F,0xBF,0x70,0x2A}},
        {0x0077C64Eu,8,{0x89,0x7C,0x24,0x24,0x89,0x74,0x24,0x20}},
        {0x0077C68Du,9,{0x6A,0x00,0x83,0xC6,0x10,0x56,0x6A,0x01,0x53}},
        {0x0077C6A0u,5,{0x8B,0x41,0x5C,0xFF,0xD0}},
        {0x0077C738u,16,{0x6A,0x00,0x6A,0x00,0x8D,0x54,0x24,0x34,0x52,0x56,0x50,0x8B,0x41,0x4C,0xFF,0xD0}},
        {0x0077C75Eu,10,{0x8B,0x54,0x24,0x1C,0x8B,0x44,0x24,0x34,0x52,0x50}},
        {0x0077C768u,5,{0xE8,0x9B,0x1B,0x13,0x00}},
        {0x0077C78Cu,7,{0x56,0x50,0x8B,0x42,0x50,0xFF,0xD0}},
        {0x007674E0u,13,{0x8B,0x44,0x24,0x08,0x85,0xC0,0x74,0x07,0x8B,0x00,0x8B,0x40,0x10}},
        {0x00767505u,12,{0x56,0x50,0x89,0x04,0x8D,0x30,0xB8,0xDE,0x00,0x8B,0x32,0x51}},
        {0x00767517u,3,{0x52,0xFF,0xD1}}
    };
    __try {
        for(const auto& c:checks)if(std::memcmp(reinterpret_cast<const void*>(c.va),c.bytes,c.len)!=0)return false;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
namespace undercover::gputrace {
native::Result install(HMODULE game,HMODULE self) noexcept {
    if(reinterpret_cast<std::uintptr_t>(game)!=0x00400000u||!contextsMatch())return native::Result::refused;
    const native::Patch patches[]{
        {0x0077C6A5u,5,{0x33,0xF6,0x39,0x75,0x0C},reinterpret_cast<std::uintptr_t>(&afterCreate)},
        {0x0077C748u,6,{0x80,0x7C,0x24,0x17,0x00,0x57},reinterpret_cast<std::uintptr_t>(&afterLock)},
        {0x0077C793u,5,{0x83,0x44,0x24,0x1C,0x02},reinterpret_cast<std::uintptr_t>(&afterUnlock)},
        {0x00767511u,6,{0x8B,0x8E,0x04,0x01,0x00,0x00},reinterpret_cast<std::uintptr_t>(&beforeBind)}
    };
    const native::Range ranges[]{{0x0077C500u,0x0077C7C9u},{0x007674E0u,0x0076751Eu}};
    return native::install(game,self,patches,4,ranges,2);
}
}