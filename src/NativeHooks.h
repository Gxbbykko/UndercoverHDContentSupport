#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstddef>
namespace undercover::native {
struct Patch { std::uintptr_t va; unsigned length; unsigned char expected[16]; std::uintptr_t destination; };
struct Range { std::uintptr_t first, end; };
enum class Result { installed, refused, busy, rolledBack, rollbackFailed };
Result install(HMODULE game, HMODULE self, const Patch* patches, std::size_t count,
               const Range* ranges, std::size_t rangeCount) noexcept;
const char* describe(Result) noexcept;
}