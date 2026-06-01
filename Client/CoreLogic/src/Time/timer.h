#pragma once
#include <pch.h>

class Time {
	std::chrono::steady_clock::time_point startTime;
	std::chrono::steady_clock::time_point lastTime;


public:
	float DeltaTime;
	float Tick;

	Time();
	~Time() = default;

	void Update();
};