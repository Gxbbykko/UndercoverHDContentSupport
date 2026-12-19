#pragma once
#include "PoolPolicy.h"
#include <windows.h>
#include <array>
#include <cstring>
#include <string_view>

namespace undercover::pool {
enum class Result { disabled, unsupported, signatureMismatch, configMismatch, alreadyConfigured,
    tooLate, readFailed, protectFailed, changedByOther, applied, appliedCheckLive, rollbackFailed };
struct Report {
    Result result = Result::readFailed;
    std::uint32_t initFlag = 0xFFFFFFFFu, manager = 0xFFFFFFFFu, liveBytes = 0;
    bool wrote = false;
};
inline const char* describe(Result r) noexcept {
    switch (r) {
    case Result::disabled: return "DISABLED";
    case Result::unsupported: return "UNSUPPORTED_PROFILE";
    case Result::signatureMismatch: return "SIGNATURE_MISMATCH";
    case Result::configMismatch: return "CONFIG_MISMATCH";
    case Result::alreadyConfigured: return "ALREADY_CONFIGURED_VERIFY_LIVE";
    case Result::tooLate: return "TOO_LATE_POOL_ALREADY_INITIALIZED";
    case Result::readFailed: return "READ_FAILED";
    case Result::protectFailed: return "PROTECTION_FAILED_UNCHANGED";
    case Result::changedByOther: return "CONFIG_CHANGED_BY_OTHER";
    case Result::applied: return "CONFIG_APPLIED_VERIFY_LIVE";
    case Result::appliedCheckLive: return "CONFIG_APPLIED_INIT_STARTED_VERIFY_LIVE";
    case Result::rollbackFailed: return "PROTECTION_OR_ROLLBACK_ERROR_EXIT_GAME";
    }
    return "UNKNOWN";
}
inline bool read(std::uintptr_t address, void* dest, SIZE_T length) noexcept {
    SIZE_T got{};
    return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),dest,length,&got) &&
        got == length;
}
template<class T> inline bool read(std::uintptr_t address, T& out) noexcept {
    return read(address,&out,sizeof(out));
}
template<std::size_t N> inline bool match(std::uintptr_t address,
                                        const std::array<BYTE,N>& expected) noexcept {
    std::array<BYTE,N> got{};
    return read(address,got.data(),got.size()) && got == expected;
}
inline std::uint32_t readLiveBytes(std::uint32_t manager) noexcept {
    if (manager != managerAddress) return 0;
    std::uint32_t count{}, object{}, vtable{}, begin{}, end{};
    // Native allocator enumeration at 0xA37380: names +0xA380, objects +0xA180,
    // count +0xB854. NFS_PP is the second configured allocator.
    char name[32]{};
    if (!read(manager+0xB854,count) || count < 2 || count > 64 ||
        !read(manager+0xA380+32,name,sizeof(name)) ||
        std::memcmp(name,"NFS_PP",7) != 0 ||
        !read(manager+0xA180+4,object) || !object || object > 0xFFFFFFFFu-0x20 ||
        !read(object,vtable) || !read(object+0x1C,begin) || !read(object+0x20,end)) return 0;
    return nominalBytes(object,vtable,begin,end);
}
inline Report install(HMODULE game, bool exactProfile, bool enabled) noexcept {
    Report out{};
    if (!enabled) { out.result=Result::disabled; return out; }
    if (!exactProfile || reinterpret_cast<std::uintptr_t>(game)!=0x400000) {
        out.result=Result::unsupported; return out;
    }
    const auto base=reinterpret_cast<std::uintptr_t>(game);
    // Exact profile is already verified by Runtime. Independently check the PE LAA bit,
    // initializer, parser call, and native allocator creation entry.
    IMAGE_DOS_HEADER dos{}; IMAGE_NT_HEADERS32 nt{};
    const bool signatures=
        read(base,dos) && dos.e_magic==IMAGE_DOS_SIGNATURE && dos.e_lfanew>=0x40 &&
        dos.e_lfanew<=0x1000 && read(base+dos.e_lfanew,nt) &&
        nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==IMAGE_FILE_MACHINE_I386 &&
        nt.OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR32_MAGIC &&
        (nt.FileHeader.Characteristics&IMAGE_FILE_LARGE_ADDRESS_AWARE)!=0 &&
        match(base+0x2AB640,std::array<BYTE,5>{0xE8,0x5B,0xE1,0x38,0x00}) &&
        match(base+0x2AB6AE,std::array<BYTE,5>{0xB8,0x58,0xF2,0xC0,0x00}) &&
        match(base+0x2AB6CC,std::array<BYTE,10>{0x68,0x58,0xF2,0xC0,0x00,0xE8,0x0A,0xDE,0x38,0x00}) &&
        match(base+0x2AB7F0,std::array<BYTE,9>{0x83,0x3D,0xA0,0x6F,0xD8,0x00,0x00,0x75,0x4A}) &&
        match(base+0x6397A0,std::array<BYTE,5>{0xA1,0xE8,0xD9,0x36,0x01}) &&
        match(base+0x2A48D4,std::array<BYTE,9>{0x8B,0x17,0x53,0x52,0xE8,0xA3,0x60,0x39,0x00});
    if (!signatures) { out.result=Result::signatureMismatch; return out; }
    std::array<char,stockLine.size()> line{};
    if (!read(base+lineRva,line.data(),line.size()) ||
        !read(base+initFlagRva,out.initFlag) || !read(base+managerRva,out.manager)) return out;
    out.liveBytes=readLiveBytes(out.manager);
    const auto decision=decide(enabled,exactProfile,signatures,
                               {line.data(),line.size()},out.initFlag,out.manager);
    switch (decision) {
    case Decision::disabled: out.result=Result::disabled; return out;
    case Decision::unsupported: out.result=Result::unsupported; return out;
    case Decision::signatureMismatch: out.result=Result::signatureMismatch; return out;
    case Decision::configMismatch: out.result=Result::configMismatch; return out;
    case Decision::alreadyConfigured: out.result=Result::alreadyConfigured; return out;
    case Decision::tooLate: out.result=Result::tooLate; return out;
    case Decision::ready: break;
    }
    // Same-size aligned four-byte edit only; no code detours, no live heap resizing.
    // The configuration remains file-backed but the page is private copy-on-write.
    const auto address=base+sizeRva;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(address),&mbi,sizeof(mbi)) ||
        mbi.AllocationBase!=game || mbi.State!=MEM_COMMIT || mbi.Type!=MEM_IMAGE ||
        (mbi.Protect & (PAGE_GUARD|PAGE_NOACCESS)) ||
        ((mbi.Protect&0xff)!=PAGE_READONLY && (mbi.Protect&0xff)!=PAGE_READWRITE &&
         (mbi.Protect&0xff)!=PAGE_WRITECOPY)) {
        out.result=Result::protectFailed; return out;
    }
    DWORD old{};
    auto* word=reinterpret_cast<volatile LONG*>(address);
    auto* memory=reinterpret_cast<void*>(address);
    if (!VirtualProtect(memory,4,PAGE_READWRITE,&old)) { out.result=Result::protectFailed; return out; }
    // Recheck the whole line and both initialization indicators immediately before writing.
    if (!read(base+lineRva,line.data(),line.size()) ||
        !read(base+initFlagRva,out.initFlag) || !read(base+managerRva,out.manager)) {
        out.result=Result::readFailed;
    } else if (out.initFlag || out.manager) {
        out.result=Result::tooLate;
    } else if (std::string_view(line.data(),line.size())!=stockLine) {
        out.result=Result::changedByOther;
    } else if (static_cast<std::uint32_t>(InterlockedCompareExchange(word,
                static_cast<LONG>(expandedToken),static_cast<LONG>(stockToken)))!=stockToken) {
        out.result=Result::changedByOther;
    } else {
        out.wrote=true;
        out.result=Result::applied;
    }
    DWORD ignored{};
    if (!VirtualProtect(memory,4,old,&ignored)) {
        // The game must be closed if protection cannot be restored; don't resize any heap.
        // On this exceptional path, roll back only while initialization has not started.
        std::uint32_t flag{}, manager{};
        if (out.wrote && read(base+initFlagRva,flag) && read(base+managerRva,manager) &&
            !flag && !manager &&
            static_cast<std::uint32_t>(InterlockedCompareExchange(word,
                static_cast<LONG>(stockToken),static_cast<LONG>(expandedToken)))==expandedToken)
            out.wrote=false;
        VirtualProtect(memory,4,old,&ignored);
        out.result=Result::rollbackFailed; return out;
    }
    // A concurrent initializer would require checking the actual range, never a late resize.
    if (out.wrote) {
        if (!read(base+lineRva,line.data(),line.size()) ||
            std::string_view(line.data(),line.size())!=expandedLine ||
            !read(base+initFlagRva,out.initFlag) || !read(base+managerRva,out.manager) ||
            out.initFlag || out.manager) out.result=Result::appliedCheckLive;
    }
    out.liveBytes=readLiveBytes(out.manager);
    return out;
}
}