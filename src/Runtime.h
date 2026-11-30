#pragma once
#include <Windows.h>
namespace undercover::runtime {
DWORD WINAPI start(void* module) noexcept;
}