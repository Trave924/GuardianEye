#include <pch.h>
#include "dataUsage.h"

std::vector<TCP> tcps{};
std::atomic<int> version = 0;

DataUsage::DataUsage()
{
	props = (EVENT_TRACE_PROPERTIES*)malloc(BufferSize);
}

DataUsage::~DataUsage()
{
	free(props);
}

void DataUsage::Init()
{
	if (!props)
	{
		std::cout << "failed to allocate memory\n";
		return;
	}

	ZeroMemory(props, BufferSize);
	props->Wnode.BufferSize = BufferSize;
	props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
	props->Wnode.ClientContext = 1;
	props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
	props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
	props->EnableFlags = EVENT_TRACE_FLAG_NETWORK_TCPIP;

	auto status = StartTraceW(&SessionHandle, KERNEL_LOGGER_NAME, props);

	if (status != 0) {
		if (status == ERROR_ALREADY_EXISTS) {
			status = ControlTraceW(0, KERNEL_LOGGER_NAME, props, EVENT_TRACE_CONTROL_STOP);
			std::cout << "Trace Already Exists : " << status << std::endl;
			Init();
		}
		else if (status == ERROR_ACCESS_DENIED) {
			std::cout << "Trace Error Access Denied : " << status << std::endl;
		}
		std::cout << "Trace Error : " << status << std::endl;
		free(props);
		return;
	}

	logfile.LoggerName = (LPWSTR)KERNEL_LOGGER_NAME;
	logfile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
	logfile.EventRecordCallback = EventRecordCallback;

	Update();
}

void DataUsage::Update()
{
	trace = OpenTraceW(&logfile);
	if (trace == INVALID_PROCESSTRACE_HANDLE)
	{
		std::cout << "openTrace failed\n";
		return;
	}
	ProcessTrace(&trace, 1, nullptr, nullptr);



}

void DataUsage::Stop()
{
	CloseTrace(trace);
	ControlTraceW(0, KERNEL_LOGGER_NAME, props, EVENT_TRACE_CONTROL_STOP);
}
