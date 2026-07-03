#pragma once
#include "pch.h"
#include <Snapshot/Snapshot.h>

struct AppFound {
	std::wstring wName;
	std::string name;
	HANDLE process;
	int PID;
	float timeStarted;
	bool isOpen = false;

	AppFound(std::wstring n, HANDLE proc, int p, float time) : wName(n), process(proc), PID(p), timeStarted(time), isOpen(true), name(std::string(n.begin(), n.end())) {}
	AppFound() = default;
};

namespace config {
	extern int WINDOW_X, WINDOW_Y, WINDOW_W, WINDOW_H, SCREEN_W, SCREEN_H;
	extern int FULL_WINDOW_X, FULL_WINDOW_Y;
	extern std::atomic<bool> isRunning;
	extern bool mainWindowOpen;

	extern std::unordered_set<std::wstring> appsSearching;
	//extern std::unordered_map<int, AppFound> appsListed;
	//extern std::set<std::wstring> appsFound;
	extern SnapshotMap<std::wstring, AppFound> appsListedSnapshot;
	extern SnapshotSet<std::wstring> appsFoundSnapshot;
	extern int fps;
	extern bool captureScreen;
	extern bool terminateApps;

	extern std::string url;

	extern std::atomic<float> diffTime;
}
