#include <pch.h>
#include "Processes/Processes.h"

std::unordered_set<std::wstring> protectedProcesses = {
	L"AppsLocker.exe",L"LockApp.exe",
	L"System", L"Registry", L"smss.exe", L"csrss.exe", L"wininit.exe", L"winlogon.exe",
	L"services.exe", L"lsass.exe", L"lsm.exe", L"svchost.exe", L"fontdrvhost.exe",
	L"dwm.exe", L"conhost.exe", L"sihost.exe", L"taskhostw.exe", L"RuntimeBroker.exe",
	L"SearchHost.exe", L"ShellExperienceHost.exe", L"StartMenuExperienceHost.exe",
	L"ApplicationFrameHost.exe", L"TextInputHost.exe", L"explorer.exe", L"dllhost.exe",
	L"ctfmon.exe", L"userinit.exe", L"LogonUI.exe", L"SecurityHealthService.exe",
	L"SecurityHealthHost.exe", L"MsMpEng.exe", L"NisSrv.exe",
	L"MpDefenderCoreService.exe", L"MpCmdRun.exe", L"smartscreen.exe",
	L"CredentialUIBroker.exe", L"consent.exe", L"dns.exe", L"dhcpcsvc.dll",
	L"WlanSvc", L"wlansvc.exe", L"netprofm.dll", L"NetworkConnectionFlow.exe",
	L"rasman.dll", L"iphlpsvc.dll", L"winhttp.dll", L"wuauclt.exe",
	L"TiWorker.exe", L"TrustedInstaller.exe", L"MoUsoCoreWorker.exe",
	L"UsoClient.exe", L"msiexec.exe", L"sc.exe", L"taskkill.exe",
	L"taskmgr.exe", L"wmic.exe", L"regedit.exe", L"reg.exe",
	L"gpupdate.exe", L"gpedit.msc", L"secedit.exe", L"cmd.exe",
	L"powershell.exe", L"pwsh.exe", L"wscript.exe", L"cscript.exe",
	L"mshta.exe", L"rundll32.exe", L"audiodg.exe", L"WUDFHost.exe",
	L"spoolsv.exe", L"MemCompression", L"System Idle Process",
	L"ProcessHacker.exe", L"procexp.exe", L"procmon.exe",
	L"autoruns.exe", L"handle.exe", L"x64dbg.exe", L"x32dbg.exe",
	L"ollydbg.exe", L"ida64.exe", L"ida.exe", L"windbg.exe",
	L"wlanext.exe",L"dasHost.exe",L"SearchIndexer.exe",
	L"SearchApp.exe",L"UserOOBEBroker.exe",L"SearchProtocolHost.exe",L"SearchFilterHost.exe",L"WmiPrvSE.exe",L"WindowsTerminal.exe",
	L"OpenConsole.exe",L"Taskmgr.exe",L"msvsmon.exe",L"VsDebugConsole.exe",L"MSBuild.exe",L"devenv.exe",L"vshost.exe",
	L"vcpkgsrv.exe",L"PerfWatson2.exe",L"Microsoft.ServiceHub.Controller.exe",L"ServiceHub.Host.dotnet.x64.exe",
	L"ServiceHub.RoslynCodeAnalysisService.exe",L"cmd.exe",L"powershell.exe",L"pwsh.exe",L"regedit.exe",
	L"reg.exe",L"taskmgr.exe",L"taskkill.exe",L"wmic.exe",L"WindowsTerminal.exe",L"OpenConsole.exe",
	L"mmc.exe",L"control.exe",L"fodhelper.exe",L"eventvwr.exe"
};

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

	auto appsListed = *appsListedSnapshot.Get();

	for (auto& app : appsListed) {
		app.second.isOpen = false;
	}

	uint64_t newSignatureFoundApps = 0x9e3779b97f4a7c15ULL;
	uint64_t newSignatureListedApps = 0x9e3779b97f4a7c15ULL;
	std::unordered_map<std::wstring,bool> foundAppsRead;

	static float lastTime = timer.Tick;

	foundAppsRead.clear();

	int n = 0;
	do {
		n++;
		std::wstring procName = pe32.szExeFile;
		auto pid = pe32.th32ProcessID;
		if (appsTcpNewData.load()) {
			if ((*pAppsTCP).contains(pid)) {
				auto download = (*pAppsTCP)[pid].download;
				auto upload = (*pAppsTCP)[pid].upload;
				if (appsTCP.find(pid) != appsTCP.end()) {
					appsTCP[pid] = AppTCP(pid, download, upload, procName);
				}
				else {
					appsTCP[pid].download += download;
					appsTCP[pid].upload += upload;
				}
			}
		}

		if (protectedProcesses.contains(procName)) {
			continue;
		}


		if (!config::appsSearching.contains(procName)) {
			newSignatureFoundApps ^= pid;
			newSignatureFoundApps *= 1099511628211ULL;

			if (!foundAppsRead.contains(procName)) {
				if (!newFoundApps.contains(procName)) {
					newFoundApps[procName] = AppFound(procName, NULL, pid, 0);
				}
				else {
					newFoundApps[procName].wName = procName;
					newFoundApps[procName].name = std::string(procName.begin(), procName.end());
					newFoundApps[procName].PID = pid;
					newFoundApps[procName].timeStarted += 1;
				}

				foundAppsRead[procName] = true;
			}
		}


		for (auto& app : config::appsSearching) {
			if (app == L"AppsLocker.exe") {
				continue;
			}

			if (procName.find(app) != std::wstring::npos) {
				auto process = OpenProcess(PROCESS_TERMINATE | PROCESS_SUSPEND_RESUME |PROCESS_QUERY_INFORMATION, FALSE, pe32.th32ProcessID);
				if (process == NULL) {
					appsListed.erase(app);
					continue;
				}

				newSignatureListedApps ^= pid;
				newSignatureListedApps *= 1099511628211ULL;
				
				if (!appsListed.contains(app)) {
					appsListed[app] = AppFound(app, process, pe32.th32ProcessID, timer.Tick);
				}
				else {
					appsListed[app].isOpen = true;
				}
			}
			
		}

		
	} while (Process32Next(snapShot, &pe32));

	appsTcpNewData = false;

	for (auto it = appsListed.begin(); it != appsListed.end(); )
	{
		if (!it->second.isOpen)
		{
			CloseHandle(it->second.process);

			it = appsListed.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (lastSignatureFoundApps != newSignatureFoundApps) {
		newFoundAppsBack = newFoundApps;
		appsFoundSnapshot.Publish(std::move(newFoundApps));
		lastSignatureFoundApps = newSignatureFoundApps;
		newFoundApps = std::move(newFoundAppsBack);
	}

	if (lastSignatureListedApps != newSignatureListedApps) {
		appsListedSnapshot.Publish(std::move(appsListed));
		lastSignatureListedApps = newSignatureListedApps;
	}

	CloseHandle(snapShot);
}

void Processes::TermenaiteProcess()
{
	auto appsListed = appsListedSnapshot.Get();
	for (auto& app : *appsListed) {
		if (TerminateProcess(app.second.process, 0)) {
			std::cout << "process terminated" << std::endl;
		}
		else {
			std::cout << "failed to terminate process " << std::endl;
		}
	}
}

void Processes::TermenaiteProcess(std::wstring process)
{
	auto app = (*(appsFoundSnapshot.Get()))[process];
	if(!app.process)
		app.process = OpenProcess(PROCESS_TERMINATE | PROCESS_SUSPEND_RESUME | PROCESS_QUERY_INFORMATION, FALSE, app.PID);
	
	if (app.process) 
		TerminateProcess(app.process, 0);
}

void Processes::SuspendProcess()
{
	auto appsListed = appsListedSnapshot.Get();

	for (auto& app : *appsListed)
	{
		if (app.second.paused)
			continue;

		if (app.second.process) {
			NtSuspendProcess(app.second.process);
			app.second.paused = true;
		}
	}
}

void Processes::SuspendProcess(std::wstring process)
{
	auto app = (*(appsFoundSnapshot.Get()))[process];
	if (!app.process)
		app.process = OpenProcess(PROCESS_TERMINATE | PROCESS_SUSPEND_RESUME | PROCESS_QUERY_INFORMATION, FALSE, app.PID);

	if (app.process) {
		if (app.paused)
			return;

		NtSuspendProcess(app.process);
		app.paused = true;
	}
}

void Processes::ResumeProcess()
{
	auto appsListed = appsListedSnapshot.Get();

	for (auto& app : *appsListed)
	{
		if (!app.second.paused)
			continue;
		NtResumeProcess(app.second.process);
		app.second.paused = false;
	}
}

void Processes::ResumeProcess(std::wstring process)
{
	auto app = (*(appsFoundSnapshot.Get()))[process];
	if (!app.process)
		app.process = OpenProcess(PROCESS_TERMINATE | PROCESS_SUSPEND_RESUME | PROCESS_QUERY_INFORMATION, FALSE, app.PID);
	if (app.process) {
		NtResumeProcess(app.process);
		app.paused = false;
	}
}

void Processes::Start()
{
	HMODULE hNtDll = GetModuleHandleW(L"ntdll.dll");
	if (hNtDll) {
		NtSuspendProcess = (NtSuspendProcess_t)GetProcAddress(hNtDll, "NtSuspendProcess");
		NtResumeProcess = (NtResumeProcess_t)GetProcAddress(hNtDll, "NtResumeProcess");
	}
	Update();
}

void Processes::Update()
{
	while (config::isRunning) {

		FindProcess();
		if (config::selectedItemAction.load() == SelectedAppsAction_TERMINATE) {
			ResumeProcess();
			TermenaiteProcess();
		}
		else if (config::selectedItemAction.load() == SelectedAppsAction_PAUSE) {
			SuspendProcess();
		}
		else {
			ResumeProcess();
		}

		static int TcpAppsVersion = config::TcpAppsSnapshot.Version();
		
		if (config::TcpAppsSnapshot.Version() != TcpAppsVersion) {
			{
				std::lock_guard lock(config::mutex);
				pAppsTCP = config::TcpAppsSnapshot.Get();
			}
			TcpAppsVersion = config::TcpAppsSnapshot.Version();
			appsTcpNewData = true;
		}

		if (!commands.empty()) {
			auto appsFound = *appsFoundSnapshot.Get();
			while (!commands.empty()) {
				auto& command = commands.front();
				auto& app = appsFound[command.name];
				app.lastState = app.state;
				app.state = command.command;
				commands.pop();
			}
			appsFoundSnapshot.Publish(std::move(appsFound));
		}

		bool appsEdited = false;
		auto appsFound = *appsFoundSnapshot.Get();
		
		for (auto& [name, app] : appsFound) {
			if (app.state == app.lastState)
				continue;
			if (app.state == "nothing")
				ResumeProcess(name);
			else if (app.state == "freeze") {
				canPerform = true;
				eventsJob.push([&]() {SuspendProcess(name); });
			}
			else if (app.state == "terminate") {
				canPerform = true;
				eventsJob.push([&]() {TermenaiteProcess(name); });
			}

			app.lastState = app.state;
			appsEdited = true;
		}
		if (appsEdited)
			appsFoundSnapshot.Publish(std::move(appsFound));
		
		if (performTime >= performTimeout) {
			while (!eventsJob.empty()) {
				auto& event = eventsJob.front();
				event();
				eventsJob.pop();
			}

			performTime = 0;
			canPerform = false;
		}

		if(canPerform)
			performTime++;

		std::this_thread::sleep_for(std::chrono::seconds(1));
	}
}
