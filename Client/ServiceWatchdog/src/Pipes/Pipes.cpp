#include <pch.h>
#include "Pipes.h"


void PipesHandler::CreatePipe()
{
	pipeWriter = CreateNamedPipeW(
		L"\\\\.\\pipe\\Service.Guardian",
		PIPE_ACCESS_DUPLEX,
		PIPE_TYPE_MESSAGE | PIPE_WAIT | PIPE_READMODE_MESSAGE,
		1, 1024, 1024, 0, NULL
	);

	BOOL ok = ConnectNamedPipe(pipeWriter, NULL);

	if (!ok)
	{
		DWORD err = GetLastError();

		if (err != ERROR_PIPE_CONNECTED)
		{
			CloseHandle(pipeWriter);
			pipeWriter = INVALID_HANDLE_VALUE;
			return;
		}
	}

	isOnline = true;
}

bool PipesHandler::ReadPipe(std::atomic<bool>& created)
{
	while (config::isServiceRunning)
	{
		pipeReader = CreateFile(
			L"\\\\.\\pipe\\Guardian.Service",
			GENERIC_READ | GENERIC_WRITE,
			0,
			nullptr,
			OPEN_EXISTING,
			0,
			nullptr
		);

		if (pipeReader != INVALID_HANDLE_VALUE)
		{
			readerOnline = true;
			return true;
		}

		created.store(false);

		if (GetLastError() != ERROR_FILE_NOT_FOUND)
			return false;

		Sleep(100);
	}

	return false;
}

//bool PipesHandler::CheckPipe()
//{
//	if (pipeReader == INVALID_HANDLE_VALUE) {
//		ReadPipe();
//		return false;
//	}
//	return true;
//}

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

	while (config::isServiceRunning.load()) {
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
			ClosePipe();
			isOnline = false;
			readerOnline = false;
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
			ClosePipe();
			isOnline = false;
			readerOnline = false;
			break;
		}

		size_t offset = 0;
		switch ((int)msg.header.msgType) {
		case MT_STATUS_RUNNING:
			std::cout << "received status running msg" << std::endl;
			break;
		case MT_STATUS_TIME: {
			std::cout << "received status time msg" << std::endl;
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
		case MT_SETTINGS_OPEN_UI: {
			config::openUI.store(true);
			break;
		}
		default:
			std::cout << "received unknown msg" << std::endl;
			break;
		}
	}
}

void PipesHandler::Stop()
{
	isOnline = false;

	if (pipeReader != INVALID_HANDLE_VALUE)
	{
		CancelIoEx(pipeReader, nullptr);
		CloseHandle(pipeReader);
		pipeReader = INVALID_HANDLE_VALUE;
	}

	if (pipeWriter != INVALID_HANDLE_VALUE)
	{
		CancelIoEx(pipeWriter, nullptr);
		DisconnectNamedPipe(pipeWriter);
		CloseHandle(pipeWriter);
		pipeWriter = INVALID_HANDLE_VALUE;
	}
}
