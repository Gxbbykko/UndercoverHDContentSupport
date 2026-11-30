#pragma once
#include <cstdint>
#include <optional>

namespace undercover::content {
inline constexpr std::uint32_t maximumSide = 2048;
struct Extent { std::uint32_t width, height; };
constexpr bool eligible(Extent e) noexcept {
    return e.width && e.height && e.width <= maximumSide && e.height <= maximumSide;
}
struct BlockLayout { std::uint64_t pitch, rows, bytes; };
// BC2 and BC3 share the same level-zero block layout. This is a content
// authoring policy, not an assertion about all native mip/format support.
constexpr std::optional<BlockLayout> bc2bc3LevelZero(Extent e) noexcept {
    if (!eligible(e) || e.width % 4 || e.height % 4) return std::nullopt;
    const auto pitch = std::uint64_t(e.width / 4) * 16;
    const auto rows = std::uint64_t(e.height / 4);
    return BlockLayout{pitch, rows, pitch * rows};
}
struct Rect { std::uint32_t left, top, right, bottom; };
struct UV { double left, top, right, bottom; };
constexpr std::optional<UV> normalize(Extent e, Rect r) noexcept {
    if (!eligible(e) || r.left > r.right || r.top > r.bottom ||
        r.right > e.width || r.bottom > e.height) return std::nullopt;
    return UV{double(r.left)/e.width, double(r.top)/e.height,
              double(r.right)/e.width, double(r.bottom)/e.height};
}
}