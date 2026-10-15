#include <pch.h>
#include "Pipes.h"
#include <Config/config.h>

void PipesHandler::CreatePipe()
{
	std::wstring pipeName = L"\\\\.\\pipe\\Guardian." + clientName;
	pipeWriter = CreateNamedPipeW(
		pipeName.c_str(),
		PIPE_ACCESS_DUPLEX,
		PIPE_TYPE_MESSAGE | PIPE_WAIT | PIPE_READMODE_MESSAGE,
		1, 1024, 1024, 0, NULL
	);

	std::wcout << "waiting for "<< pipeName.c_str() << " client to connect ..." << std::endl;
	ConnectNamedPipe(pipeWriter, NULL);
	std::cout << "Client connected\n";

	isOnline = true;
	
}

void PipesHandler::ReadPipe()
{
	auto pipeName = L"\\\\.\\pipe\\" + clientName + L".Guardian";

	pipeReader = CreateFile(
		pipeName.c_str(),
		GENERIC_READ,
		0, 0,
		OPEN_EXISTING,
		0, NULL
	);
}

void PipesHandler::Read()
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
			ClosePipes();
			isOnline = false;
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
			ClosePipes();
			isOnline = false;
			break;
		}

		size_t offset = 0;

		switch ((int)msg.header.msgType) {
		case MT_STATUS_RUNNING:
			//std::cout << "received status running msg" << std::endl;
			break;
		case MT_STATUS_TIME: {
			WriteMessage(TimeStatusMessage(config::tick));
			break;
		}
		case MT_PACKET_FPS: {
			int data = ReadData<int>(msg.payload, offset);
			std::cout << "received fps msg\n";
			config::fps = data;
			break;
		}
		case MT_SETTINGS_APP_NAME: {
			std::cout << "received app searching name msg\n";
			std::wstring data = ReadWideString(msg.payload, offset);
			config::appsSearching.insert(data);
			break;
		}
		case MT_SETTINGS_REMOVE_APP_NAME: {
			std::cout << "received remove app searching name msg\n";
			std::wstring data = ReadWideString(msg.payload, offset);
			config::appsSearching.erase(data);

			WriteMessage(RemoveAppMessage(data));

			break;
		}
		case MT_STATUS_APP_DATA_USAGE: {
			static std::unordered_map<DWORD, AppTCP> apps;

			if ((unsigned int)msg.header.type == VAT_BOOL) {
				{
					std::lock_guard lock(config::mutex);
					config::TcpAppsSnapshot.Publish(std::move(apps));
				}
				apps.clear();
			}
			else {
				auto pid = ReadData<DWORD>(msg.payload, offset);
				auto download = ReadData<float>(msg.payload, offset);
				auto upload = ReadData<float>(msg.payload, offset);
				
				apps[pid] = AppTCP(pid, download, upload);
			}

			break;
		}
		case MT_SETTINGS_STOP_SERVICE: {
			config::isServiceRunning.store(false);
			break;
		}
		case MT_SETTINGS_CORE_AUTO_OPEN: {
			auto autoOpenCore = ReadData<bool>(msg.payload, offset);
			config::autoOpenCore.store(autoOpenCore);
			break;
		}
		case MT_SETTINGS_SELECETED_APPS_ACTION: {
			auto item = ReadData<int>(msg.payload, offset);
			config::selectedItemAction.store(item);
			break;
		}
		case MT_SETTINGS_TIME_NAMES: {
			TimeEvent time;
			time.name = ReadString(msg.payload, offset);
			time.hours = ReadData<int>(msg.payload, offset);
			time.mins = ReadData<int>(msg.payload, offset);
			time.state = ReadData<bool>(msg.payload, offset);
			times.push_back(time);

			{
				std::lock_guard lock(config::mutex);
				config::timesSnapshot.Swap(times);
			}
			times.clear();
				
			break;
		}
		default:
			std::cout << "received unknown msg" << std::endl;

		}
	}
}

void PipesHandler::WriteMessage(Message msg)
{
	if (!isOnline)
		return;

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