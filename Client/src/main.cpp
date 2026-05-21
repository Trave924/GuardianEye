#include "pch.h"
#include <Window/Window.h>


int APIENTRY wWinMain(HINSTANCE hInstance , HINSTANCE, LPWSTR, int cmdShow) {
	AllocConsole();
	FILE* fp;
	freopen_s(&fp, "CONOUT$", "w", stdout);


	Window wnd(hInstance, cmdShow);
	std::thread processThread([&]() {wnd.Processes::Update(); });
	wnd.Update();

	processThread.join();

	system("pause");

	return 0;
}
