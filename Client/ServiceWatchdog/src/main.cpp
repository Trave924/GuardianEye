#include <pch.h>
#include <Config/config.h>
#include <Pipes/Pipes.h>



SERVICE_STATUS serviceStatus = {};
SERVICE_STATUS_HANDLE statusHandle = NULL;

void SetState(DWORD state) {
	serviceStatus.dwCurrentState = state;
	::SetServiceStatus(statusHandle, &serviceStatus);
}

void WINAPI ServiceCtrlHandler(DWORD msg)
{
	switch (msg) {
	case SERVICE_CONTROL_STOP:
		serviceStatus.dwCurrentState = SERVICE_STOP_PENDING;
		serviceStatus.dwControlsAccepted = 0;
		::SetServiceStatus(statusHandle, &serviceStatus);

		config::isServiceRunning = false;
		break;
	}
}

bool CreateSVC()
{
	SC_HANDLE scManager = OpenSCManager(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
	if (!scManager) {
		std::cout << "failed to open scm " << GetLastError() << std::endl;
		return 0;
	}

	wchar_t path[MAX_PATH];
	GetModuleFileNameW(NULL, path, MAX_PATH);

	SC_HANDLE service = CreateService(
		scManager,
		config::serviceName,
		config::serviceName,
		SERVICE_ALL_ACCESS,
		SERVICE_WIN32_OWN_PROCESS,
		SERVICE_AUTO_START, //SERVICE_DEMAND_START, 
		SERVICE_ERROR_NORMAL,
		path,
		nullptr, nullptr, nullptr, nullptr, nullptr
	);


	if (service)
	{
		StartService(service, 0, nullptr);
		CloseServiceHandle(service);
		CloseServiceHandle(scManager);

		return 1;
	}
	std::cout << "failed to create service " << GetLastError() << std::endl;
	CloseServiceHandle(scManager);
	return 0;
}

bool FoundSVC()
{
	SC_HANDLE scm = OpenSCManager(
		nullptr,
		nullptr,
		SC_MANAGER_CONNECT
	);

	SC_HANDLE service = OpenService(
		scm,
		config::serviceName,
		SERVICE_QUERY_STATUS
	);

	CloseServiceHandle(scm);

	if (service) {
		CloseServiceHandle(service);
		return true;
	}

	return false;
}

void WINAPI ServiceMain(DWORD argc, LPTSTR* argv)
{
	statusHandle = RegisterServiceCtrlHandler(
		config::serviceName,
		ServiceCtrlHandler
	);

	if (!statusHandle)
		return;

	serviceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
	serviceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP;
	serviceStatus.dwWin32ExitCode = 0;
	serviceStatus.dwServiceSpecificExitCode = 0;
	serviceStatus.dwCheckPoint = 0;
	serviceStatus.dwWaitHint = 0;

	SetState(SERVICE_START_PENDING);

	SetState(SERVICE_RUNNING);

	PipesHandler pipe;
	pipe.ReadPipe();

	while (config::isServiceRunning)
	{
		if (!pipe.CheckPipe()) {
			pipe.ReadPipe();
		}
		else {			
			pipe.WriteMessage(RunningStatusMessage());

			static float secs = 0;
			secs++;

			//pipe.WriteMessage(TimeStatusMessage(secs));
			
		}

		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	pipe.ClosePipe();
	SetState(SERVICE_STOPPED);
}

int main() {
	SERVICE_TABLE_ENTRY ServiceTable[] =
	{
		{ (LPWSTR)config::serviceName, ServiceMain },
		{ NULL, NULL }
	};


	if (StartServiceCtrlDispatcher(ServiceTable)) {

		return 1;
	}

	if (!FoundSVC()) {
		if (!CreateSVC()) {
			return -1;
		}
		return 1;
	}

	return 0;
}

