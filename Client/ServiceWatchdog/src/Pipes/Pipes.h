#pragma once
#include <pch.h>
#include <Config/config.h>

enum MSG_TYPE : uint8_t {
	MT_STATUS_RUNNING,
	MT_STATUS_TIME,
	MT_PACKET_BUFFER,
	MT_PACKET_FPS,
	MT_SETTINGS,
};

enum VarType : uint8_t {
	VAT_BOOL,
	VAT_INT,
	VAT_FLOAT,
	VAT_STRING,
	VAT_BUFFER,
	VAT_ARRAY,
	VAT_SET_STRING,
};

#pragma pack(push,1)
struct HeaderMessage {
	uint8_t msgType;
	uint8_t type;
	uint32_t size;
};
#pragma pack(pop)


#pragma pack(push,1)
struct Message {
	HeaderMessage header;
	uint32_t data;
};
#pragma pack(pop)

inline Message RunningStatusMessage()
{
	Message msg;
	msg.data = config::isServiceRunning ? 1 : 0;
	msg.header.msgType = MT_STATUS_RUNNING;
	msg.header.type = VAT_BOOL;
	msg.header.size = sizeof(config::isServiceRunning);

	return msg;
}

inline Message TimeStatusMessage(float tick)
{
	Message msg;
	msg.data = tick;
	msg.header.msgType = MT_STATUS_TIME;
	msg.header.type = VAT_FLOAT;
	msg.header.size = sizeof(tick);

	return msg;
}


class PipesHandler {
	OVERLAPPED write = {};
	OVERLAPPED read = {};
	DWORD written = 0;
	HANDLE pipe;

public:
	PipesHandler() = default;
	~PipesHandler() = default;

	void ReadPipe();
	bool CheckPipe();
	void WriteMessage(Message msg);
	void ClosePipe() {
		CloseHandle(pipe);
	}
	
};