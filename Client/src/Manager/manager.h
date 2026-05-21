#pragma once
#include <pch.h>
#include <Sockets/sio.h>

class Manager {
	void Update();
public:
	SIO socket;

	Manager() = default;
	~Manager() = default;

	void Start();
};