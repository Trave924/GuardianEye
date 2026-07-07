#pragma once
#include <pch.h>

namespace config {
	extern std::atomic<bool> isServiceRunning;
	extern const wchar_t* serviceName;
}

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