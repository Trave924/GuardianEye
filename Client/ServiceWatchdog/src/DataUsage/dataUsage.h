#pragma once
#include <pch.h>
#include <Config/config.h>

extern std::vector<TCP> tcps;
extern std::atomic<int> version;

static void SendTCP(std::vector<TCP>& localTcps) {
	tcps.swap(localTcps);
	localTcps.clear();
	version++;
}

static void WINAPI EventRecordCallback(EVENT_RECORD* record)
{
	static std::vector<TCP> localTcps;

	auto opcode = record->EventHeader.EventDescriptor.Opcode;

	switch (opcode)
	{
	case EVENT_TRACE_TYPE_SEND: {
		auto p = reinterpret_cast<TCP*>(record->UserData);
		if (localTcps.size() <= 10) {
			localTcps.push_back(TCP(p->PID, p->Size, 1));
		}
		else {
			SendTCP(localTcps);
		}
		break;
	}
	case EVENT_TRACE_TYPE_RECEIVE: {
		auto p = reinterpret_cast<TCP*>(record->UserData);
		if (localTcps.size() <= 10) {
			localTcps.push_back(TCP(p->PID, p->Size, 0));
		}
		else {
			SendTCP(localTcps);
		}
		break;
	}
	default:
		return;
	}
}

class DataUsage {
	TRACEHANDLE SessionHandle{};
	ULONG BufferSize = sizeof(EVENT_TRACE_PROPERTIES) + 1024;
	EVENT_TRACE_PROPERTIES* props{ nullptr };
	EVENT_TRACE_LOGFILEW logfile{};
	TRACEHANDLE trace;
public:
	DataUsage();
	~DataUsage();

	void Init();
	void Update();
	void Stop();
};