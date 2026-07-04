#pragma once
#include "pch.h"

struct SIO_boolValue {
	std::string socketName;
	bool value;

	SIO_boolValue() = default;
	SIO_boolValue(std::string s, bool v) : socketName(s), value(v) {}
};

namespace config {
	extern int WINDOW_X, WINDOW_Y, WINDOW_W, WINDOW_H, SCREEN_W, SCREEN_H;
	extern int FULL_WINDOW_X, FULL_WINDOW_Y;
	extern std::atomic<bool> isRunning;
	extern bool mainWindowOpen;

	extern std::unordered_set<std::wstring> appsSearching;
	extern std::unordered_set<std::wstring> appsListed;
	extern int fps;
	extern bool captureScreen;
	extern std::atomic<bool> terminateApps;

	extern std::string url;

	extern const wchar_t* serviceName;
	extern std::atomic<float> tick;

	extern std::queue<SIO_boolValue> SocketsQueue;
}

struct AppFound {
	std::wstring wName;
	std::string name;
	HANDLE process;
	int PID;
	float timeStarted;
	bool isOpen = false;

	AppFound(std::wstring n, HANDLE proc, int p, float time) : wName(n), process(proc), PID(p), timeStarted(time), isOpen(true) ,name(std::string(n.begin(),n.end())){}
	AppFound() = default;
};

enum MSG_TYPE : uint8_t {
	MT_STATUS_RUNNING,
	MT_STATUS_TIME,
	MT_STATUS_APP,
	MT_STATUS_APP_REMOVE,
	MT_FRAME_HANDLE,
	MT_PACKET_BUFFER,
	MT_PACKET_FPS,
	MT_SETTINGS_APP_NAME,
	MT_SETTINGS_REMOVE_APP_NAME,
	MT_SETTINGS_TERMINATE,
};