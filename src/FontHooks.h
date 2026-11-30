#pragma once
#include <Windows.h>
namespace undercover::fonts {
// Caller must first validate the executable identity and engine profile.
// Installs the four FEng sites as a single transaction.
enum class InstallResult { installed, busy, refused, rolledBack, rollbackFailed };
InstallResult install(HMODULE game, HMODULE self) noexcept;
const char* describe(InstallResult result) noexcept;
}