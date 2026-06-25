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
	SnapshotMap<const std::wstring,AppFound> appsFoundSnapshot;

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

