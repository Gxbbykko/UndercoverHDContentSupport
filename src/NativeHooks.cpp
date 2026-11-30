#include "NativeHooks.h"
#include <TlHelp32.h>
#include <array>
#include <cstring>
namespace undercover::native {
namespace {
struct Pause {
    struct Entry { HANDLE h{}; bool suspended{}; };
    std::array<Entry,256> entries{}; size_t count{};
    ~Pause(){ for(size_t i=count;i>0;--i){ auto& e=entries[i-1]; if(e.suspended) ResumeThread(e.h); CloseHandle(e.h); } }
    bool acquire(const Range* ranges,size_t n) noexcept {
        HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
        if(snap==INVALID_HANDLE_VALUE) return false;
        THREADENTRY32 e{}; e.dwSize=sizeof(e); bool ok=Thread32First(snap,&e)!=FALSE;
        if(ok) do {
            if(e.th32OwnerProcessID!=GetCurrentProcessId() || e.th32ThreadID==GetCurrentThreadId()) continue;
            if(count==entries.size()){ok=false;break;}
            HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,e.th32ThreadID);
            if(!h){ok=false;break;} entries[count++].h=h;
        } while(Thread32Next(snap,&e));
        if(ok && GetLastError()!=ERROR_NO_MORE_FILES) ok=false;
        CloseHandle(snap); if(!ok) return false;
        for(size_t i=0;i<count;++i){ auto& t=entries[i];
            if(SuspendThread(t.h)==DWORD(-1)) return false; t.suspended=true;
            CONTEXT c{}; c.ContextFlags=CONTEXT_CONTROL;
            if(!GetThreadContext(t.h,&c)) return false;
            for(size_t k=0;k<n;++k) if(c.Eip>=ranges[k].first && c.Eip<ranges[k].end) return false;
        } return true;
    }
};
struct Page { void* address{}; DWORD old{}; bool writable{}; };
}
Result install(HMODULE game, HMODULE self,const Patch* p,size_t n,const Range* ranges,size_t nr) noexcept {
    if(reinterpret_cast<std::uintptr_t>(game)!=0x400000 || !n || n>32 || !IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE)) return Result::refused;
    SYSTEM_INFO si{}; GetSystemInfo(&si); if(!si.dwPageSize) return Result::refused;
    std::array<Page,32> pages{}; size_t np=0;
    std::array<std::array<unsigned char,16>,32> bytes{};
    for(size_t i=0;i<n;++i){
        const auto& s=p[i]; if(s.length<5 || s.length>16 || !s.destination) return Result::refused;
        for(size_t k=0;k<i;++k) if(s.va<p[k].va+p[k].length && p[k].va<s.va+s.length) return Result::refused;
        auto page=s.va/si.dwPageSize*si.dwPageSize;
        if((s.va+s.length-1)/si.dwPageSize!=s.va/si.dwPageSize) return Result::refused;
        size_t k=0; for(;k<np;++k) if(pages[k].address==reinterpret_cast<void*>(page)) break;
        if(k==np) pages[np++].address=reinterpret_cast<void*>(page);
        bytes[i].fill(0x90); bytes[i][0]=0xE9;
        const auto delta=static_cast<uint32_t>(s.destination)-static_cast<uint32_t>(s.va+5);
        std::memcpy(bytes[i].data()+1,&delta,4);
    }
    HMODULE pinned{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(self),&pinned)) return Result::refused;
    Pause pause; if(!pause.acquire(ranges,nr)) return Result::busy;
    for(size_t i=0;i<n;++i){
        MEMORY_BASIC_INFORMATION m{}; auto* a=reinterpret_cast<void*>(p[i].va);
        if(!VirtualQuery(a,&m,sizeof(m)) || m.AllocationBase!=game || m.State!=MEM_COMMIT || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS))) return Result::refused;
        const auto prot=m.Protect&0xff;
        if(prot!=PAGE_EXECUTE_READ && prot!=PAGE_EXECUTE_READWRITE && prot!=PAGE_EXECUTE_WRITECOPY) return Result::refused;
        if(std::memcmp(a,p[i].expected,p[i].length)!=0) return Result::refused;
    }
    bool ok=true; DWORD ignored{};
    for(size_t k=0;k<np;++k){ auto& q=pages[k]; if(!VirtualProtect(q.address,si.dwPageSize,PAGE_EXECUTE_READWRITE,&q.old)){ok=false;break;} q.writable=true; }
    if(!ok){ bool restored=true; for(size_t k=0;k<np;++k) if(pages[k].writable) restored=VirtualProtect(pages[k].address,si.dwPageSize,pages[k].old,&ignored)!=FALSE && restored; return restored?Result::refused:Result::rollbackFailed; }
    for(size_t i=0;i<n;++i) std::memcpy(reinterpret_cast<void*>(p[i].va),bytes[i].data(),p[i].length);
    for(size_t k=0;k<np;++k) ok=(FlushInstructionCache(GetCurrentProcess(),pages[k].address,si.dwPageSize)!=FALSE)&&ok;
    for(size_t k=0;k<np;++k){ auto& q=pages[k]; if(VirtualProtect(q.address,si.dwPageSize,q.old,&ignored)) q.writable=false; else ok=false; }
    if(ok) return Result::installed;
    bool rollback=true;
    for(size_t k=0;k<np;++k){ auto& q=pages[k]; if(!q.writable){q.writable=VirtualProtect(q.address,si.dwPageSize,PAGE_EXECUTE_READWRITE,&ignored)!=FALSE; if(!q.writable) rollback=false;} }
    for(size_t i=0;i<n;++i){ bool writable=false; auto page=p[i].va/si.dwPageSize*si.dwPageSize; for(size_t k=0;k<np;++k) if(pages[k].address==reinterpret_cast<void*>(page)) writable=pages[k].writable; if(writable) std::memcpy(reinterpret_cast<void*>(p[i].va),p[i].expected,p[i].length); else rollback=false; }
    for(size_t k=0;k<np;++k){ auto& q=pages[k]; rollback=(FlushInstructionCache(GetCurrentProcess(),q.address,si.dwPageSize)!=FALSE)&&rollback; if(q.writable) rollback=(VirtualProtect(q.address,si.dwPageSize,q.old,&ignored)!=FALSE)&&rollback; }
    return rollback?Result::rolledBack:Result::rollbackFailed;
}
const char* describe(Result r) noexcept {switch(r){case Result::installed:return "INSTALLED";case Result::busy:return "REFUSED_THREAD_STATE";case Result::refused:return "REFUSED_PROFILE_OR_PROTECTION";case Result::rolledBack:return "ROLLED_BACK";case Result::rollbackFailed:return "ROLLBACK_ERROR_EXIT_GAME";}return "UNKNOWN";}
}