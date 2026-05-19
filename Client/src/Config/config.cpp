#include "pch.h"

namespace config {
	int WINDOW_X = 0, WINDOW_Y = 0, WINDOW_W = 800, WINDOW_H = 600;
	std::atomic<bool> isRunning = true;
	bool mainWindowOpen = true;

	std::set<std::wstring> appsSearching;
	std::set<std::wstring> appsFound;
	int fps = 30;
	bool captureScreen = true;
	bool terminateApps = false;
}