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
	auto msgSent = WriteFile(
		pipeWriter,
		&msg,
		sizeof(msg),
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
			&msg,
			sizeof(msg),
			&bytesRead,
			NULL
		);

		if (!result || bytesRead == 0) {
			std::cout << "client disconnected";
			break;
		}

		switch ((int)msg.header.msgType) {
		case MT_STATUS_RUNNING:
			std::cout << "received status running msg" << std::endl;
			break;
		case MT_STATUS_TIME:
			std::cout << "received status time msg" << std::endl;
			break;
		default:
			std::cout << "received unknown msg" << std::endl;

		}

		/*std::cout << (int)msg.header.msgType << std::endl;
		std::cout << msg.header.size << std::endl;
		std::cout << (int)msg.header.type << std::endl;
		std::cout << msg.data << std::endl;*/


	}
}

