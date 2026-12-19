#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace undercover::engine {
inline constexpr std::uintptr_t preferredBase = 0x00400000;
inline constexpr std::uint64_t executableSize = 10584064;
inline constexpr std::array<std::uint8_t,16> executableMd5{{
    0x69,0x19,0xA2,0x4C,0xBD,0xF1,0x3D,0x34,0x51,0x28,0xAF,0xCE,0xE8,0x12,0xC7,0x79
}};
// Undercover 1.0.0.1 + Large Address Aware.
inline constexpr std::array<std::uint8_t, 16> executableLaaMd5{ {
    0x76, 0xA7, 0x2D, 0x71,
    0xD1, 0xB0, 0xBE, 0xF6,
    0xE8, 0xF2, 0xF5, 0x1B,
    0x4C, 0xB4, 0x57, 0xD9
} };
// Experimental M02-R4: LAA + 768 MiB NFS_PP.
inline constexpr std::array<std::uint8_t, 16> executableM02R4Md5{ {
    0x22, 0xEC, 0xB5, 0xDE,
    0x49, 0xD9, 0x9A, 0xBC,
    0x82, 0xFF, 0x41, 0xEA,
    0xEA, 0x5F, 0x78, 0xE8
} };
// Private test, 2026-12-18. This exact file was reported at the title screen.
// Its identity says nothing about the NFS_PP pool or texture compatibility.
inline constexpr std::uint64_t testSize = 10589456;
inline constexpr std::array<std::uint8_t,16> testMd5{{
    0x7D, 0x7B, 0x0E, 0xCE, 0x1F, 0xE0, 0xF5, 0x2D,
    0x46, 0x22, 0x28, 0x2C, 0x41, 0x2B, 0x67, 0x61
}};
enum class Profile { unsupported, published, titleTest };
constexpr bool knownLength(std::uint64_t n) noexcept {
    return n == executableSize || n == testSize;
}
constexpr Profile identify(std::uint64_t n, const std::array<std::uint8_t,16>& digest) noexcept {
    if (n == testSize && digest == testMd5) return Profile::titleTest;
    if (n == executableSize && (digest == executableMd5 || digest == executableLaaMd5 ||
                                digest == executableM02R4Md5)) return Profile::published;
    return Profile::unsupported;
}
struct Site {
    std::string_view name;
    std::uint32_t rva;
    std::array<std::uint8_t,8> original;
    unsigned length;
};
// Verified retail image RVAs. Four FEng patch sites; observations remain read-only.
inline constexpr std::array<Site,4> fengSites{{
    {"FEng width A",0x1505C3,{0xF3,0x0F,0x2A,0xC6,0x0F,0x2F,0xC8},7},
    {"FEng height A",0x150653,{0xF2,0x0F,0x2A,0xDA,0xD9,0x44,0x24,0x48},8},
    {"FEng width B",0x15074B,{0xF3,0x0F,0x2A,0xC6,0x0F,0x2F,0xC8},7},
    {"FEng height B",0x1507D8,{0xF2,0x0F,0x2A,0xFA,0xF3,0x0F,0x5A,0xC2},8}
}};
inline constexpr std::array<Site,12> observationSites{{
    {"Native APT loader",0x1F7691,{0xE8,0x5A,0x6F,0x0B,0x00},5},
    {"Descriptor pointer fixup",0x14079F,{0x89,0x46,0x50},3},
    {"Secondary pointer fixup",0x1407C3,{0x89,0x46,0x54},3},
    {"Font UV dimensions",0x150533,{0x0F,0xBF,0x72,0x28,0x0F,0xBF,0x52,0x2A},8},
    {"Font UV horizontal divide",0x150547,{0xF2,0x0F,0x5E,0xD1},4},
    {"Font UV vertical divide",0x150593,{0xF2,0x0F,0x5E,0xC8},4},
    {"Native LockRect",0x37C746,{0xFF,0xD0},2},
    {"Native UnlockRect",0x37C791,{0xFF,0xD0},2},
    {"Native texture dimensions",0x37C646,{0x0F,0xBF,0x78,0x28,0x0F,0xBF,0x70,0x2A},8},
    {"Native CreateTexture",0x37C6A3,{0xFF,0xD0},2},
    {"Native payload copy",0x37C768,{0xE8,0x9B,0x1B,0x13,0x00},5},
    {"Native SetTexture",0x367518,{0xFF,0xD1},2}
}};
inline constexpr Site memorySite{"Memory file lookup",0x2A5A00,{0x8B,0x44,0x24,0x04,0x56,0x57},6};
inline constexpr Site uvSite{"APT object UV normalization",0x43597C,{0xD8,0x74,0x24,0x0C,0x8B,0x06},6};
struct Checks {
    bool fonts, observations, memory, uv;
    constexpr bool complete() const noexcept { return fonts && observations && memory && uv; }
};
// All 18 original sites must match before the first write on the additional profile.
// Public profiles retain each installer's existing policy.
constexpr bool mayStart(Profile p, const Checks& checks) noexcept {
    return p == Profile::published || (p == Profile::titleTest && checks.complete());
}
inline constexpr unsigned descriptorFromFontContext = 0x14;
inline constexpr unsigned descriptorHash = 0x0C;
inline constexpr unsigned descriptorWidth = 0x28;
inline constexpr unsigned descriptorHeight = 0x2A;
}