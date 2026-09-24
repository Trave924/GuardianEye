#include "pch.h"
#include "config.h"

namespace config {
	int WINDOW_X = 0, WINDOW_Y = 0, WINDOW_W = 800, WINDOW_H = 600, SCREEN_W = GetSystemMetrics(SM_CXSCREEN) , SCREEN_H = GetSystemMetrics(SM_CYSCREEN);
	int FULL_WINDOW_X = 800, FULL_WINDOW_Y = 600;
	std::atomic<bool> isRunning = true;
	bool mainWindowOpen = true;

	std::unordered_set<std::wstring> appsSearching;
	std::unordered_set<std::wstring> appsListed;
	int fps = 1;
	EventValue<bool> captureScreen = true;
	std::string url = "http://127.0.0.1:3000";

	const wchar_t* serviceName = L"GuardianEyeService";
	std::atomic<float> tick = 0.f;

	std::queue<SIO_boolValue> SocketsQueue;

	SnapshotMap<DWORD, AppTCP> TcpAppsSnapshot;

	EventAtomicValue<bool> isServiceRunning = true;
	EventAtomicValue<bool> autoOpenCore = true;

	std::atomic<int> selectedItemAction;

	std::string version = "0.9.1";
	EventAtomicValue<bool> updateNow = false;
}