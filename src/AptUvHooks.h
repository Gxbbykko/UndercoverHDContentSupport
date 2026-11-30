#pragma once
#include "NativeHooks.h"
namespace undercover::apt {
native::Result install(HMODULE game, HMODULE self) noexcept;
}