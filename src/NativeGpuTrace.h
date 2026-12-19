#pragma once
#include "NativeHooks.h"
namespace undercover::gputrace {
native::Result install(HMODULE game,HMODULE self) noexcept;
}