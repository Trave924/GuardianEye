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


#pragma pack(push, 1)
struct AppTCP
{
	std::wstring wName;
	std::string name;
	DWORD PID;
	float download = 0;
	float upload = 0;

	AppTCP(DWORD pid, uint64_t download, uint64_t upload) : PID(pid), download(download), upload(upload) {}
	AppTCP(DWORD pid, uint64_t download, uint64_t upload, std::wstring wName) : PID(pid), download(download), upload(upload), wName(wName), name(std::string(wName.begin(), wName.end())) {}
	AppTCP() = default;
};
#pragma pack(pop)

namespace config {
	extern int WINDOW_X, WINDOW_Y, WINDOW_W, WINDOW_H, SCREEN_W, SCREEN_H;
	extern int FULL_WINDOW_X, FULL_WINDOW_Y;
	extern std::atomic<bool> isRunning;
	extern bool mainWindowOpen;

	extern std::unordered_set<std::wstring> appsSearching;
	//extern std::unordered_map<int, AppFound> appsListed;
	//extern std::set<std::wstring> appsFound;
	extern SnapshotMap<std::wstring, AppFound> appsListedSnapshot;
	extern 	SnapshotMap<std::wstring, AppFound> appsFoundSnapshot;
	extern int fps;
	extern bool captureScreen;
	extern bool terminateApps;

	extern std::string url;

	extern std::atomic<float> diffTime;

	extern SnapshotMap<DWORD, AppTCP> TcpAppsSnapshot;
}
