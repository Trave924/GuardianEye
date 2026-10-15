#include <pch.h>
#include <Config/config.h>
#include <Pipes/Pipes.h>
#include <filesystem>
#include <string>
#include <DataUsage/dataUsage.h>

#include <WtsApi32.h>
#include <UserEnv.h>

#pragma comment(lib, "Wtsapi32.lib")
#pragma comment(lib, "Userenv.lib")
#pragma comment(lib, "Advapi32.lib")


std::thread pipeReaderThread;
std::thread pipeWriterThread;
PipesHandler pipe;

bool CreateUserSessionProcess(const std::wstring& exePath,const std::wstring& workingDir) {
	DWORD sessionId = WTSGetActiveConsoleSessionId();
	if (sessionId == 0xFFFFFFFF) return false;

	HANDLE userToken = nullptr;
	if (!WTSQueryUserToken(sessionId, &userToken))
	{
		return false;
	}

	HANDLE primaryToken = nullptr;
	if (!DuplicateTokenEx(
		userToken,
		TOKEN_ALL_ACCESS,
		nullptr,
		SecurityImpersonation,
		TokenPrimary,
		&primaryToken))
	{
		CloseHandle(userToken);
		return false;
	}

	LPVOID env = nullptr;
	if (!CreateEnvironmentBlock(&env, primaryToken, FALSE)) {
		CloseHandle(primaryToken);
		CloseHandle(userToken);
		return false;
	}

	STARTUPINFOW si{};
	si.cb = sizeof(si);
	si.lpDesktop = const_cast<LPWSTR>(L"winsta0\\default");

	PROCESS_INFORMATION pi{};

	BOOL ok = CreateProcessAsUserW(primaryToken, exePath.c_str(), nullptr, nullptr, nullptr, FALSE, CREATE_UNICODE_ENVIRONMENT, env, workingDir.c_str(), &si, &pi);

	if (ok) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}

	if (env)
		DestroyEnvironmentBlock(env);

	CloseHandle(primaryToken);
	CloseHandle(userToken);

	return ok;
}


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

		config::isServiceRunning.store(false);
		pipe.Stop();
		if (pipeReaderThread.joinable()) {
			pipeReaderThread.join();
		}
		if (pipeWriterThread.joinable())
			pipeWriterThread.join();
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

bool StartSVC()
{
	SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
	if (!scm)
		return false;

	SC_HANDLE service = OpenService(scm,config::serviceName,SERVICE_START | SERVICE_QUERY_STATUS);

	if (!service)
	{
		CloseServiceHandle(scm);
		return false;
	}

	StartService(service, 0, nullptr);

	CloseServiceHandle(service);
	CloseServiceHandle(scm);

	return true;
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

	wchar_t exePath[MAX_PATH];
	GetModuleFileNameW(nullptr, exePath, MAX_PATH);
	std::filesystem::path base = std::filesystem::path(exePath).parent_path();

	std::wstring corePath = (base / L"bin/Core.exe").wstring();
	std::wstring uiPath = (base / L"bin/UI.exe").wstring();

	pipeWriterThread = std::thread([&]() {
		pipe.CreatePipe();
	});

	pipe.coreOnline = CreateUserSessionProcess(corePath.c_str(), base.c_str());


	pipeReaderThread = std::thread([&]() {
		pipe.ReadPipe(pipe.coreOnline);
		pipe.ReadMessage(); 
	});


	DataUsage dataUsage;
	std::thread dataUsageThread;

	int oldVersion = 0;

	std::unordered_map<DWORD, AppTCP> apps;


	dataUsageThread = std::thread([&]() {dataUsage.Init(); });

	SetState(SERVICE_RUNNING);


	while (config::isServiceRunning.load())
	{
		if (oldVersion != version.load()) {
			for (auto& tcp : tcps) {
				if (apps.find(tcp.PID) != apps.end()) {
					if (tcp.Type) {
						apps[tcp.PID].upload += tcp.Size;
					}
					else {
						apps[tcp.PID].download += tcp.Size;
					}
				}
				else {
					if (tcp.Type) {
						apps[tcp.PID] = AppTCP(tcp.PID, 0, tcp.Size);
					}
					else {
						apps[tcp.PID] = AppTCP(tcp.PID, tcp.Size, 0);
					}
				}
			}
			oldVersion = version.load();

			for (auto& app : apps) {
				pipe.WriteMessage(TcpVectorMessage(app.second));
			}
			pipe.WriteMessage(vectorFinished(MT_STATUS_APP_DATA_USAGE));
		}

		if (config::autoOpenCore.load()) {
			/*if (!pipe.uiOnline && pipe.readerOnline) {
				pipe.uiOnline = CreateUserSessionProcess(uiPath.c_str(), base.c_str());
			}*/

			if (!pipe.isOnline && !pipe.readerOnline && !pipe.coreOnline) {
				if (pipeWriterThread.joinable()) {
					pipeWriterThread.join();
				}

				pipeWriterThread = std::thread([&]() {
					pipe.CreatePipe();
				});

				pipe.coreOnline = CreateUserSessionProcess(corePath.c_str(), base.c_str());

				if (pipeReaderThread.joinable()) {
					pipeReaderThread.join();
				}

				pipeReaderThread = std::thread([&]() {
					pipe.ReadPipe(pipe.coreOnline);
					pipe.ReadMessage();
				});

				pipe.uiOnline = false;
			}
		}

		if (config::openUI.load()) {
			pipe.uiOnline = CreateUserSessionProcess(uiPath.c_str(), base.c_str());

			config::openUI.store(false);
		}

		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	if (pipeReaderThread.joinable()) {
		pipeReaderThread.join();
	}

	if (pipeWriterThread.joinable())
		pipeWriterThread.join();

	dataUsage.Stop();
	dataUsageThread.join();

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
		std::cout << "failed to find service\n";
		if (!CreateSVC()) {
			std::cout << "failed to create service\n";
			std::cin.get();
		}
	}
	else {
		StartSVC();
		std::cout << "Service started\n";
	}

	
	return 0;
}

