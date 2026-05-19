#pragma once
#include <pch.h>
#include <Config/config.h>

struct AppFound {
	std::wstring name;
	HANDLE process;
	int PID;
	float timeStarted;
	bool isOpen = false;

	AppFound(std::wstring n, HANDLE proc, int p , float time) : name(n), process(proc), PID(p), timeStarted(time), isOpen(true) {}
	AppFound() = default;
};

class Processes {

protected:
	HANDLE snapShot;
	PROCESSENTRY32 pe32;

	std::vector<HANDLE> processes;
	std::mutex processMutex;
	std::mutex appsMutex;

	std::set<std::wstring> appsSearching;
	//std::map<std::wstring, HANDLE> appsFound;
	std::map<std::wstring, AppFound> appsFound;

	std::chrono::steady_clock::time_point lastTime;
	float Tick;

public:
	Processes();
	~Processes() = default;

	void FindProcess();
	void TermenaiteProcess();
	void TermenaiteProcess(std::string process);

	void Start();
	void Update();
};

