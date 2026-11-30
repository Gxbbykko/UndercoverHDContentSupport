#include "../src/ContentPolicy.h"
#include "../src/FontMetrics.h"
#include "../src/EngineProfile.h"
#include <iostream>
using namespace undercover;
static_assert(content::eligible({2048,1024}));
static_assert(!content::eligible({2049,1024}));
static_assert(!content::eligible({0,1}));
static_assert(content::bc2bc3LevelZero({2048,2048})->bytes == 4194304);
static_assert(content::bc2bc3LevelZero({64,256})->bytes == 16384);
static_assert(!content::bc2bc3LevelZero({65,256}));
static_assert(!content::normalize({256,256},{0,0,257,32}));
static_assert(content::normalize({256,128},{16,8,32,16})->left == content::normalize({1024,256},{64,16,128,32})->left);
static_assert(content::normalize({256,128},{16,8,32,16})->top == content::normalize({1024,256},{64,16,128,32})->top);
static_assert(fonts::fengScale(0x94AF4029,{256,256})->x == 1);
static_assert(fonts::fengScale(0x94AF4029,{2048,2048})->y == 8);
static_assert(fonts::fengScale(0x2BD9F6BD,{1024,1024})->x == 2);
static_assert(fonts::fengScale(0x2BD9F6BD,{1024,1024})->y == 4);
static_assert(fonts::fengScale(0x2BD9F6BD,{512,1024})->x == 1);
static_assert(!fonts::fengScale(0x94AF4029,{768,768}));
static_assert(!fonts::fengScale(0x94AF4029,{128,128}));
static_assert(!fonts::fengScale(0x94AF4029,{4096,4096}));
static_assert(!fonts::fengScale(0x317B951F,{1024,1024}));
static_assert(!fonts::fengScale(0,{512,512}));
static_assert(fonts::logicalExtent(0x2BD9F6BD,{1024,1024},40,80)->width == 20);
static_assert(fonts::logicalExtent(0x2BD9F6BD,{1024,1024},40,80)->height == 20);
static_assert(!fonts::logicalExtent(0x94AF4029,{512,512},513,2));
static_assert(engine::preferredBase + engine::fengSites[0].rva == 0x005505C3);
static_assert(fonts::inverseFloatBits(1)==0x3F800000u);
static_assert(fonts::inverseFloatBits(2)==0x3F000000u);
static_assert(fonts::inverseFloatBits(4)==0x3E800000u);
static_assert(fonts::inverseFloatBits(8)==0x3E000000u);
static_assert(fonts::inverseDoubleBits(1)==0x3FF0000000000000ull);
static_assert(fonts::inverseDoubleBits(2)==0x3FE0000000000000ull);
static_assert(fonts::inverseDoubleBits(4)==0x3FD0000000000000ull);
static_assert(fonts::inverseDoubleBits(8)==0x3FC0000000000000ull);
static_assert(fonts::fengScale(0x2BD9F6BD,{2048,2048})->x==4);
static_assert(fonts::fengScale(0x2BD9F6BD,{2048,2048})->y==8);
static_assert(fonts::fengScale(0x07343650,{512,512})->x == 1);
static_assert(fonts::fengScale(0x07343650,{1024,2048})->x == 2);
static_assert(fonts::fengScale(0x07343650,{1024,2048})->y == 4);
static_assert(fonts::fengScale(0xEA23AE36,{128,128})->x == 1);
static_assert(fonts::fengScale(0xEA23AE36,{1024,1024})->y == 8);
static_assert(fonts::logicalExtent(0xEA23AE36,{512,512},56,84)->width == 14);
static_assert(fonts::logicalExtent(0xEA23AE36,{512,512},56,84)->height == 21);
static_assert(!fonts::fengScale(0x07343650,{768,768}));
static_assert(!fonts::fengScale(0xEA23AE36,{2048,2048}));
static_assert([] { for (const auto& a : fonts::apt) if (fonts::fengScale(a.hash,a.stock)) return false; return true; }());
static_assert(engine::observationSites.size()==12);
static_assert(engine::fengSites[1].rva+engine::fengSites[1].length==0x15065B);
static_assert(engine::fengSites[3].rva+engine::fengSites[3].length==0x1507E0);
int main(){ std::cout << "46 compile-time policy/profile assertions passed. No runtime engine tests performed.\n"; }