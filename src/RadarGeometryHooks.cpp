#include "RadarGeometryHooks.h"
#include "RadarGeometryPolicy.h"
#include <atomic>
#include <bit>
#include <cstring>

#if !defined(_M_IX86)
#error Requires MSVC Win32
#endif
namespace {
using Word=std::uint32_t;
struct Row {
    Word id, seen, rejected, alreadyLogical, corrected, faults;
    Word oldWidth,oldHeight,newWidth,newHeight,scaleX,scaleY;
    Word badType,missingPayload,missingDescriptor,badMetadata,badName,badGeometry,setterMismatch;
    Word lastType,lastHash,lastPackage,lastDimensions,lastNameLength,lastLength,lastMipZero;
};
struct Trace {
    Word magic,version,size,entries,selectedCaller,otherId,faults,reserved;
    Row rows[2];
};
static_assert(sizeof(Row)==104 && sizeof(Trace)==240);
constexpr Trace initial() noexcept {
    Trace x{}; x.magic=0x32474452u; x.version=2; x.size=sizeof(x);
    x.rows[0].id=undercover::radar::car;
    x.rows[1].id=undercover::radar::helicopter;
    return x;
}
void inc(Word& v) noexcept { std::atomic_ref<Word>(v).fetch_add(1,std::memory_order_relaxed); }
void saveWord(Word& w,Word v) noexcept { std::atomic_ref<Word>(w).store(v,std::memory_order_relaxed); }
void save(Word& w,float v) noexcept { saveWord(w,std::bit_cast<Word>(v)); }
void reject(Row& row,Word& reason) noexcept { inc(reason);inc(row.rejected); }
template<class T> T read(const unsigned char* p,unsigned at) noexcept {
    T v{};std::memcpy(&v,p+at,sizeof(v));return v;
}
using Lookup=const unsigned char* (__cdecl*)(Word,int,int);
using SetSize=void (__cdecl*)(unsigned char*,float,float);
std::uintptr_t resumeAddress=0x005C1B97u;
}
extern "C" {
__declspec(dllexport) constinit Trace HDCS_RADAR_TRACE_V2=initial();
}
namespace {
using namespace undercover::radar;
bool identity(const unsigned char* d,Word id,Row& row) noexcept {
    if(!d){reject(row,row.missingDescriptor);return false;}
    const Word hash=read<Word>(d,0x0C),package=read<Word>(d,0x10),
        dimensions=read<Word>(d,0x28),length=read<Word>(d,0x1C),
        mipZero=read<Word>(d,0x24),nameLength=read<unsigned char>(d,0x58);
    saveWord(row.lastHash,hash);saveWord(row.lastPackage,package);
    saveWord(row.lastDimensions,dimensions);saveWord(row.lastLength,length);
    saveWord(row.lastMipZero,mipZero);saveWord(row.lastNameLength,nameLength);
    if(hash!=id || package!=0x001A93CFu || dimensions!=0x04000400u ||
       length!=1048576u || mipZero!=1048576u){
        reject(row,row.badMetadata);return false;
    }
    const char* name=id==car?"MINIMAP_ICON_CAR":"HELICOPTER_MINIMAP_ICON";
    if(!validNameField(name,reinterpret_cast<const char*>(d+0x59),nameLength)){
        reject(row,row.badName);return false;
    }
    return true;
}
// Receives original ECX and original ESP at radar icon processing entry.
// Guard native reads. Only the known native absolute-size setter may write,
// and only for the two verified 1024x1024 resources from proven radar callers.
__declspec(noinline) void __cdecl adjust(const unsigned char* manager,const unsigned char* stack) noexcept {
    auto& t=HDCS_RADAR_TRACE_V2;
    inc(t.entries);
    Row* row=nullptr;
    __try {
        const Word caller=read<Word>(stack,0);
        if(caller!=aiReturn && caller!=otherCarReturn)return;
        inc(t.selectedCaller);
        auto* sprite=read<unsigned char*>(stack,12);
        if(!manager || !sprite)return;
        const Word id=read<Word>(sprite,0x24);
        if(!selected(id,caller)){inc(t.otherId);return;}
        row=&t.rows[id==car?0:1];
        inc(row->seen);
        const Word type=read<Word>(sprite,0x18);
        saveWord(row->lastType,type);
        if(!bitmapType(type)){reject(*row,row->badType);return;}
        auto* payload=read<const unsigned char*>(sprite,0x2C);
        if(!payload){reject(*row,row->missingPayload);return;}
        // This is the same lookup ABI and flags used by the native dimension
        // accessors. No descriptor or physical texture values are modified.
        const auto* d=reinterpret_cast<Lookup>(0x0053DF50u)(id,1,0);
        if(!identity(d,id,*row))return;
        const float sx=read<float>(manager,0xE8),sy=read<float>(manager,0xEC);
        const float w=read<float>(payload,0x38),h=read<float>(payload,0x3C);
        const auto fix=decide(id,caller,sx,sy,w,h);
        save(row->oldWidth,w);save(row->oldHeight,h);
        save(row->newWidth,fix.width);save(row->newHeight,fix.height);
        save(row->scaleX,sx);save(row->scaleY,sy);
        if(fix.decision==Decision::alreadyLogical){inc(row->alreadyLogical);return;}
        if(fix.decision!=Decision::correct){reject(*row,row->badGeometry);return;}
        // Preserve native dirty-state behavior. No repeated relative division
        // and no changes to the manager, descriptor, UVs or texture allocations.
        reinterpret_cast<SetSize>(0x0054DDC0u)(sprite,fix.width,fix.height);
        if(close(read<float>(payload,0x38),fix.width) &&
           close(read<float>(payload,0x3C),fix.height))inc(row->corrected);
        else reject(*row,row->setterMismatch);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        inc(t.faults);if(row)inc(row->faults);
    }
}
__declspec(naked) void radarDetour(){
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
        push ecx
        call adjust
        add esp,8
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        sub esp,20h
        mov eax,[esp+24h]
        jmp dword ptr [resumeAddress]
    }
}
template<unsigned N> bool signature(std::uintptr_t at,const unsigned char (&bytes)[N]) noexcept {
    unsigned char found[N]{};SIZE_T got{};
    return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(at),found,N,&got)
        && got==N && std::memcmp(found,bytes,N)==0;
}
}
namespace undercover::radar {
native::Result install(HMODULE game,HMODULE self) noexcept {
    if(reinterpret_cast<std::uintptr_t>(game)!=0x00400000u)return native::Result::refused;
    // The following entry points, callers, and stores were captured from the
    // user's exact private executable. Refuse changed code before hooking.
    constexpr unsigned char lookup[]{0xE9,0xDB,0xEF,0xFF,0xFF};
    constexpr unsigned char setter[]{0x8B,0x44,0x24,0x04,0x85,0xC0,0x74,0x43};
    constexpr unsigned char writes[]{0xF3,0x0F,0x11,0x49,0x38,0xF3,0x0F,0x11,0x41,0x3C};
    constexpr unsigned char callA[]{0xE8,0x70,0x4E,0xFF,0xFF};
    constexpr unsigned char callB[]{0xE8,0x2C,0x29,0xFF,0xFF};
    if(!signature(0x0053DF50u,lookup)||!signature(0x0054DDC0u,setter)||
       !signature(0x0054DDFAu,writes)||!signature(0x005CCD1Bu,callA)||
       !signature(0x005CF25Fu,callB))return native::Result::refused;
    const native::Patch patch{0x005C1B90u,7,{0x83,0xEC,0x20,0x8B,0x44,0x24,0x24},
        reinterpret_cast<std::uintptr_t>(&radarDetour)};
    const native::Range range{0x005C1B90u,0x005C1F15u};
    return native::install(game,self,&patch,1,&range,1);
}
}