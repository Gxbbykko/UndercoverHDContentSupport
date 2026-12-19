#pragma once
#include <cstdint>
#include <cmath>

namespace undercover::radar {
inline constexpr std::uint32_t car = 0xADA85247, helicopter = 0x586874A0;
inline constexpr std::uint32_t aiReturn = 0x005CCD20, otherCarReturn = 0x005CF264;
inline constexpr double helicopterMultiplier = 1.2000000476837158;
constexpr bool selected(std::uint32_t id, std::uint32_t caller) noexcept {
    return (id == car && (caller == aiReturn || caller == otherCarReturn)) ||
           (id == helicopter && caller == aiReturn);
}
// The descriptor's name-length byte is the storage extent, not strlen+1.
// Compare the name and its terminator; ignore padding inside a bounded extent.
constexpr bool validNameField(const char* expected,const char* data,unsigned extent) noexcept {
    if(!expected || !data || extent==0 || extent>64)return false;
    for(unsigned i=0;i<extent;++i){
        if(expected[i]!=data[i])return false;
        if(expected[i]=='\0')return true;
    }
    return false;
}
// Indexes 0,6,8,11 of the captured native element-type table are bitmap-size
// branches, rather than other native object types.
constexpr bool bitmapType(std::uint32_t t) noexcept {
    return t==1 || t==7 || t==9 || t==12;
}
enum class Decision { refused, alreadyLogical, correct };
struct Correction { Decision decision; float width, height; };
inline bool close(float a,float b) noexcept {
    return std::isfinite(a) && std::isfinite(b) &&
        std::fabs(a-b) <= (0.01f+std::fabs(b)*0.001f);
}
inline Correction decide(std::uint32_t id, std::uint32_t caller, float sx,float sy,
                         float width,float height) noexcept {
    if(!selected(id,caller) || !std::isfinite(sx) || !std::isfinite(sy) ||
       sx<=0.0f || sy<=0.0f || sx>4.0f || sy>4.0f)
        return {Decision::refused,0,0};
    // Match the native helicopter path: multiply in double, store in float.
    if(id==helicopter){
        sx=static_cast<float>(static_cast<double>(sx)*helicopterMultiplier);
        sy=static_cast<float>(static_cast<double>(sy)*helicopterMultiplier);
    }
    const float w=sx*32.0f,h=sy*32.0f;
    if(close(width,w)&&close(height,h))return {Decision::alreadyLogical,w,h};
    // Only fix an independently recognizable 32x physical-resolution-sized
    // object. Refuse mixed or otherwise unexpected dimensions; no broad divide.
    if(w<1.0f || h<1.0f || !close(width,sx*1024.0f)||!close(height,sy*1024.0f))
        return {Decision::refused,w,h};
    return {Decision::correct,w,h};
}
}