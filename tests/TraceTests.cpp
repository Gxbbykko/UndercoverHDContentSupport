// Portable test of the trace ABI and telemetry logic. Build against the staged
// pinned project (no game or Windows APIs needed for these unit tests).
#include "UvTrace.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <fstream>
using namespace undercover;
using namespace uvtrace;
constinit Block b=initial();
int main(int argc,char** argv){
    static_assert(sizeof(Block)==281248);
    std::size_t hud=0,mini=0;
    for(Word i=0;i<targetCount;i++){
        auto t=targets[i];assert(i==0||targets[i-1].id<t.id);
        auto* p=find(b,t.id);assert(p==&b.rows[i]);assert(p->target.stock==t.stock&&p->target.hd==t.hd);
        if(t.group==1)hud++;else if(t.group==2)mini++;else assert(false);
    }
    assert(hud==92&&mini==256&&find(b,0)==nullptr&&find(b,0xffffffffu)==nullptr);
    auto* r=find(b,0x0109B45Fu);assert(r);
    apt::Evidence e{};e.vtable=0x00C2F110u;e.scale=0x3F800000;e.resourceId=e.hash=r->target.id;
    e.package=0x001A93CFu;e.dimensions=r->target.hd;
    auto w=e.dimensions&65535u,h=e.dimensions>>16;
    e.exponents=apt::exponent(w)|(apt::exponent(h)<<8);
    e.resourceWidth=e.denominatorX=apt::floatBits(w);e.resourceHeight=e.denominatorY=apt::floatBits(h);
    e.length=e.mipZero=w*h;e.mips=1;
    const char name[]="HUD_RACE_NOW_PC";e.nameLength=sizeof(name);
    for(std::size_t i=0;i<sizeof(name);i++)e.name[i]=name[i];
    auto fix=apt::correction(e);assert(fix.width==apt::floatBits(32)&&fix.height==apt::floatBits(32));
    assert(rejection(*r,e)==policyRejected); // only used when policy returns no correction.
    auto z=e;z.denominatorX=0;assert(rejection(*r,z)==denominatorMismatch);
    z=e;z.resourceWidth=0;assert(rejection(*r,z)==resourceDimensions);
    z=e;z.package=0;assert(rejection(*r,z)==identityMismatch);
    z=e;z.dimensions=1u<<16;assert(rejection(*r,z)==invalidDimensions);
    z=e;z.exponents=0;assert(rejection(*r,z)==exponentMismatch);
    z=e;z.dimensions=r->target.stock;z.exponents=0x0505;z.resourceWidth=z.resourceHeight=z.denominatorX=z.denominatorY=apt::floatBits(32);
    assert(rejection(*r,z)==stockDimensions);
    std::vector<std::thread> threads;
    for(int j=0;j<8;++j)threads.emplace_back([&]{for(int i=0;i<20000;i++){count(b,entered);observe(r,corrected,e,0x1000,0x2000);}});
    for(auto& t:threads)t.join();
    assert(b.header.aggregate[entered]==160000&&r->counts[corrected]==160000);
    assert(r->first[corrected].state==2&&r->first[corrected].dimensions==e.dimensions);
    assert(r->first[corrected].resourceAddress==0x1000&&r->first[corrected].descriptorAddress==0x2000);
    observe(r,corrected,e,0x3000,0x4000);assert(r->first[corrected].resourceAddress==0x1000);
    for(Word i=1;i<reasonCount;++i){observe(r,static_cast<Reason>(i),e,0x1000,0x2000);assert(r->counts[i]==1&&r->first[i].state==2);}
    observe(nullptr,corrected,e,0,0);
    if(argc==2){std::ofstream out(argv[1],std::ios::binary);out.write(reinterpret_cast<const char*>(&b),sizeof b);if(!out)return 1;}
    std::cout<<"PASS: 348 targets, all lookup checks, six rejection gates, all 11 counters, 160000 concurrent observations, immutable first samples, fixed ABI "<<sizeof(Block)<<" bytes\n";
}