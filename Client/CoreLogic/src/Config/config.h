#pragma once
#include "pch.h"
#include <SnapShot/SnapShot.h>


struct SIO_boolValue {
	std::string socketName;
	bool value;

	SIO_boolValue() = default;
	SIO_boolValue(std::string s, bool v) : socketName(s), value(v) {}
};


struct AppFound {
	std::wstring wName;
	std::string name;
	HANDLE process;
	int PID;
	float timeStarted;
	bool isOpen = false;
	bool paused = false;

	std::string lastState = "nothing";
	std::string state = "nothing";

	float downlaod = 0;
	float upload = 0;

	AppFound(std::wstring n, HANDLE proc, int p, float time) : wName(n), process(proc), PID(p), timeStarted(time), isOpen(true), name(std::string(n.begin(), n.end())), paused(false) {}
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
	AppTCP(DWORD pid, uint64_t download, uint64_t upload, std::wstring wName) : PID(pid), download(download), upload(upload), wName(wName), name(std::string(wName.begin(), wName.end())){}
	AppTCP() = default;
};
#pragma pack(pop)

struct TimeEvent {
	std::string name;
	int hours = 0;
	int mins = 0;
	std::string action;
	std::vector<std::string>apps;
	int stopFreezeInMins = 5;
	
	bool state = true;

	bool operator <(TimeEvent e) {
		return ((this->hours * 60 + this->mins) < (e.hours * 60 + e.mins));
	}
};

struct AppCommand {
	std::wstring name;
	std::string command = "nothing";
};


enum TIME_ACTION {
	TA_NOTHING,
	TA_FREEZE,
	TA_TERMINATE
};

namespace config {
	extern int WINDOW_X, WINDOW_Y, WINDOW_W, WINDOW_H, SCREEN_W, SCREEN_H;
	extern int FULL_WINDOW_X, FULL_WINDOW_Y;
	extern std::atomic<bool> isRunning;
	extern bool mainWindowOpen;

	extern std::unordered_set<std::wstring> appsSearching;
	extern int fps;
	extern EventValue<bool> captureScreen;

	extern std::string url;

	extern const wchar_t* serviceName;
	extern std::atomic<float> tick;

	extern std::queue<SIO_boolValue> SocketsQueue;

	extern SnapshotMap<DWORD, AppTCP> TcpAppsSnapshot;

	extern EventAtomicValue<bool> isServiceRunning;
	extern EventAtomicValue<bool> autoOpenCore;

	extern std::atomic<int> selectedItemAction;

	extern std::string version;
	extern EventAtomicValue<bool> updateNow;

	extern EventAtomicValue<bool> prayTimeReady;
	extern 	std::unordered_map<std::string, std::pair<int, int>> prayTimeData;

	extern Snapshot<std::vector<TimeEvent>> timesSnapshot;

	extern EventAtomicValue<bool> getData;

	extern Snapshot<std::queue<AppCommand>> appsCommands;

	extern std::mutex mutex;

	extern std::atomic<TIME_ACTION> timeAction;
	extern std::vector<std::wstring> timeActionApps;
}


enum MSG_TYPE : uint8_t {
	MT_STATUS_RUNNING,
	MT_STATUS_TIME,
	MT_STATUS_APP,
	MT_STATUS_APP_FOUND,
	MT_STATUS_APP_REMOVE,
	MT_STATUS_APP_DATA_USAGE,
	MT_STATUS_APP_DATA_USAGE_WITH_NAME,
	MT_FRAME_HANDLE,
	MT_PACKET_BUFFER,
	MT_PACKET_FPS,
	MT_SETTINGS_APP_NAME,
	MT_SETTINGS_REMOVE_APP_NAME,
	MT_SETTINGS_STOP_SERVICE,
	MT_SETTINGS_STOP_UI,
	MT_SETTINGS_CORE_AUTO_OPEN,
	MT_SETTINGS_SELECETED_APPS_ACTION,
	MT_SETTINGS_TIME_NAMES,
	MT_SETTINGS_OPEN_UI,
};
