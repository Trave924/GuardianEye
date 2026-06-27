#pragma once
#include "pch.h"

namespace config {
	extern int WINDOW_X, WINDOW_Y, WINDOW_W, WINDOW_H, SCREEN_W, SCREEN_H;
	extern int FULL_WINDOW_X, FULL_WINDOW_Y;
	extern std::atomic<bool> isRunning;
	extern bool mainWindowOpen;

	extern std::unordered_set<std::wstring> appsSearching;
	extern std::unordered_set<std::wstring> appsListed;
	extern int fps;
	extern bool captureScreen;
	extern bool terminateApps;

	extern std::string url;

	extern const wchar_t* serviceName;
}

struct AppFound {
	std::wstring name;
	HANDLE process;
	int PID;
	float timeStarted;
	bool isOpen = false;

	AppFound(std::wstring n, HANDLE proc, int p, float time) : name(n), process(proc), PID(p), timeStarted(time), isOpen(true) {}
	AppFound() = default;
};