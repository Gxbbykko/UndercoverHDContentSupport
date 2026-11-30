#pragma once
#include <cstdint>
#include <string_view>
namespace undercover::archive {
constexpr char normalize(char c) noexcept {return c=='/'?'\\':c>='a'&&c<='z'?static_cast<char>(c-'a'+'A'):c;}
constexpr std::uint32_t filenameHash(const char* s) noexcept {
    std::uint32_t h=0xFFFFFFFFu;while(*s) h=h*33u+static_cast<unsigned char>(normalize(*s++));return h;
}
// Only a single relative native package filename in a known game directory.
// A BIN must pass the same native package validation as a BUN at preflight.
constexpr bool allowedPath(std::string_view path) noexcept {
    const auto slash=path.find('\\');
    if(slash==std::string_view::npos || path.find('\\',slash+1)!=std::string_view::npos) return false;
    const auto folder=path.substr(0,slash), name=path.substr(slash+1);
    if(folder!="GLOBAL" && folder!="FRONTEND" && folder!="LANGUAGES") return false;
    if(name.size()<=4 || (!name.ends_with(".BUN") && !name.ends_with(".BIN")) || name.find("..")!=std::string_view::npos) return false;
    for(char c:name) if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.')) return false;
    return true;
}
constexpr bool shouldFallback(bool enabled, std::uint32_t looseSize, std::uint32_t expectedHash,
    std::uint32_t hash, std::uint32_t sizeA, std::uint32_t sizeB, std::uint32_t resolvedPointer) noexcept {
    return enabled && looseSize>sizeA && hash==expectedHash && resolvedPointer && sizeA && sizeA==sizeB;
}
}