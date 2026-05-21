#pragma once
#include <pch.h>

class SIO {
	sio::client client;

public:
	SIO();
	~SIO() = default;

	void Update();

	void Login();
	void SendPacket(uint8_t* frame, size_t size);
};