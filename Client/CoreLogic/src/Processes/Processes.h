#pragma once
#include <pch.h>
#include <Config/config.h>
#include <Time/timer.h>
#include <SnapShot/SnapShot.h>

typedef LONG(NTAPI* NtSuspendProcess_t)(HANDLE);
typedef LONG(NTAPI* NtResumeProcess_t)(HANDLE);

enum SelectedAppsAction {
	SelectedAppsAction_NOTHING,
	SelectedAppsAction_TERMINATE,
	SelectedAppsAction_PAUSE,
};

class Processes {

protected:
	HANDLE snapShot;
	PROCESSENTRY32 pe32;

	std::vector<HANDLE> processes;
	std::mutex processMutex;
	std::mutex appsMutex;

	std::set<std::wstring> appsSearching;
	SnapshotMap<std::wstring,AppFound> appsListedSnapshot;
	SnapshotMap<std::wstring,AppFound> appsFoundSnapshot;
	//SnapshotSet<std::wstring> appsFoundSnapshot;
	//std::unordered_set<std::wstring> appsFound;
	uint64_t lastSignatureFoundApps = 0x9e3779b97f4a7c15ULL;
	uint64_t lastSignatureListedApps = 0x9e3779b97f4a7c15ULL;

	Time timer;

	NtSuspendProcess_t NtSuspendProcess{ nullptr };
	NtResumeProcess_t NtResumeProcess{ nullptr };

	std::unordered_map<std::wstring, AppFound> newFoundApps;
	std::unordered_map<std::wstring, AppFound> newFoundAppsBack;

	std::shared_ptr<std::unordered_map<DWORD, AppTCP>>pAppsTCP;
	std::unordered_map<DWORD, AppTCP> appsTCP;
	bool appsTcpNewData = false;

public:
	Processes();
	~Processes() = default;

	void FindProcess();
	void TermenaiteProcess();
	void TermenaiteProcess(std::string process);
	void SuspendProcess();
	void ResumeProcess();

	void Start();
	void Update();
};

