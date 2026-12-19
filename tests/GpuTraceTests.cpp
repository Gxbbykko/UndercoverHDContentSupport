#include "GpuTrace.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
using namespace undercover;
namespace g=undercover::gputrace;
constinit g::Block block=g::initial();
constexpr g::Word dims(g::Word w,g::Word h){return w|(h<<16);}
int main(int argc,char** argv){
    static_assert(sizeof(g::Block)==311912);
    unsigned hud=0,mini=0;
    for(unsigned i=0;i<uvtrace::targetCount;++i){
        auto t=uvtrace::targets[i];assert(g::find(block,t.id)==&block.rows[i]);
        if(t.group==1)hud++;else if(t.group==2)mini++;else assert(false);
    }
    assert(hud==92&&mini==256&&g::find(block,0)==nullptr&&g::find(block,0xffffffff)==nullptr);
    static_assert(g::layout(g::dxt1,dims(2048,2048),0).pitch==4096);
    static_assert(g::layout(g::dxt1,dims(2048,2048),0).bytes==2097152);
    static_assert(g::layout(g::dxt5,dims(1024,1024),0).pitch==4096);
    static_assert(g::layout(g::dxt3,dims(1024,1024),0).bytes==1048576);
    static_assert(g::layout(g::dxt3,dims(1024,1024),10).bytes==16);
    static_assert(g::layout(21,dims(256,256),0).pitch==1024);
    static_assert(g::layout(21,dims(256,256),0).bytes==262144);
    static_assert(g::layout(0,dims(1024,1024),0).pitch==0);
    static_assert(g::layout(g::dxt1,dims(0,1024),0).pitch==0);
    static_assert(g::layout(g::dxt1,dims(1024,1024),17).pitch==0);
    g::Sample e{};e.object=0x1000;e.primary=e.source=0x2000;e.descriptor=0x3000;
    e.dimensions=e.actualDimensions=dims(1024,1024);e.format=g::dxt5;e.pitch=4096;e.copyBytes=1048576;
    g::classify(g::lock,e);assert(e.flags==0&&e.expectedBytes==1048576&&e.expectedPitch==4096);
    auto z=e;z.pitch=8192;g::classify(g::lock,z);assert(z.flags==g::flag(g::pitchMismatch));
    auto* r=g::find(block,0x0109B45F);assert(r);
    g::observe(r,g::lock,e);g::observe(r,g::lock,z);
    assert(r->stages[g::lock].first.pitch==4096&&r->stages[g::lock].firstAnomaly.pitch==8192);
    z=e;z.copyBytes/=2;g::classify(g::lock,z);assert(z.flags==g::flag(g::copyMismatch));
    z=e;z.source=0x3000;g::classify(g::lock,z);assert(z.flags==g::flag(g::sourceMismatch));
    z=e;z.zeroed=1;g::classify(g::lock,z);assert(z.flags==g::flag(g::zeroFill));
    z=e;z.hr=0x8876086C;g::classify(g::lock,z);assert(z.flags==g::flag(g::hrFailed));
    z=e;z.actualDimensions=dims(32,32);g::classify(g::create,z);assert(z.flags==g::flag(g::dimensionMismatch));
    z=e;z.object=0;g::classify(g::bind,z);assert(z.flags==g::flag(g::objectNull));
    z=e;z.format=0;g::classify(g::lock,z);assert(z.flags==g::flag(g::formatUnknown));
    std::vector<std::thread> threads;
    for(unsigned j=0;j<8;++j)threads.emplace_back([&]{for(unsigned i=0;i<20000;++i){
        g::Sample x=e;g::observe(r,g::create,x);
    }});
    for(auto& th:threads)th.join();
    assert(r->stages[g::create].counters[g::calls]==160000&&r->stages[g::create].first.state==2);
    assert(r->stages[g::lock].counters[g::calls]==2&&r->stages[g::lock].counters[g::pitchMismatch]==1);
    assert(r->stages[g::lock].first.pitch==4096&&r->stages[g::lock].firstAnomaly.pitch==8192);
    if(argc==2){std::ofstream f(argv[1],std::ios::binary);f.write(reinterpret_cast<const char*>(&block),sizeof block);if(!f)return 1;}
    std::cout<<"PASS: 348 targets, layout tests, anomaly flags, 160000 concurrent observations, fixed ABI "<<sizeof(block)<<" bytes\n";
}