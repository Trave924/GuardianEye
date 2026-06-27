#pragma once
#include <pch.h>
#include <Config/config.h>
#include <Time/timer.h>
#include <SnapShot/SnapShot.h>


class Processes {

protected:
	HANDLE snapShot;
	PROCESSENTRY32 pe32;

	std::vector<HANDLE> processes;
	std::mutex processMutex;
	std::mutex appsMutex;

	std::set<std::wstring> appsSearching;
	//std::map<std::wstring, HANDLE> appsFound;
	//std::map<std::wstring, AppFound> appsFound;
	SnapshotMap<std::wstring,AppFound> appsListedSnapshot;
	//SnapshotMap<const std::wstring, const std::wstring> appsFoundSnapshot;
	SnapshotSet<std::wstring> appsFoundSnapshot;
	std::unordered_set<std::wstring> appsFound;
	uint64_t lastSignatureFoundApps = 0x9e3779b97f4a7c15ULL;
	uint64_t lastSignatureListedApps = 0x9e3779b97f4a7c15ULL;

	Time timer;

public:
	Processes();
	~Processes() = default;

	void FindProcess();
	void TermenaiteProcess();
	void TermenaiteProcess(std::string process);

	void Start();
	void Update();
};

