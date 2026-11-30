#pragma once
#include "ContentPolicy.h"
#include <array>
#include <string_view>

namespace undercover::fonts {
struct FontReference { std::string_view name; std::uint32_t hash; content::Extent stock; };
// Native rendering path determines classification, not asset-name prefix.
// All ten listed identities passed native HD upload testing in development.
// TACH final GPU payload/binding was not independently hashed.
inline constexpr std::array<FontReference,4> feng{{
    {"FONT_NFS_BODY", 0x94AF4029, {256,256}},
    {"FONT_NFS_TITLE", 0x2BD9F6BD, {512,256}},
    {"FONT_APT_AQUARIUS_MEDIUM48",0x07343650,{512,512}},
    {"FONT_NFS_TACH_NUMBERS",0xEA23AE36,{128,128}}
}};
inline constexpr std::array<FontReference,6> apt{{
    {"FONT_APT_AQUARIUS_EXTRABOLD_NUM",0x0BA74537,{512,128}},
    {"FONT_APT_HELV_NEUE_STD_CN_BLD",0x317B951F,{512,512}},
    {"FONT_APT_AQUARIUS_MEDIUM",0x6CD90664,{512,512}},
    {"FONT_APT_HELV_NEUE_STD_CN",0x6FC9634E,{512,512}},
    {"FONT_APT_AQUARIUS_LIGHT",0xA62544DB,{1024,1024}},
    {"FONT_APT_AQUARIUS_EXTRABOLD",0xB5ED0228,{512,512}}
}};
struct AxisScale { unsigned x, y; };
constexpr unsigned factor(unsigned actual, unsigned stock) noexcept {
    if (!stock || actual % stock) return 0;
    const auto n = actual / stock;
    return n == 1 || n == 2 || n == 4 || n == 8 ? n : 0;
}
// APT references are intentionally excluded. A font name hash is native
// resource identity, not a GPU texture fingerprint.
constexpr std::optional<AxisScale> fengScale(std::uint32_t hash, content::Extent actual) noexcept {
    if (!content::eligible(actual)) return std::nullopt;
    for (const auto& f : feng) {
        if (hash != f.hash) continue;
        const auto x = factor(actual.width,f.stock.width);
        const auto y = factor(actual.height,f.stock.height);
        if (x && y) return AxisScale{x,y};
    }
    return std::nullopt;
}
// Exact binary reciprocals; no floating-point environment changes in helpers.
constexpr std::uint32_t inverseFloatBits(unsigned n) noexcept {
    return n==2 ? 0x3F000000u : n==4 ? 0x3E800000u : n==8 ? 0x3E000000u : 0x3F800000u;
}
constexpr std::uint64_t inverseDoubleBits(unsigned n) noexcept {
    return n==2 ? 0x3FE0000000000000ull : n==4 ? 0x3FD0000000000000ull :
           n==8 ? 0x3FC0000000000000ull : 0x3FF0000000000000ull;
}
struct LogicalSize { double width, height; };
// Only for pixel extents already authored at actual atlas dimensions.
// Not for baseline, advance, UV, kerning or placement without separate proof.
constexpr std::optional<LogicalSize> logicalExtent(std::uint32_t hash,
    content::Extent actual, unsigned pixelWidth, unsigned pixelHeight) noexcept {
    const auto scale = fengScale(hash,actual);
    if (!scale || pixelWidth > actual.width || pixelHeight > actual.height) return std::nullopt;
    return LogicalSize{double(pixelWidth)/scale->x,double(pixelHeight)/scale->y};
}
}