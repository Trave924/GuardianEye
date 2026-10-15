#pragma once
#include <pch.h>

namespace config {
	extern std::atomic<bool> isServiceRunning;
	extern const wchar_t* serviceName;
	extern std::atomic<bool> autoOpenCore;
	extern std::atomic<bool> openUI;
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



#pragma pack(push, 1)
struct TCP
{
	DWORD PID;
	DWORD Size;
	int Type; // 0 = download , 1 = upload

	TCP(DWORD pid, DWORD size, int type) : PID(pid), Size(size), Type(type) {}
	TCP() = default;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct AppTCP
{
	DWORD PID;
	float download = 0;
	float upload = 0;

	AppTCP(DWORD pid, uint64_t download, uint64_t upload) : PID(pid), download(download), upload(upload) {}
	AppTCP() = default;
};
#pragma pack(pop)
