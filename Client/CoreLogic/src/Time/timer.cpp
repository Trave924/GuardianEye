#include "pch.h"
#include "timer.h"
#include <Config/config.h>

Time::Time()
{
	startTime = std::chrono::steady_clock::now();
}

void Time::Update()
{
	auto nowTime = std::chrono::steady_clock::now();
	DeltaTime = std::chrono::duration<float>(nowTime - lastTime ).count() / 1000.f;
	Tick = std::chrono::duration<float>(nowTime - startTime).count();


	lastTime = std::chrono::steady_clock::now();
}
