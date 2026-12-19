#pragma once
#include "NativeHooks.h"
namespace undercover::radar {
native::Result install(HMODULE game, HMODULE self) noexcept;
}