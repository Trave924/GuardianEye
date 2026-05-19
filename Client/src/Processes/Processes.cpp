#include <pch.h>
#include "Processes/Processes.h"

Processes::Processes()
{
	
}

void Processes::FindProcess()
{
	snapShot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	pe32.dwSize = sizeof(PROCESSENTRY32);

	if (snapShot == INVALID_HANDLE_VALUE) {
		assert(true && "failed to create snapshot");
		return;
	}

	if (!Process32First(snapShot, &pe32)) {
		assert(false && "failed to find process");
		return;
	}

	{
		std::lock_guard<std::mutex>lock(appsMutex);
		std::set<std::wstring> apps;
		for (auto& app : appsFound) {
			apps.insert(app.first);
		}
		config::appsFound = apps;
	}

	for (auto& app : appsFound) {
		app.second.isOpen = false;
	}

	int n = 0;
	do {
		n++;

		for (auto& app : appsSearching) {
			if (app == L"AppsLocker.exe") {
				continue;
			}

			if (std::wstring(pe32.szExeFile).find(app) != std::wstring::npos) {
				auto process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pe32.th32ProcessID);
				if (process == NULL) {
					appsFound.erase(app);
					continue;
				}
				
				{
					std::lock_guard<std::mutex>lock(processMutex);
					if (!appsFound.contains(app)) {
						appsFound.insert({app, AppFound(app, process, pe32.th32ProcessID, Tick) });
					}
					else {
						appsFound[app].isOpen = true;
					}
				}
			}
			
		}

		
	} while (Process32Next(snapShot, &pe32));

	for (auto it = appsFound.begin(); it != appsFound.end(); )
	{
		if (!it->second.isOpen)
		{
			CloseHandle(it->second.process);

			it = appsFound.erase(it);
		}
		else
		{
			++it;
		}
	}

	CloseHandle(snapShot);
}

void Processes::TermenaiteProcess()
{
	for (auto& app : appsFound) {
		if (TerminateProcess(app.second.process, 0)) {
			std::cout << "process terminated" << std::endl;
		}
		else {
			std::cout << "failed to terminate process " << std::endl;
		}
	}
}

void Processes::TermenaiteProcess(std::string process)
{
	auto app = appsFound[std::wstring(process.begin(), process.end())];
	if (app.process) {
		if (TerminateProcess(app.process, 0)) {
			std::cout << "process terminated" << std::endl;
		}
		else {
			std::cout << "failed to terminate process " << std::endl;
		}
	}
	
}

void Processes::Start()
{
	Update();
}

void Processes::Update()
{
	auto nowTime = std::chrono::high_resolution_clock::now();
	while (config::isRunning) {

		Tick = std::chrono::duration_cast<std::chrono::milliseconds>(lastTime - nowTime).count() / 1000.f;

		FindProcess();
		if (config::terminateApps) {
			TermenaiteProcess();
		}

		lastTime = std::chrono::high_resolution_clock::now();
		std::this_thread::sleep_for(std::chrono::seconds(1));
	}
}
