#include "PoolPolicy.h"
#include <cassert>
#include <string>
using namespace undercover::pool;
int main() {
    assert(decide(true,true,true,stockLine,0,0)==Decision::ready);
    assert(decide(false,true,true,stockLine,0,0)==Decision::disabled);
    assert(decide(true,false,true,stockLine,0,0)==Decision::unsupported);
    assert(decide(true,true,false,stockLine,0,0)==Decision::signatureMismatch);
    assert(decide(true,true,true,stockLine,1,managerAddress)==Decision::tooLate);
    assert(decide(true,true,true,stockLine,0,managerAddress)==Decision::tooLate);
    assert(decide(true,true,true,stockLine,1,0)==Decision::tooLate);
    assert(decide(true,true,true,expandedLine,1,managerAddress)==Decision::alreadyConfigured);
    std::string wrong(stockLine); wrong[0]='X';
    assert(decide(true,true,true,wrong,0,0)==Decision::configMismatch);
    wrong=stockLine; wrong[wrong.find("569M")]='6';
    assert(decide(true,true,true,wrong,0,0)==Decision::configMismatch);
    // Exact 569 MiB range in the minidump's allocator and exact hypothetical replacement.
    constexpr auto obj=0x04C60000u;
    assert(nominalBytes(obj,poolVtable,obj+0x80,obj+569*mib)==569*mib);
    assert(nominalBytes(obj,poolVtable,obj+0x80,obj+768*mib)==768*mib);
    assert(nominalBytes(obj,0,obj+0x80,obj+768*mib)==0);
    assert(nominalBytes(obj,poolVtable,obj+0x100,obj+768*mib)==0);
    assert(nominalBytes(obj,poolVtable,obj+0x80,obj+0x40)==0);
    assert(nominalBytes(obj,poolVtable,obj+0x80,obj+768*mib-1)==0);
    assert(nominalBytes(0,poolVtable,0x80,768*mib)==0);
}