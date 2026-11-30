#include "MemoryFileHooks.h"
#include "ArchivePolicy.h"
#include <cstring>
#include <cwchar>
#include <cstdio>
#include <cstdint>
#include <iterator>
namespace {
using U=std::uint32_t;
struct Candidate { char path[160]{}; U size{},hash{}; unsigned char identity[0x5C]{}; };
Candidate candidates[8]{};
unsigned count{};
std::uintptr_t resumeLookup=0x006A5A06;
__declspec(naked) void* __cdecl originalLookup(const char*) {
    __asm {
        mov eax,[esp+4]
        push esi
        push edi
        jmp dword ptr [resumeLookup]
    }
}
using undercover::archive::normalize;
bool match(const char* path,const Candidate& c) noexcept {
    if(!path) return false;
    __try { for(unsigned i=0;i<sizeof(c.path);++i){const char v=normalize(path[i]);if(v!=c.path[i])return false;if(!v)return true;} }
    __except(EXCEPTION_EXECUTE_HANDLER){return false;} return false;
}
struct Record { U hash, offset, sizeA, sizeB, pointer; };
bool headerMatches(const unsigned char* p,U size) noexcept {
    U outer{},length{},meta{},version{};
    std::memcpy(&outer,p,4);std::memcpy(&length,p+4,4);
    std::memcpy(&meta,p+0x40,4);std::memcpy(&version,p+0x48,4);
    return size>=0xB0 && outer==0xB3300000u && length==size-8 && meta==0xB3310000u && version==0x33310001u && p[0x54];
}
bool samePackage(const Record& r,const Candidate& c) noexcept {
    if(r.sizeA<0xB0 || !r.pointer)return false;
    __try {
        const auto* p=reinterpret_cast<const unsigned char*>(r.pointer);
        return headerMatches(p,r.sizeA) && std::memcmp(p+0x54,c.identity,sizeof(c.identity))==0;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool recordFields(const void* ptr,Record* r) noexcept {
    if(!ptr)return false;
    __try {std::memcpy(r,ptr,sizeof(*r));return true;} __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
__declspec(noinline) void* __cdecl lookup(const char* filename) noexcept {
    void* found=originalLookup(filename);
    const Candidate* c=nullptr;
    for(unsigned i=0;i<count;++i) if(match(filename,candidates[i])){c=&candidates[i];break;}
    if(!c) return found;
    Record r{};
    if(!recordFields(found,&r)) return found;
    const bool eligible=undercover::archive::shouldFallback(true,c->size,c->hash,r.hash,r.sizeA,r.sizeB,r.pointer);
    const bool bypass=eligible && samePackage(r,*c);
    return bypass?nullptr:found;
}
bool preflight(const wchar_t* root,const wchar_t* relative,Candidate& c) noexcept {
    const size_t len=wcslen(relative);
    if(len<12 || len>=sizeof(c.path))return false;
    for(size_t i=0;i<len;++i){wchar_t v=relative[i];if(v>127 || v<32)return false;c.path[i]=normalize(static_cast<char>(v));}
    c.path[len]=0;
    if(!undercover::archive::allowedPath(c.path))return false;
    c.hash=undercover::archive::filenameHash(c.path);
    for(unsigned i=0;i<count;++i)if(std::strcmp(c.path,candidates[i].path)==0)return false;
    wchar_t file[1024];if(_snwprintf_s(file,std::size(file),_TRUNCATE,L"%ls\\%ls",root,relative)<=0)return false;
    HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};unsigned char header[0xB0]{};DWORD got{};
    bool ok=GetFileSizeEx(f,&size)&&size.QuadPart>=static_cast<LONGLONG>(sizeof(header))&&size.QuadPart<=0x7FFFFFFF&&ReadFile(f,header,sizeof(header),&got,nullptr)&&got==sizeof(header);
    CloseHandle(f);if(!ok || !headerMatches(header,static_cast<U>(size.QuadPart)))return false;
    std::memcpy(c.identity,header+0x54,sizeof(c.identity));c.size=static_cast<U>(size.QuadPart);return true;
}
}
namespace undercover::memoryfile {
unsigned acceptedCount() noexcept {return count;}
const char* listState() noexcept {
    U links[2]{}; SIZE_T bytes{};
    if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(0x00D3C338),links,sizeof(links),&bytes) || bytes!=sizeof(links))return "UNKNOWN";
    if(links[0]==0x00D3C338 && links[1]==0x00D3C338)return "EMPTY";
    if(!links[0] || !links[1])return "UNINITIALIZED_OR_UNKNOWN";
    return "NONEMPTY_OR_UNKNOWN";
}
native::Result install(HMODULE game,HMODULE self,const wchar_t* root,const wchar_t* relatives) noexcept {
    count=0;
    const wchar_t* cur=relatives;
    while(*cur && count<std::size(candidates)){
        const wchar_t* end=std::wcschr(cur,L';');if(!end)end=cur+std::wcslen(cur);
        const wchar_t* next=*end?end+1:end;
        while(cur<end && (*cur==L' '||*cur==L'\t'))++cur;
        while(end>cur && (end[-1]==L' '||end[-1]==L'\t'))--end;
        Candidate c{};wchar_t part[160]{};const auto len=end-cur;
        if(len>0 && len<static_cast<decltype(len)>(std::size(part))){
            std::wmemcpy(part,cur,static_cast<size_t>(len));
            if(preflight(root,part,c)) candidates[count++]=c;
        }
        cur=next;
    }
    if(!count)return native::Result::refused;
    const native::Patch patch{0x006A5A00,6,{0x8B,0x44,0x24,0x04,0x56,0x57},reinterpret_cast<std::uintptr_t>(lookup)};
    const native::Range range{0x006A5A00,0x006A5A4D};
    return native::install(game,self,&patch,1,&range,1);
}
}