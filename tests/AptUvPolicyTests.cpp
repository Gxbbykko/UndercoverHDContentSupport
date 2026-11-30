#include "../src/AptUvPolicy.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <initializer_list>

namespace {
using namespace undercover::apt;
unsigned checks = 0;
void check(bool ok, const char* name, const char* test) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s (%s)\n", test, name);
        std::exit(EXIT_FAILURE);
    }
}
unsigned bytes(unsigned w, unsigned h, unsigned layout) {
    if (layout == 4) return w * h * 4;
    return ((w + 3) / 4) * ((h + 3) / 4) * (layout == 1 ? 8 : 16);
}
Evidence evidence(const StockReference& r, unsigned w, unsigned h,
                  unsigned layout, unsigned tail, unsigned mips) {
    Evidence e{};
    e.vtable = 0x00C2F110u;
    e.scale = 0x3F800000u;
    e.hash = e.resourceId = r.hash;
    e.package = 0x001A93CFu;
    e.resourceWidth = e.denominatorX = floatBits(w);
    e.resourceHeight = e.denominatorY = floatBits(h);
    e.dimensions = w | (h << 16);
    e.exponents = exponent(w) | (exponent(h) << 8);
    e.mipZero = bytes(w, h, layout);
    e.mips = mips;
    e.length = tail;
    for (unsigned i = 0; i < mips; ++i) {
        e.length += bytes(w, h, layout);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    e.nameLength = static_cast<unsigned>(std::strlen(r.name) + 1);
    check(e.nameLength <= sizeof(e.name), r.name, "name fits evidence");
    std::memcpy(e.name, r.name, e.nameLength);
    return e;
}
void reject(const Evidence& e, const char* name, const char* test) {
    const auto c = correction(e);
    check(c.width == 0 && c.height == 0, name, test);
}
}

int main() {
    using namespace undercover::apt;
    unsigned entries = 0, accepted = 0;
    for (const auto& r : registry) {
        check(entries == 0 || registry[entries - 1].hash <= r.hash, r.name, "sorted hash index");
        ++entries;
        unsigned cases = 0;
        for (unsigned layout : {1u, 2u, 4u}) {
            for (unsigned tail : {0u, 8u}) {
                if (!((tail ? r.tail8Mask : r.layoutMask) & layout)) continue;
                reject(evidence(r, r.logicalWidth, r.logicalHeight, layout, tail, 1), r.name, "stock size");
                for (unsigned factor = 2; factor <= 64; factor *= 2) {
                    const unsigned w = r.logicalWidth * factor, h = r.logicalHeight * factor;
                    if (w > 2048 || h > 2048) break;
                    for (unsigned mips : {1u, 1u + exponent(w > h ? w : h)}) {
                        const auto e = evidence(r, w, h, layout, tail, mips);
                        const auto fix = correction(e);
                        check(fix.width == floatBits(r.logicalWidth) && fix.height == floatBits(r.logicalHeight), r.name, "valid upscale");
                        ++cases; ++accepted;
                        auto bad = e; bad.hash ^= 0x80000000u; reject(bad, r.name, "resource/hash mismatch");
                        bad = e; bad.name[0] ^= 1; reject(bad, r.name, "wrong name");
                        bad = e; bad.nameLength = 0; reject(bad, r.name, "missing name");
                        bad = e; bad.denominatorX = fix.width; reject(bad, r.name, "already normalized");
                        bad = e; bad.vtable = 0; reject(bad, r.name, "wrong vtable");
                        bad = e; bad.package ^= 1; reject(bad, r.name, "wrong package");
                        bad = e; ++bad.length; reject(bad, r.name, "wrong payload length");
                        bad = e; ++bad.mipZero; reject(bad, r.name, "wrong mip zero");
                        bad = e; bad.mips = 0; reject(bad, r.name, "zero mip count");
                        bad = e; bad.mips = 32; reject(bad, r.name, "excessive mip count");
                        bad = e; bad.scale = 0; reject(bad, r.name, "wrong scale");
                        bad = e; bad.dimensions = 0; reject(bad, r.name, "zero dimensions");
                        bad = e; bad.exponents ^= 1; reject(bad, r.name, "wrong exponents");
                        bad = e; bad.resourceWidth = 0; reject(bad, r.name, "wrong resource dimensions");
                    }
                }
                if (r.logicalWidth * 2u <= 2048)
                    reject(evidence(r, r.logicalWidth * 2u, r.logicalHeight, layout, tail, 1), r.name, "nonuniform scaling");
                reject(evidence(r, 4096, 4096, layout, tail, 1), r.name, "oversize");
            }
        }
        check(cases != 0, r.name, "entry has valid test coverage");
    }
    check(entries == std::size(registry), "registry", "all entries covered");
    std::printf("APT_POLICY_PASS=%u entries; %u valid cases; %u checks\n", entries, accepted, checks);
}
