#include <pch.h>
#include "sio.h"

SIO::SIO()
{
	HWID = GetHWID();
	client.set_open_listener([&]() {
		std::cout << "CONNECTED\n";
		sio::message::list li(HWID);
		client.socket()->emit("DeviceHandshake", li.to_array_message());
		});

	client.set_fail_listener([&]() {
		std::cout << "FAILED\n";
		});

	client.set_close_listener([&](sio::client::close_reason const& reason) {
		std::cout << "CLOSED\n";
		});

	client.connect(config::url);
}


void SIO::Update()
{
	
}

void SIO::Login()
{
	sio::message::list li("user1");
	li.push("test1");
	client.socket()->emit("login", li.to_array_message());
}

void SIO::SendPacket(uint8_t* frame,size_t size)
{
	auto buffer = std::make_shared<std::string>(
		reinterpret_cast<char*>(frame),
		size
	);

	sio::message::list li(sio::binary_message::create(buffer));
	li.push(sio::int_message::create(config::fps));

	client.socket()->emit(
		"frame",
		li.to_array_message()
	);
}

void SIO::SentMessage(const sio::message::list& msg, std::string socketName)
{
	client.socket()->emit(std::move(socketName),msg.to_array_message());
}

