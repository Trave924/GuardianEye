#include "pch.h"

namespace config {
	int WINDOW_X = 0, WINDOW_Y = 0, WINDOW_W = 800, WINDOW_H = 600, SCREEN_W = GetSystemMetrics(SM_CXSCREEN) , SCREEN_H = GetSystemMetrics(SM_CYSCREEN);
	std::atomic<bool> isRunning = true;
	bool mainWindowOpen = true;

	std::set<std::wstring> appsSearching;
	std::set<std::wstring> appsFound;
	int fps = 1;
	bool captureScreen = true;
	bool terminateApps = false;

	std::string url = "http://127.0.0.1:4000";
}