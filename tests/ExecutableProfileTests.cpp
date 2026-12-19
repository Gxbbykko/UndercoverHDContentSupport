#include "../src/EngineProfile.h"
#include <iostream>

using namespace undercover::engine;
constexpr std::array<std::uint8_t,16> observed{{
    0x7d,0x7b,0x0e,0xce,0x1f,0xe0,0xf5,0x2d,
    0x46,0x22,0x28,0x2c,0x41,0x2b,0x67,0x61
}};
static_assert(identify(10589456, observed) == Profile::titleTest);
static_assert(identify(10584064, observed) == Profile::unsupported);
static_assert(identify(10589455, observed) == Profile::unsupported);
static_assert(identify(10589457, observed) == Profile::unsupported);
static_assert(preferredBase + memorySite.rva == 0x006A5A00);
static_assert(preferredBase + uvSite.rva == 0x0083597C);
static_assert(fengSites.size() + observationSites.size() + 2 == 18);
static_assert(knownLength(10584064) && knownLength(10589456) && !knownLength(0));
constexpr bool verify() noexcept {
    for (auto digest : {executableMd5, executableLaaMd5, executableM02R4Md5}) {
        if (identify(10584064, digest) != Profile::published) return false;
        if (identify(10589456, digest) != Profile::unsupported) return false;
    }
    for (unsigned bit=0; bit<128; ++bit) {
        auto wrong = observed;
        wrong[bit/8] ^= static_cast<std::uint8_t>(1u << (bit%8));
        if (identify(10589456, wrong) != Profile::unsupported) return false;
    }
    for (unsigned mask=0; mask<16; ++mask) {
        const Checks c{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
        if (mayStart(Profile::unsupported,c)) return false;
        if (!mayStart(Profile::published,c)) return false;
        if (mayStart(Profile::titleTest,c) != (mask==15)) return false;
    }
    return true;
}
static_assert(verify());
int main() {
    std::cout << "PASS original identities, exact test pair, 128 single-bit mismatches, all preflight groups\n";
    return verify() ? 0 : 1;
}