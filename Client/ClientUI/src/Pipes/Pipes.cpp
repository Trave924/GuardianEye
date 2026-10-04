#include <pch.h>
#include "Pipes.h"

void PipesHandler::CreatePipe()
{
	pipeWriter = CreateNamedPipeW(
		L"\\\\.\\pipe\\UI.Guardian",
		PIPE_ACCESS_DUPLEX,
		PIPE_TYPE_MESSAGE | PIPE_WAIT | PIPE_READMODE_MESSAGE,
		1, 1024, 1024, 0, NULL
	);

	std::cout << "waiting for client to connect ..." << std::endl;
	ConnectNamedPipe(pipeWriter, NULL);
	std::cout << "Client connected\n";
	WriteMessage(TimeStatusMessage(0.f));
}

void PipesHandler::ReadPipe()
{
	pipeReader = CreateFile(
		L"\\\\.\\pipe\\Guardian.UI",
		GENERIC_READ | GENERIC_WRITE,
		0, 0,
		OPEN_EXISTING,
		0, NULL
	);
}

bool PipesHandler::CheckPipe()
{
	if (pipeReader == INVALID_HANDLE_VALUE) {
		ReadPipe();
		return false;
	}
	return true;
}

void PipesHandler::WriteMessage(Message msg)
{
	WriteFile(
		pipeWriter,
		&msg.header,
		sizeof(msg.header),
		&written,
		NULL
	);

	WriteFile(
		pipeWriter,
		msg.payload.data(),
		msg.payload.size(),
		&written,
		NULL
	);
}

void PipesHandler::ReadMessage()
{
	Message msg;
	DWORD bytesRead = 0;

	while (config::isRunning) {
		auto result = ReadFile(
			pipeReader,
			&msg.header,
			sizeof(msg.header),
			&bytesRead,
			NULL
		);

		msg.payload.resize(
			msg.header.size
		);

		if (!result && GetLastError() != ERROR_IO_PENDING) {
			std::cout << "client disconnected\n";
			break;
		}

		result = ReadFile(
			pipeReader,
			msg.payload.data(),
			msg.header.size,
			&bytesRead,
			NULL
		);

		if (!result && GetLastError() != ERROR_IO_PENDING) {
			std::cout << "client disconnected\n";
			break;
		}

		size_t offset = 0;
		switch ((int)msg.header.msgType) {
		case MT_STATUS_RUNNING:
			//std::cout << "received status running msg" << std::endl;
			break;
		case MT_STATUS_TIME: {
			//std::cout << "received status time msg" << std::endl;
			auto tick = ReadData<float>(msg.payload, offset);
			config::diffTime.store(tick);
			break;
		}	
		case MT_STATUS_APP: {
			std::cout << "received status app msg" << std::endl;
			AppFound app;

			app.isOpen = ReadData<bool>(msg.payload, offset);
			app.name = ReadString(msg.payload, offset);
			app.wName = ReadWideString(msg.payload, offset);
			app.PID = ReadData<int>(msg.payload, offset);
			app.timeStarted = ReadData<float>(msg.payload, offset);

			{
				std::lock_guard<std::mutex>lock(pipeMutex);
				auto appsListed = *config::appsListedSnapshot.Get();
				appsListed[app.wName] = app;

				config::appsListedSnapshot.Publish(std::move(appsListed));
			}

			break;
		}
		case MT_SETTINGS_APP_NAME: {
			//if ((unsigned int)msg.header.type == VAT_BOOL) {
			//	//std::cout << "vector finished" << std::endl;
			//	{
			//		std::lock_guard<std::mutex>lock(pipeMutex);
			//		config::appsFoundSnapshot.Publish(std::move(appsFound));
			//	}
			//}
			//else {
			//	//std::cout << "received found app name msg" << std::endl;
			//	auto name = ReadWideString(msg.payload, offset);
			//	appsFound.insert(name);
			//}
			break;
		}
		case MT_STATUS_APP_REMOVE: {
			//std::cout << "received remove status app msg" << std::endl;
			auto app = ReadWideString(msg.payload, offset);
			{
				std::lock_guard<std::mutex>lock(pipeMutex);
				config::appsListedSnapshot.Erase(app);
			}
			break;
		}
		case MT_STATUS_APP_DATA_USAGE_WITH_NAME: {
			static std::unordered_map<DWORD, AppTCP> apps;

			if ((unsigned int)msg.header.type == VAT_BOOL) {
				{
					std::lock_guard<std::mutex>lock(pipeMutex);
					config::TcpAppsSnapshot.Publish(std::move(apps));
				}
				apps.clear();
			}
			else {
				auto pid = ReadData<DWORD>(msg.payload, offset);
				auto download = ReadData<float>(msg.payload, offset);
				auto upload = ReadData<float>(msg.payload, offset);
				auto wName = ReadWideString(msg.payload, offset);

				apps[pid] = AppTCP(pid, download, upload, wName);
			}

			break;
		}
		case MT_STATUS_APP_FOUND: {
			if ((unsigned int)msg.header.type == VAT_BOOL) {
				{
					std::lock_guard<std::mutex>lock(pipeMutex);
					config::appsFoundSnapshot.Publish(std::move(appsFound));
				}
			}
			else {
				AppFound app;
				app.name = ReadString(msg.payload, offset);
				app.wName = ReadWideString(msg.payload, offset);
				app.PID = ReadData<int>(msg.payload, offset);
				app.timeStarted = ReadData<float>(msg.payload, offset);
				appsFound[app.wName] = app;
			}
			break;
		}
		case MT_SETTINGS_STOP_UI: {
			std::exit(0);
			break;
		}
		case MT_SETTINGS_TIME_NAMES: {
			if ((unsigned int)msg.header.type == VAT_BOOL) {
				std::lock_guard lock(pipeMutex);
				config::timesSnapshot.Swap(times);
				times.clear();
			}
			else {
				TimeEvent time;
				time.name = ReadString(msg.payload, offset);
				time.hours = ReadData<int>(msg.payload, offset);
				time.mins = ReadData<int>(msg.payload, offset);
				time.state = ReadData<bool>(msg.payload, offset);
				times.push_back(time);
			}
			break;
		}
		default:
			std::cout << "received unknown msg" << std::endl;
			break;
		}
	}
}

