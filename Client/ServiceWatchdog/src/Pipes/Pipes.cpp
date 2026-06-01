#include <pch.h>
#include "Pipes.h"

void PipesHandler::ReadPipe()
{
	pipe = CreateFile(
		L"\\\\.\\pipe\\Guardian.Service",
		GENERIC_READ | GENERIC_WRITE,
		0, 0,
		OPEN_EXISTING,
		0, NULL
	);
}

bool PipesHandler::CheckPipe()
{
	if (pipe == INVALID_HANDLE_VALUE) {
		return false;
	}
	return true;
}

void PipesHandler::WriteMessage(Message msg)
{
	auto msgSent = WriteFile(
		pipe,
		&msg,
		sizeof(msg),
		&written,
		NULL
	);
}

