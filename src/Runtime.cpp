#include <iterator>
#include "Runtime.h"
#include "Settings.h"
#include "Version.h"
#include "EngineProfile.h"
#include "FontHooks.h"
#include "MemoryFileHooks.h"
#include "AptUvHooks.h"
#include "NativeGpuTrace.h"
#include "RadarGeometryHooks.h"
#include "PoolExpansion.h"
#include "TextureRegistry.h"
#include <wincrypt.h>
#include <array>
#include <memory>
#include <cstring>
#include <string>
#include <filesystem>

namespace {
namespace eng = undercover::engine;
struct File { HANDLE h; ~File(){ if(h != INVALID_HANDLE_VALUE) CloseHandle(h); } };
struct Crypto { HCRYPTPROV provider{}; HCRYPTHASH hash{}; ~Crypto(){ if(hash) CryptDestroyHash(hash); if(provider) CryptReleaseContext(provider,0); } };
std::wstring modulePath(HMODULE m) {
    std::wstring s(32768,L'\0');
    const auto n = GetModuleFileNameW(m,s.data(),static_cast<DWORD>(s.size()));
    if (!n || n >= s.size()) return {};
    s.resize(n); return s;
}
eng::Profile identifyGame(const std::wstring& path) {
    File file{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr)};
    if(file.h == INVALID_HANDLE_VALUE) return eng::Profile::unsupported;
    LARGE_INTEGER length{};
    if(!GetFileSizeEx(file.h,&length) || length.QuadPart < 0) return eng::Profile::unsupported;
    const auto expected = static_cast<std::uint64_t>(length.QuadPart);
    if(!eng::knownLength(expected)) return eng::Profile::unsupported;
    Crypto c;
    if(!CryptAcquireContextW(&c.provider,nullptr,nullptr,PROV_RSA_FULL,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(c.provider,CALG_MD5,0,0,&c.hash)) return eng::Profile::unsupported;
    constexpr DWORD bufferSize = 32768;
    const auto bytes = std::make_unique<BYTE[]>(bufferSize);
    DWORD got{}; std::uint64_t total{};
    do {
        if(!ReadFile(file.h,bytes.get(),bufferSize,&got,nullptr)) return eng::Profile::unsupported;
        total += got;
        if(total > expected || (got && !CryptHashData(c.hash,bytes.get(),got,0))) return eng::Profile::unsupported;
    } while(got);
    std::array<BYTE,16> digest{}; DWORD size = static_cast<DWORD>(digest.size());
    if(total != expected || !CryptGetHashParam(c.hash, HP_HASHVAL, digest.data(), &size, 0)
       || size != digest.size()) return eng::Profile::unsupported;
    return eng::identify(total,digest);
}
bool matches(HMODULE module, const eng::Site& site) noexcept {
    const auto* address = reinterpret_cast<const BYTE*>(module) + site.rva;
    MEMORY_BASIC_INFORMATION info{};
    if(!VirtualQuery(address,&info,sizeof(info)) || info.State != MEM_COMMIT ||
       info.AllocationBase != module || (info.Protect & (PAGE_GUARD|PAGE_NOACCESS))) return false;
    const DWORD protection = info.Protect & 0xff;
    if(protection != PAGE_EXECUTE_READ && protection != PAGE_EXECUTE_READWRITE &&
       protection != PAGE_EXECUTE_WRITECOPY) return false;
    const auto offset = reinterpret_cast<std::uintptr_t>(address) - reinterpret_cast<std::uintptr_t>(info.BaseAddress);
    if(offset > info.RegionSize || site.length > info.RegionSize-offset) return false;
    // Read through the OS rather than dereferencing a possibly changing mapping.
    std::array<BYTE,8> current{}; SIZE_T read{};
    return ReadProcessMemory(GetCurrentProcess(),address,current.data(),site.length,&read) &&
        read == site.length && std::memcmp(current.data(),site.original.data(),site.length) == 0;
}
}
namespace undercover::runtime {
DWORD WINAPI start(void* module) noexcept {
    try {
        const auto path = modulePath(static_cast<HMODULE>(module));
        if(path.empty()) return 0;
        // Startup status remains available to a debugger; never create a disk log.
        const auto report = [](const std::string& status) noexcept {
            OutputDebugStringA(status.c_str());
        };
        if(!settings::Enabled) {
            report("BUILD=" HDCS_VERSION_STRING "\nSTATUS=DISABLED\nENGINE_PATCHES=0\n"); return 0;
        }
        std::string output = "BUILD=" HDCS_VERSION_STRING "\nPID="+std::to_string(GetCurrentProcessId())+"\n";
        const auto game = GetModuleHandleW(nullptr);
        if(reinterpret_cast<std::uintptr_t>(game) != eng::preferredBase) {
            report(output+"ENGINE_PATCHES=0\nSTATUS=UNSUPPORTED_BASE\n"); return 0;
        }
        const auto profile = identifyGame(modulePath(game));
        if(profile == eng::Profile::unsupported) {
            report(output+"ENGINE_PATCHES=0\nSTATUS=UNSUPPORTED_EXECUTABLE\n"); return 0;
        }
        output += profile == eng::Profile::titleTest ? "PROFILE=VALIDATED_TITLE_PROFILE\n" : "PROFILE=PUBLISHED\n";
        bool fontSitesMatch = true;
        for(const auto& s : eng::fengSites) {
            const bool ok = matches(game,s); fontSitesMatch &= ok;
            output += std::string(s.name)+(ok?"=MATCH\n":"=MISMATCH\n");
        }
        bool nativeProfile = true;
        for(const auto& s : eng::observationSites) {
            const bool ok=matches(game,s); nativeProfile &= ok;
            output += std::string(s.name)+(ok?"=MATCH\n":"=MISMATCH\n");
        }
        output += fontSitesMatch ? "FENG_PROFILE=MATCH\n" : "FENG_PROFILE=MISMATCH\n";
        const bool memoryMatch = matches(game, eng::memorySite);
        const bool uvPreflight = matches(game, eng::uvSite);
        output += memoryMatch ? "MEMORY_PREFLIGHT=MATCH\n" : "MEMORY_PREFLIGHT=MISMATCH\n";
        output += uvPreflight ? "UV_PREFLIGHT=MATCH\n" : "UV_PREFLIGHT=MISMATCH\n";
        const eng::Checks checks{fontSitesMatch, nativeProfile, memoryMatch, uvPreflight};
        if(!eng::mayStart(profile,checks)) {
            report(output+"ENGINE_PATCHES=0\nSTATUS=TEST_SITE_MISMATCH\n"); return 0;
        }
        // A data-only configuration patch must run BEFORE the native pool is created.
        const bool poolEnabled=settings::ExpandNfsPool;
        const auto poolReport=pool::install(game,profile==eng::Profile::titleTest,poolEnabled);
        output += std::string("NFS_PP_CONFIG_PATCH=")+pool::describe(poolReport.result)+"\n";
        output += "NFS_PP_INIT_FLAG_AT_CHECK="+std::to_string(poolReport.initFlag)+"\n";
        output += "NFS_PP_MANAGER_AT_CHECK="+std::to_string(poolReport.manager)+"\n";
        output += "NFS_PP_LIVE_BYTES_AT_CHECK="+std::to_string(poolReport.liveBytes)+"\n";
        output += "NFS_PP_REQUESTED_MIB=768\n";
        output += std::string("NATIVE_POOL_CONFIG_PATCHES=")+(poolReport.wrote?"1\n":"0\n");
        if(poolReport.result==pool::Result::rollbackFailed) {
            report(output+"ENGINE_PATCHES=0\nSTATUS=ROLLBACK_ERROR_EXIT_GAME\n"); return 0;
        }
        const bool poolReady=poolReport.result==pool::Result::applied ||
            poolReport.result==pool::Result::appliedCheckLive ||
            poolReport.result==pool::Result::alreadyConfigured ||
            poolReport.liveBytes==pool::expandedMiB*pool::mib;
        const bool archiveEnabled=settings::PreferStandaloneArchive;
        FILETIME created{},exited{},kernel{},user{},now{};
        if(GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user)) {
            GetSystemTimeAsFileTime(&now);
            ULARGE_INTEGER startTime{},currentTime{};
            startTime.LowPart=created.dwLowDateTime;startTime.HighPart=created.dwHighDateTime;
            currentTime.LowPart=now.dwLowDateTime;currentTime.HighPart=now.dwHighDateTime;
            if(currentTime.QuadPart>=startTime.QuadPart) output += "PROCESS_AGE_AT_INSTALL_MS="+std::to_string((currentTime.QuadPart-startTime.QuadPart)/10000)+"\n";
        }
        constexpr auto& relative = settings::Standalone;
        static_assert(std::size(relative) < 1280);
        auto memoryResult=native::Result::refused;
        if(archiveEnabled) {
            output += std::string("ARCHIVE_LIST_BEFORE_INSTALL=")+memoryfile::listState()+"\n";
            const auto root=std::filesystem::path(modulePath(game)).parent_path();
            for(int attempt=0;attempt<3;++attempt){
                memoryResult=memoryfile::install(game,static_cast<HMODULE>(module),root.c_str(),relative);
                if(memoryResult!=native::Result::busy)break;Sleep(1);
            }
        }
        output += std::string("MEMORY_FILE_HOOK=")+(archiveEnabled?native::describe(memoryResult):"DISABLED")+"\n";
        output += "ARCHIVE_CANDIDATES_ACCEPTED="+std::to_string(memoryfile::acceptedCount())+"\n";
        output += std::string("STANDALONE_PRECEDENCE=")+(archiveEnabled?"REQUESTED\n":"DISABLED\n");
        output += "QUALITY_POLICY=ORIGINAL\nDEVICE_LIMIT=NATIVE_UNCHANGED\n";
        output += std::string("ALLOCATION_POOLS=")+(poolReady?"NFS_PP_768M_VERIFY_LIVE":"NATIVE_UNCHANGED")+"\n";
        const bool enabled=settings::FEngLogicalMetrics;
        auto result=fonts::InstallResult::refused;
        if(enabled && fontSitesMatch && nativeProfile && memoryResult!=native::Result::rollbackFailed) {
            result=fonts::install(game,static_cast<HMODULE>(module));
        }
        output += std::string("FENG_RUNTIME=")+(enabled?fonts::describe(result):"DISABLED")+"\n";
        constexpr auto& uvSite = eng::uvSite;
        const bool uvMatch=matches(game,uvSite);
        output += std::string(uvSite.name)+(uvMatch?"=MATCH\n":"=MISMATCH\n");
        const bool uvEnabled=settings::AptObjectUV;
        auto uvResult=native::Result::refused;
        if(uvEnabled && uvMatch && fontSitesMatch && nativeProfile &&
           memoryResult!=native::Result::rollbackFailed && result!=fonts::InstallResult::rollbackFailed) {
            for(int attempt=0;attempt<3;++attempt) {
                uvResult=apt::install(game,static_cast<HMODULE>(module));
                if(uvResult!=native::Result::busy) break;
                Sleep(1);
            }
        }
        output += std::string("APT_UV_HOOK=")+(uvEnabled?native::describe(uvResult):"DISABLED")+"\n";
        output += "APT_UV_POLICY=STOCK_LOGICAL_METADATA\nAPT_UV_TRACE=EXPORTED_V1\n";
        output += std::string("APT_UV_REGISTRY=")+apt::registryId+"\n";
        const bool baselineBad=result==fonts::InstallResult::rollbackFailed || memoryResult==native::Result::rollbackFailed || uvResult==native::Result::rollbackFailed;
        const unsigned patches=(result==fonts::InstallResult::installed?4u:0u)+(memoryResult==native::Result::installed?1u:0u)+(uvResult==native::Result::installed?1u:0u);
        const bool gpuEnabled=profile==eng::Profile::titleTest &&
            settings::NativeGpuTrace;
        auto gpuResult=native::Result::refused;
        if(gpuEnabled && !baselineBad && patches==6) {
            for(int attempt=0;attempt<3;++attempt){
                gpuResult=gputrace::install(game,static_cast<HMODULE>(module));
                if(gpuResult!=native::Result::busy)break;
                Sleep(1);
            }
        }
        const bool gpuBad=baselineBad || gpuResult==native::Result::rollbackFailed;
        const unsigned tracePatches=gpuResult==native::Result::installed?4u:0u;
        const bool radarEnabled=profile==eng::Profile::titleTest &&
            settings::RadarLogicalGeometry;
        auto radarResult=native::Result::refused;
        if(radarEnabled && !gpuBad && patches==6) {
            for(int attempt=0;attempt<3;++attempt){
                radarResult=radar::install(game,static_cast<HMODULE>(module));
                if(radarResult!=native::Result::busy)break;
                Sleep(1);
            }
        }
        const unsigned radarPatches=radarResult==native::Result::installed?1u:0u;
        const bool bad=gpuBad || radarResult==native::Result::rollbackFailed;
        output += std::string("GPU_TRACE_HOOK=")+(gpuEnabled?native::describe(gpuResult):"DISABLED")+"\n";
        output += "GPU_TRACE_EXPORT=HDCS_GPU_TRACE_V1\nGPU_TRACE_POLICY=OBSERVATION_ONLY\n";
        output += std::string("RADAR_GEOMETRY_HOOK=")+(radarEnabled?native::describe(radarResult):"DISABLED")+"\n";
        output += "RADAR_GEOMETRY_POLICY=SCOPED_CAR_HELICOPTER_LOGICAL_SIZE\nRADAR_TRACE_EXPORT=HDCS_RADAR_TRACE_V2\n";
        output += (baselineBad || radarResult==native::Result::rollbackFailed)?"ENGINE_PATCHES=UNKNOWN\n":"ENGINE_PATCHES="+std::to_string(patches+radarPatches)+"\n";
        output += gpuResult==native::Result::rollbackFailed?"NATIVE_TRACE_PATCHES=UNKNOWN\n":"NATIVE_TRACE_PATCHES="+std::to_string(tracePatches)+"\n";
        output += radarResult==native::Result::rollbackFailed?"RADAR_PATCHES=UNKNOWN\n":"RADAR_PATCHES="+std::to_string(radarPatches)+"\n";
        output += bad?"TOTAL_PATCHES=UNKNOWN\n":"TOTAL_PATCHES="+std::to_string(patches+tracePatches+radarPatches+(poolReport.wrote?1u:0u))+"\n";
        output += "APT_RUNTIME=NATIVE_FONT_METADATA\nEXTERNAL_TEXTURES=NONE\nSTARTUP_MODE=LOADER_CALLBACK_SYNCHRONOUS\nSTARTUP_COVERAGE=PROFILE_GUARDED\n";
        const bool complete=(!poolEnabled || profile!=eng::Profile::titleTest || poolReady) && (!enabled || result==fonts::InstallResult::installed) && (!archiveEnabled || memoryResult==native::Result::installed) && (!uvEnabled || uvResult==native::Result::installed) && (!gpuEnabled || gpuResult==native::Result::installed) && (!radarEnabled || radarResult==native::Result::installed);
        output += bad?"STATUS=ROLLBACK_ERROR_EXIT_GAME\n":!patches?"STATUS=NO_ACTIVE_PATCH\n":complete?"STATUS=ACTIVE\n":"STATUS=PARTIAL_COMPATIBILITY\n";
        report(output);
    } catch (...) { OutputDebugStringA("Undercover HD Content Support: startup or reporting failed; hook status unknown.\n"); }
    return 0;
}
}