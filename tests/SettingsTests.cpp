#include "../src/Settings.h"
#include <string_view>

using namespace undercover::settings;
static_assert(Enabled);
static_assert(FEngLogicalMetrics);
static_assert(AptObjectUV);
static_assert(PreferStandaloneArchive);
static_assert(ExpandNfsPool);
static_assert(RadarLogicalGeometry);
static_assert(NativeGpuTrace);
static_assert(std::wstring_view(Standalone) ==
    L"GLOBAL\\GLOBALA.BUN;FRONTEND\\BOOTFLOWTEXTURES.BUN;LANGUAGES\\LANGUAGETEXTURES.BIN");

int main() { return 0; }