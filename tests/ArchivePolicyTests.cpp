#include "../src/ArchivePolicy.h"
using namespace undercover::archive;
static_assert(filenameHash("GLOBAL\\GLOBALA.BUN")==0x4C815791u);
static_assert(filenameHash("global/globala.bun")==0x4C815791u);
static_assert(shouldFallback(true,0x460400,0x4C815791,0x4C815791,0x70400,0x70400,0x1234));
static_assert(!shouldFallback(false,0x460400,0x4C815791,0x4C815791,0x70400,0x70400,0x1234));
static_assert(!shouldFallback(true,0x70400,0x4C815791,0x4C815791,0x70400,0x70400,0x1234));
static_assert(!shouldFallback(true,0x460400,0x4C815791,0x4C815791,0x70400,0x70401,0x1234));
static_assert(!shouldFallback(true,0x460400,0x4C815791,0x4C815790,0x70400,0x70400,0x1234));
static_assert(!shouldFallback(true,0x460400,0x4C815791,0x4C815791,0x70400,0x70400,0));
static_assert(allowedPath("GLOBAL\\GLOBALA.BUN"));
static_assert(allowedPath("FRONTEND\\BOOTFLOWTEXTURES.BUN"));
static_assert(allowedPath("LANGUAGES\\LANGUAGETEXTURES.BIN"));
static_assert(!allowedPath("GLOBAL\\..\\A.BUN"));
static_assert(!allowedPath("GLOBAL\\X.EXE"));
static_assert(!allowedPath("C:\\GLOBAL\\X.BUN"));
static_assert(!allowedPath("GLOBAL\\X.BUN:STREAM"));
static_assert(!allowedPath("GLOBAL\\..BUN"));
static_assert(filenameHash("LANGUAGES\\LANGUAGETEXTURES.BIN")==0xDA18A301u);
static_assert(shouldFallback(true,144576,0xDA18A301u,0xDA18A301u,40128,40128,0x1234));
static_assert(!shouldFallback(true,40128,0xDA18A301u,0xDA18A301u,40128,40128,0x1234));
int main() {return 0;}