#include "pch.h"
#include <Core/Core.h>


int main() {

	

	std::thread coreThread([&]() {
		Core core;
		std::thread processThread([&]() {core.Processes::Update(); });
		core.Update();
		processThread.join();
	});

	coreThread.join();
	
	system("pause");
	return 0;
}

//int APIENTRY wWinMain(HINSTANCE hInstance , HINSTANCE, LPWSTR, int cmdShow) {
//	/*AllocConsole();
//	FILE* fp;
//	freopen_s(&fp, "CONOUT$", "w", stdout);*/
//
//	Service svc;
//
//	//system("pause");
//
//	return 0;
//}
