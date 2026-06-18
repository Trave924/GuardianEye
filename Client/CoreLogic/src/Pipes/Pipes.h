#pragma once
#include <pch.h>
#include <Config/config.h>

enum MSG_TYPE : uint8_t {
	MT_STATUS_RUNNING,
	MT_STATUS_TIME,
	MT_FRAME_HANDLE,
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
	VAT_HANDLE,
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
	uint64_t data;
};
#pragma pack(pop)

inline Message RunningStatusMessage()
{
	Message msg;
	msg.data = config::isRunning ? 1 : 0;
	msg.header.msgType = MT_STATUS_RUNNING;
	msg.header.type = VAT_BOOL;
	msg.header.size = sizeof(config::isRunning);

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

inline Message FrameHandleMessage(uint64_t frameHandle)
{
	Message msg;
	msg.data = frameHandle;
	msg.header.msgType = MT_FRAME_HANDLE;
	msg.header.type = VAT_HANDLE;
	msg.header.size = sizeof(frameHandle);

	return msg;
}

inline Message FpsMessage(int fps) {
	Message msg;
	msg.data = fps;
	msg.header.msgType = MT_PACKET_FPS;
	msg.header.type = VAT_INT;
	msg.header.size = sizeof(fps);

	return msg;
}

class PipesHandler {
	DWORD written = 0;

	HANDLE pipeWriter;
	HANDLE pipeReader;

	std::wstring clientName;
public:
	PipesHandler(std::wstring clientName) : clientName(clientName) {}
	PipesHandler() = default;
	~PipesHandler() = default;

	void CreatePipe();
	void ReadPipe();
	void Read();
	void WriteMessage(Message msg);
	void ClosePipes() {
		CloseHandle(pipeReader);
		CloseHandle(pipeWriter);
	}
	void ReConnectPipe() {
		std::cout << "waiting for client to connect ..." << std::endl;
		ConnectNamedPipe(pipeWriter, NULL);
		std::cout << "Client connected\n";
	}

	bool isOnline = false;
};