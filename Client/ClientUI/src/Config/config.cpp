#include "pch.h"
#include "config.h"

namespace config {
	int WINDOW_X = 0, WINDOW_Y = 0, WINDOW_W = 800, WINDOW_H = 600, SCREEN_W = GetSystemMetrics(SM_CXSCREEN), SCREEN_H = GetSystemMetrics(SM_CYSCREEN);
	int FULL_WINDOW_X = 800, FULL_WINDOW_Y = 600;
	std::atomic<bool> isRunning = true;
	bool mainWindowOpen = true;

	std::unordered_set<std::wstring> appsSearching;
	//std::unordered_map<int, AppFound> appsListed;
	//std::set<std::wstring> appsFound;
	SnapshotMap<std::wstring, AppFound> appsListedSnapshot;
	SnapshotMap<std::wstring, AppFound> appsFoundSnapshot;
	//SnapshotSet<std::wstring> appsFoundSnapshot;
	int fps = 1;
	bool captureScreen = true;

	std::string url = "http://127.0.0.1:4000";
	std::atomic<float> diffTime = 0.f;

	SnapshotMap<DWORD, AppTCP> TcpAppsSnapshot;

	Snapshot<std::vector<TimeEvent>>timesSnapshot;
	bool addPrayTimes = true;
}