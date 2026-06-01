#pragma once
#include <pch.h>

namespace config {
	extern std::atomic<bool> isServiceRunning;
	extern const wchar_t* serviceName;
}