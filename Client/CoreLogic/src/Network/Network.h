#pragma once
#include <pch.h>
#include <Config/config.h>


using json = crow::json::wvalue;
using rjson = crow::json::rvalue;

inline void SioSendApp(json::list& msg, const AppFound & app) {
	json item;
	item["name"] = app.name;
	item["time"] = static_cast<double>(app.timeStarted);
	
	msg.push_back(std::move(item));
}

inline void SioSendAppTCP(json::list& msg, const AppTCP& app) {
	json item;
	item["name"] = app.name;
	item["download"] = app.download;
	item["upload"] = static_cast<double>(app.upload);

	msg.push_back(std::move(item));
}

class Network {
	crow::SimpleApp app;
	crow::websocket::connection* socket{ nullptr };
	CURL* curl = curl_easy_init();
	int port = 50990;
	std::thread networkThread;

	std::vector<TimeEvent> times;
	std::queue<AppCommand> commands;

	void Routes();
	void Sockets();
public:
	std::string HWID;

	Network(int port = 50990);
	~Network();

	void Start();
	void SendPacket(uint8_t* frame , size_t size);
	void SendSocketMessage(const std::string& eventName, crow::json::wvalue data);
	void SendPostHttpMessage(std::string prefix, json data);
};