#include <pch.h>

namespace config {
	std::atomic<bool> isServiceRunning = true;
	const wchar_t* serviceName = L"GuardianService";
	std::atomic<bool> autoOpenCore = true;
	std::atomic<bool> openUI = true;
}