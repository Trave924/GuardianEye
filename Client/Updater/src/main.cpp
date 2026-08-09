#include <pch.h>

namespace fs = std::filesystem;

int main() {
	if (fs::exists("../temp/Core.exe.old")) {
		fs::remove("Core.exe");
		fs::rename("../temp/Core.exe.old", "Core.exe");
	}
	if (fs::exists("../temp/UI.exe.old")) {
		fs::remove("UI.exe");
		fs::rename("../temp/UI.exe.old", "UI.exe");
	}
	if (fs::exists("../temp/ServiceWatchDog.exe.old")) {
		fs::remove("../ServiceWatchDog.exe");
		fs::rename("../temp/ServiceWatchDog.exe.old", "../ServiceWatchDog.exe");
	}

	fs::remove_all("../temp");
	return 0;
}