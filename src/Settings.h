#pragma once

namespace undercover::settings {
inline constexpr bool Enabled = true;
inline constexpr bool FEngLogicalMetrics = true;
inline constexpr bool AptObjectUV = true;
inline constexpr bool PreferStandaloneArchive = true;
inline constexpr bool ExpandNfsPool = true;
inline constexpr bool RadarLogicalGeometry = true;
inline constexpr bool NativeGpuTrace = true;

inline constexpr wchar_t Standalone[] =
    L"GLOBAL\\GLOBALA.BUN;FRONTEND\\BOOTFLOWTEXTURES.BUN;LANGUAGES\\LANGUAGETEXTURES.BIN";
}