#include "../src/RadarGeometryPolicy.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace undercover::radar;
int main() {
    // Exact variable-length name fields from the user-supplied HD descriptor.
    constexpr char carName[19]="MINIMAP_ICON_CAR";
    constexpr char helicopterName[27]="HELICOPTER_MINIMAP_ICON";
    static_assert(validNameField("MINIMAP_ICON_CAR",carName,sizeof(carName)));
    static_assert(validNameField("HELICOPTER_MINIMAP_ICON",helicopterName,sizeof(helicopterName)));
    static_assert(!validNameField("MINIMAP_ICON_CAR",carName,16));
    static_assert(!validNameField("MINIMAP_ICON_CAR",helicopterName,sizeof(helicopterName)));
    static_assert(!validNameField("MINIMAP_ICON_CAR",carName,65));
    static_assert(!validNameField("MINIMAP_ICON_CAR",nullptr,19));
    static_assert(!validNameField("MINIMAP_ICON_CAR",carName,0));

    // Measured enlarged quads and inferred native scale values.
    const float sx=464.0f/1024,sy=528.0f/1024;
    auto c=decide(car,aiReturn,sx,sy,464,528);
    assert(c.decision==Decision::correct && close(c.width,14.5f) && close(c.height,16.5f));
    c=decide(car,otherCarReturn,sx,sy,464,528);
    assert(c.decision==Decision::correct);
    auto h=decide(helicopter,aiReturn,sx,sy,556.8f,633.6f);
    assert(h.decision==Decision::correct && close(h.width,17.4f) && close(h.height,19.8f));
    assert(decide(car,aiReturn,sx,sy,14.5,16.5).decision==Decision::alreadyLogical);
    assert(decide(helicopter,aiReturn,sx,sy,17.4f,19.8f).decision==Decision::alreadyLogical);
    assert(decide(0xE48377CB,aiReturn,sx,sy,22,22).decision==Decision::refused); // waypoint
    assert(decide(0xC5DE4578,aiReturn,sx,sy,165,165).decision==Decision::refused); // backing
    assert(decide(car,0,sx,sy,464,528).decision==Decision::refused);
    assert(decide(helicopter,otherCarReturn,sx,sy,556.8f,633.6f).decision==Decision::refused);
    assert(decide(car,aiReturn,sx,sy,464,16.5).decision==Decision::refused);
    assert(decide(car,aiReturn,std::numeric_limits<float>::quiet_NaN(),sy,464,528).decision==Decision::refused);
    assert(decide(car,aiReturn,sx,sy,512,512).decision==Decision::refused);
    assert(bitmapType(1)&&bitmapType(7)&&bitmapType(9)&&bitmapType(12)&&!bitmapType(2)&&!bitmapType(0));
    std::cout << "RADAR_POLICY_TESTS=PASS\n";
}