#pragma once
#include "UvTrace.h"
#include <cstdint>
#include <atomic>
#include <cstddef>
#include <type_traits>

// Telemetry only; no texture allocation, data copying or UV adjustment.
namespace undercover::gputrace {
using Word=std::uint32_t;
enum Stage : Word { create, lock, unlock, bind, stageCount };
enum Counter : Word { calls, hrFailed, objectNull, dimensionMismatch, pitchMismatch, copyMismatch,
                      sourceMismatch, zeroFill, formatUnknown, readFault, identityMismatch, counterCount };
constexpr Word flag(Counter c) noexcept {return 1u<<c;}
constexpr bool failed(Word hr) noexcept {return (hr&0x80000000u)!=0;}
struct Sample {
    Word state; // published once: 0 empty, 1 writing, 2 ready
    Word hr, descriptor, object, primary, dimensions, actualDimensions, length, mipZero, descriptorMips, loopMips;
    Word format, level, pitch, bits, copyBytes, source, zeroed, expectedPitch, expectedBytes, bindStage, flags;
};
struct StageRow { Word counters[counterCount]; Sample first, firstAnomaly; };
struct Row { uvtrace::Target target; StageRow stages[stageCount]; };
struct Header {
    Word magic, version, headerSize, totalSize, rows, rowSize, stages, stageSize, counters, sampleSize;
    Word entries[stageCount], matched[stageCount], faults[stageCount], untracked[stageCount];
};
struct Block { Header header; Row rows[uvtrace::targetCount]; };
static_assert(std::atomic_ref<Word>::is_always_lock_free);
static_assert(std::is_standard_layout_v<Block> && std::is_trivially_copyable_v<Block>);
static_assert(sizeof(Sample)==88 && sizeof(StageRow)==220 && offsetof(StageRow,first)==44);
static_assert(sizeof(Row)==896 && sizeof(Header)==104 && offsetof(Block,rows)==104);
static_assert(sizeof(Block)==311912 && stageCount==4 && counterCount==11);
inline constexpr Word magic=0x31555047u; // GPU1
constexpr Block initial() noexcept {
    Block b{};
    b.header.magic=magic;b.header.version=1;b.header.headerSize=sizeof(Header);
    b.header.totalSize=sizeof(Block);b.header.rows=uvtrace::targetCount;b.header.rowSize=sizeof(Row);
    b.header.stages=stageCount;b.header.stageSize=sizeof(StageRow);b.header.counters=counterCount;b.header.sampleSize=sizeof(Sample);
    for(Word i=0;i<uvtrace::targetCount;++i)b.rows[i].target=uvtrace::targets[i];
    return b;
}
inline Row* find(Block& b,Word id) noexcept {
    Word lo=0,hi=uvtrace::targetCount;
    while(lo<hi){Word mid=lo+(hi-lo)/2;if(uvtrace::targets[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<uvtrace::targetCount && uvtrace::targets[lo].id==id ? &b.rows[lo] : nullptr;
}
inline constexpr Word dxt1=0x31545844u,dxt2=0x32545844u,dxt3=0x33545844u,dxt4=0x34545844u,dxt5=0x35545844u;
struct Layout {Word pitch,bytes;};
constexpr Layout layout(Word format,Word dimensions,Word level) noexcept {
    const Word w=dimensions&65535u,h=dimensions>>16;
    if(!w||!h||w>2048||h>2048||level>16)return {};
    const Word x=(w>>level)?(w>>level):1u,y=(h>>level)?(h>>level):1u;
    if(format==dxt1||format==dxt2||format==dxt3||format==dxt4||format==dxt5) {
        const Word pitch=((x+3)/4)*(format==dxt1?8:16);
        return {pitch,pitch*((y+3)/4)};
    }
    if(format==21u)return {x*4,x*y*4}; // D3DFMT_A8R8G8B8
    return {};
}
inline void classify(Stage stage,Sample& e) noexcept {
    if(stage!=bind && failed(e.hr)){e.flags|=flag(hrFailed);return;}
    if(!e.object)e.flags|=flag(objectNull);
    if(stage==create && e.dimensions!=e.actualDimensions)e.flags|=flag(dimensionMismatch);
    if(stage==lock){
        const auto expected=layout(e.format,e.actualDimensions,e.level);
        e.expectedPitch=expected.pitch;e.expectedBytes=expected.bytes;
        if(!expected.pitch)e.flags|=flag(formatUnknown);
        else {
            if(e.pitch!=expected.pitch)e.flags|=flag(pitchMismatch);
            if(e.copyBytes!=expected.bytes)e.flags|=flag(copyMismatch);
        }
        if(e.zeroed)e.flags|=flag(zeroFill);
        if(!e.level&&!e.zeroed&&e.primary&&e.source!=e.primary)e.flags|=flag(sourceMismatch);
    }
}
inline void publish(Sample& target,const Sample& e) noexcept {
    std::atomic_ref<Word> state(target.state);
    Word expected=0;
    if(!state.compare_exchange_strong(expected,1,std::memory_order_relaxed))return;
    // Do not write the concurrently accessed publication word via ordinary stores.
    target.hr=e.hr;target.descriptor=e.descriptor;target.object=e.object;target.primary=e.primary;
    target.dimensions=e.dimensions;target.actualDimensions=e.actualDimensions;target.length=e.length;
    target.mipZero=e.mipZero;target.descriptorMips=e.descriptorMips;target.loopMips=e.loopMips;
    target.format=e.format;target.level=e.level;target.pitch=e.pitch;target.bits=e.bits;
    target.copyBytes=e.copyBytes;target.source=e.source;target.zeroed=e.zeroed;
    target.expectedPitch=e.expectedPitch;target.expectedBytes=e.expectedBytes;
    target.bindStage=e.bindStage;target.flags=e.flags;
    state.store(2,std::memory_order_release);
}
inline void observe(Row* r,Stage stage,Sample& e) noexcept {
    if(!r)return;
    auto& s=r->stages[stage];uvtrace::inc(s.counters[calls]);
    for(Word i=1;i<counterCount;++i)if(e.flags&(1u<<i))uvtrace::inc(s.counters[i]);
    publish(s.first,e);
    if(e.flags)publish(s.firstAnomaly,e);
}
}