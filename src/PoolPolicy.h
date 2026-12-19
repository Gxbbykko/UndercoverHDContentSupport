#pragma once
#include <cstdint>
#include <string_view>

namespace undercover::pool {
inline constexpr std::uintptr_t lineRva = 0x80F2C9;
inline constexpr std::uintptr_t sizeRva = 0x80F30C;
inline constexpr std::uintptr_t initFlagRva = 0x986FA0;
inline constexpr std::uintptr_t managerRva = 0xF6D9E8;
inline constexpr std::uintptr_t managerAddress = 0x013620E0;
inline constexpr std::uint32_t stockMiB = 569;
inline constexpr std::uint32_t expandedMiB = 768;
inline constexpr std::uint32_t mib = 1024u * 1024u;
inline constexpr std::uint32_t stockToken = 0x4D393635; // ASCII 569M, little endian
inline constexpr std::uint32_t expandedToken = 0x4D383637; // ASCII 768M
inline constexpr std::string_view stockLine =
    "AddAllocator            NFS_PP\t\t\t\tPPMallocMutex           [ size = 569M,\t\tpagesize= 1M, permanent=0]\n";
inline constexpr std::string_view expandedLine =
    "AddAllocator            NFS_PP\t\t\t\tPPMallocMutex           [ size = 768M,\t\tpagesize= 1M, permanent=0]\n";
static_assert(stockLine.size() == expandedLine.size());
static_assert(stockLine.find("569M") == sizeRva-lineRva);
static_assert(expandedLine.find("768M") == sizeRva-lineRva);
static_assert(sizeRva % 4 == 0);

enum class Decision { disabled, unsupported, signatureMismatch, configMismatch, alreadyConfigured, tooLate, ready };
constexpr Decision decide(bool enabled, bool exactProfile, bool signatures,
                          std::string_view line, std::uint32_t initFlag, std::uint32_t manager) noexcept {
    if (!enabled) return Decision::disabled;
    if (!exactProfile) return Decision::unsupported;
    if (!signatures) return Decision::signatureMismatch;
    if (line == expandedLine) return Decision::alreadyConfigured;
    if (line != stockLine) return Decision::configMismatch;
    if (initFlag || manager) return Decision::tooLate;
    return Decision::ready;
}

// Derived from the allocator constructor and native range getter (not from the config string).
inline constexpr std::uint32_t poolVtable = 0x00C0EC14;
inline constexpr std::uint32_t headerBytes = 0x80;
constexpr std::uint32_t nominalBytes(std::uint32_t object, std::uint32_t vtable,
                                    std::uint32_t begin, std::uint32_t end) noexcept {
    if (!object || object > 0xFFFFFFFFu-headerBytes || vtable != poolVtable ||
        begin != object+headerBytes || end <= begin || (end-object)%mib) return 0;
    return end-object;
}
}