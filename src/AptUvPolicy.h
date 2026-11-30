#pragma once
#include <cstdint>
#include "TextureRegistry.h"
namespace undercover::apt {
struct Evidence {
    std::uint32_t vtable, scale, resourceId, resourceWidth, resourceHeight;
    std::uint32_t hash, package, dimensions, exponents, length, mipZero;
    std::uint32_t mips, nameLength, denominatorX, denominatorY;
    char name[64];
};
struct Correction { std::uint32_t width, height; };
constexpr unsigned exponent(unsigned n) noexcept {
    unsigned e=0; while(n>1){n>>=1;++e;} return e;
}
constexpr bool powerOfTwo(unsigned n) noexcept {return n && !(n&(n-1));}
constexpr std::uint32_t floatBits(unsigned n) noexcept {
    return powerOfTwo(n) ? (127u+exponent(n))<<23 : 0u;
}
constexpr bool sameName(const Evidence& e, const char* name) noexcept {
    if(!e.nameLength || e.nameLength>sizeof(e.name))return false;
    for(unsigned i=0;i<e.nameLength;++i){
        if(e.name[i]!=name[i])return false;
        if(!name[i])return true;
    }
    return false;
}
constexpr unsigned levelBytes(unsigned w,unsigned h,unsigned layout) noexcept {
    return layout==4 ? w*h*4u : ((w+3u)/4u)*((h+3u)/4u)*(layout==1?8u:16u);
}
// Infer only a compatible byte layout, not the actual D3D format. BC2 and BC3
// share layout; authors must preserve the original texture format themselves.
constexpr bool validLayout(const Evidence& e,const StockReference& r,unsigned w,unsigned h) noexcept {
    if(!e.mips || e.mips>1u+exponent(w>h?w:h))return false;
    for(unsigned layout=1;layout<=4;layout<<=1){
        if(e.mipZero!=levelBytes(w,h,layout))continue;
        unsigned total=0,x=w,y=h;
        for(unsigned i=0;i<e.mips;++i){total+=levelBytes(x,y,layout);x=x>1?x/2:1;y=y>1?y/2:1;}
        if(((r.layoutMask&layout)&&e.length==total)||((r.tail8Mask&layout)&&e.length==total+8u))return true;
    }
    return false;
}
// No disk reads, artwork fingerprints or hard-coded replacement dimensions.
// This is the observed native APT resource class and descriptor package marker.
// Unknown, ambiguous, stock-sized, invalid or already-normalized objects are untouched.
constexpr Correction correction(const Evidence& e) noexcept {
    if(e.vtable!=0x00C2F110u || e.scale!=0x3F800000u || e.resourceId!=e.hash || e.package!=0x001A93CFu)return {};
    const unsigned w=e.dimensions&0xffffu,h=e.dimensions>>16;
    if(!powerOfTwo(w)||!powerOfTwo(h)||w>2048||h>2048 ||
       e.resourceWidth!=floatBits(w)||e.resourceHeight!=floatBits(h)||
       e.denominatorX!=e.resourceWidth||e.denominatorY!=e.resourceHeight||
       e.exponents!=(exponent(w)|(exponent(h)<<8)))return {};
    // Sorted stock hash index; avoid a full scan on each draw.
    unsigned lo=0,hi=sizeof(registry)/sizeof(registry[0]);
    while(lo<hi){const unsigned mid=lo+(hi-lo)/2;if(registry[mid].hash<e.hash)lo=mid+1;else hi=mid;}
    Correction out{};
    for(unsigned i=lo;i<sizeof(registry)/sizeof(registry[0])&&registry[i].hash==e.hash;++i){
        const auto& r=registry[i];if(!sameName(e,r.name))continue;
        if(!r.logicalWidth||!r.logicalHeight||w<=r.logicalWidth||h<=r.logicalHeight||
           w%r.logicalWidth||h%r.logicalHeight||w/r.logicalWidth!=h/r.logicalHeight)return {};
        const unsigned factor=w/r.logicalWidth;
        if(!powerOfTwo(factor)||factor>64u||!validLayout(e,r,w,h)||out.width)return {};
        out={floatBits(r.logicalWidth),floatBits(r.logicalHeight)};
    }
    return out;
}
}