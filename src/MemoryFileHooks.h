#pragma once
#include "NativeHooks.h"
namespace undercover::memoryfile {
// Explicit, semicolon-separated native archive allowlist; max eight candidates.
// Header identity, raw sizes and native filename hash must all match.
native::Result install(HMODULE game, HMODULE self, const wchar_t* gameDirectory,
                      const wchar_t* relativeArchives) noexcept;
unsigned acceptedCount() noexcept;
const char* listState() noexcept;
}