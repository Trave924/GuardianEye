#include "pch.h"
#include <Window/Window.h>

int APIENTRY wWinMain(HINSTANCE hInstance , HINSTANCE, LPWSTR, int cmdShow) {
	AllocConsole();
	FILE* fp;
	freopen_s(&fp, "CONOUT$", "w", stdout);

	Window wnd(hInstance, cmdShow);
	wnd.Update();


	system("pause");

	return 0;
}
