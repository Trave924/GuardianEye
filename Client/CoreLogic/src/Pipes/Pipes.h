#pragma once
#include <pch.h>
#include <Config/config.h>

enum VarType : uint8_t {
	VAT_BOOL,
	VAT_INT,
	VAT_FLOAT,
	VAT_STRING,
	VAT_WSTRING,
	VAT_BUFFER,
	VAT_ARRAY,
	VAT_SET_STRING,
	VAT_HANDLE,
	VAT_APP,
};

#pragma pack(push,1)
struct HeaderMessage {
	uint8_t msgType;
	uint8_t type;
	uint32_t size;
};
#pragma pack(pop)


//#pragma pack(push,1)
struct Message {
	HeaderMessage header;
	std::vector<uint8_t> payload;
	//uint64_t data;
};
//#pragma pack(pop)

template<typename T>
static void WriteData(std::vector<uint8_t>& buffer, const T& value) {
	const uint8_t* ptr = reinterpret_cast<const uint8_t*> (&value);

	buffer.insert(buffer.end(), ptr, ptr + sizeof(T));
}

static void WriteString(std::vector<uint8_t>& buffer, const std::string& str) {
	uint32_t len = static_cast<uint32_t>(str.size());
	WriteData(buffer, len);
	const uint8_t* ptr = reinterpret_cast<const uint8_t*>(str.data());
	buffer.insert(buffer.end(), ptr, ptr + len);
}

static void WriteWideString(std::vector<uint8_t>& buffer, const std::wstring& str) {
	uint32_t len = static_cast<uint32_t>(str.size());
	WriteData(buffer, len);
	const uint8_t* ptr = reinterpret_cast<const uint8_t*>(str.data());
	buffer.insert(buffer.end(),ptr,ptr + len * sizeof(wchar_t));
}

template<typename T>
static T ReadData(const std::vector<uint8_t>& buffer, size_t& offset) {
	if (offset + sizeof(T) > buffer.size())
		assert(false && "bad packet");
	T value;
	memcpy(&value, buffer.data() + offset, sizeof(T));
	offset += sizeof(T);

	return value;
}

static std::string ReadString(const std::vector<uint8_t>& buffer, size_t& offset) {
	uint32_t len = ReadData<uint32_t>(buffer, offset);
	const char* ptr = reinterpret_cast<const char*>(buffer.data() + offset);
	std::string str(ptr, len);
	offset += len;

	return str;
}

static std::wstring ReadWideString(const std::vector<uint8_t>& buffer, size_t& offset) {
	uint32_t len = ReadData<uint32_t>(buffer, offset);
	std::wstring str(len, L'\0');
	std::memcpy(str.data(), buffer.data() + offset, len * sizeof(wchar_t));
	offset += len * sizeof(wchar_t);

	return str;
}

inline Message RunningStatusMessage()
{
	Message msg;
	WriteData<bool>(msg.payload, config::isRunning);
	//msg.data = config::isRunning ? 1 : 0;
	msg.header.msgType = MT_STATUS_RUNNING;
	msg.header.type = VAT_BOOL;
	msg.header.size = msg.payload.size();

	return msg;
}

inline Message TimeStatusMessage(float tick)
{
	Message msg;
	WriteData<float>(msg.payload, tick);
	//msg.data = tick;
	msg.header.msgType = MT_STATUS_TIME;
	msg.header.type = VAT_FLOAT;
	msg.header.size = msg.payload.size();

	return msg;
}

//inline Message FrameHandleMessage(uint64_t frameHandle)
//{
//	Message msg;
//	msg.data = frameHandle;
//	msg.header.msgType = MT_FRAME_HANDLE;
//	msg.header.type = VAT_HANDLE;
//	msg.header.size = sizeof(frameHandle);
//
//	return msg;
//}

inline Message FpsMessage(int fps) {
	Message msg;
	WriteData<int>(msg.payload, fps);
	//msg.data = fps;
	msg.header.msgType = MT_PACKET_FPS;
	msg.header.type = VAT_INT;
	msg.header.size = msg.payload.size();

	return msg;
}

inline Message AppMessage(AppFound& app) {
	Message msg;
	WriteData<bool>(msg.payload, app.isOpen);
	WriteString(msg.payload, app.name);
	WriteWideString(msg.payload, app.wName);
	WriteData<int>(msg.payload, app.PID);
	WriteData<float>(msg.payload, app.timeStarted);

	msg.header.size = msg.payload.size();
	msg.header.type = VAT_APP;
	msg.header.msgType = MT_STATUS_APP;

	return msg;
}

inline Message AppNameSearchMessage(std::string& name) {
	Message msg;
	WriteString(msg.payload, name);

	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_SETTINGS_APP_NAME;
	msg.header.type = VAT_STRING;

	return msg;
}

inline Message AppFoundName(const std::wstring& name) {
	Message msg;
	WriteWideString(msg.payload, name);

	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_SETTINGS_APP_NAME;
	msg.header.type = VAT_WSTRING;

	return msg;
}
inline Message vectorFinished(MSG_TYPE type) {
	Message msg;
	WriteData<bool>(msg.payload, 1);
	msg.header.size = msg.payload.size();
	msg.header.msgType = type;
	msg.header.type = VAT_BOOL;

	return msg;
}

inline Message RemoveAppNameSearchMessage(std::wstring& name) {
	Message msg;
	WriteWideString(msg.payload, name);

	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_SETTINGS_REMOVE_APP_NAME;
	msg.header.type = VAT_WSTRING;

	return msg;
}

inline Message RemoveAppMessage(std::wstring& name) {
	Message msg;
	WriteWideString(msg.payload, name);

	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_STATUS_APP_REMOVE;
	msg.header.type = VAT_WSTRING;

	return msg;
}

inline Message TcpVectorMessage(AppTCP& app) {
	Message msg;
	WriteData<DWORD>(msg.payload, app.PID);
	WriteData<float>(msg.payload, app.download);
	WriteData<float>(msg.payload, app.upload);
	msg.header.msgType = MT_STATUS_APP_DATA_USAGE;
	msg.header.type = VAT_APP;
	msg.header.size = msg.payload.size();

	return msg;
}

inline Message TcpVectorMessageWithName(AppTCP& app) {
	Message msg;
	WriteData<DWORD>(msg.payload, app.PID);
	WriteData<float>(msg.payload, app.download);
	WriteData<float>(msg.payload, app.upload);
	WriteWideString(msg.payload, app.wName);
	msg.header.msgType = MT_STATUS_APP_DATA_USAGE_WITH_NAME;
	msg.header.type = VAT_APP;
	msg.header.size = msg.payload.size();

	return msg;
}

inline Message StopServiceMessage() {
	Message msg;
	WriteData<bool>(msg.payload, true);
	msg.header.msgType = MT_SETTINGS_STOP_SERVICE;
	msg.header.type = VAT_BOOL;
	msg.header.size = msg.payload.size();

	return msg;
}
inline Message StopUiMessage() {
	Message msg;
	WriteData<bool>(msg.payload, true);
	msg.header.msgType = MT_SETTINGS_STOP_UI;
	msg.header.type = VAT_BOOL;
	msg.header.size = msg.payload.size();

	return msg;
}



inline Message AutoOpenCoreMessage(bool value) {
	Message msg;
	WriteData<bool>(msg.payload, value);
	msg.header.msgType = MT_SETTINGS_CORE_AUTO_OPEN;
	msg.header.type = VAT_BOOL;
	msg.header.size = msg.payload.size();

	return msg;
}

inline Message AppFoundMessage(AppFound& app) {
	Message msg;
	WriteString(msg.payload, app.name);
	WriteWideString(msg.payload, app.wName);
	WriteData<int>(msg.payload, app.PID);
	WriteData<float>(msg.payload, app.timeStarted);

	msg.header.size = msg.payload.size();
	msg.header.type = VAT_APP;
	msg.header.msgType = MT_STATUS_APP_FOUND;

	return msg;
}

inline Message TimeNameMessage(std::string name, int hour, int min, bool state) {
	Message msg;
	WriteString(msg.payload, name);
	WriteData<int>(msg.payload, hour);
	WriteData<int>(msg.payload, min);
	WriteData<bool>(msg.payload, state);

	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_SETTINGS_TIME_NAMES;
	msg.header.type = VAT_ARRAY;

	return msg;
}

inline Message OpenUiMessage() {
	Message msg;
	msg.header.size = msg.payload.size();
	msg.header.msgType = MT_SETTINGS_OPEN_UI;
	msg.header.type = VAT_BOOL;

	return msg;
}

class PipesHandler {
	DWORD written = 0;

	HANDLE pipeWriter;
	HANDLE pipeReader;

	std::wstring clientName;

	std::unordered_map<std::wstring, AppFound> appsFound;
	std::vector<TimeEvent> times;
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

	EventValue<bool> isOnline = false;
};