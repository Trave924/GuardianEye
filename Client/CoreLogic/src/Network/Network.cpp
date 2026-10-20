#include <pch.h>
#include "Network.h"

static size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userdata) {
	auto* response = static_cast<std::string*>(userdata);
	response->append(ptr, size * nmemb);
	return size * nmemb;
}

static std::string GetHWID() {
	HKEY hKey;
	char buffer[64] = { 0 };
	DWORD bufferSize = sizeof(buffer);

	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", 0, KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS) {
		if (RegQueryValueExA(hKey, "MachineGuid", nullptr, nullptr, reinterpret_cast<LPBYTE>(buffer), &bufferSize) == ERROR_SUCCESS) {
			RegCloseKey(hKey);
			return std::string(buffer);
		}
		RegCloseKey(hKey);
	}

	return "UNKNOWN-HWID";
};

void Network::Routes()
{
	CROW_ROUTE(app, "/")([]() {
		return crow::mustache::load_text("Main/index.html");
	});

	CROW_ROUTE(app, "/login.html")([]() {
		return crow::mustache::load_text("Login/index.html");
	});

	CROW_ROUTE(app, "/output.mp4").methods(crow::HTTPMethod::Get)([]() {
		crow::response res;
		std::ifstream file("output.mp4");

		if (!file)
			return crow::response(404, "file not fount");

		std::ostringstream buffer;
		buffer << file.rdbuf();

		res.code = 200;
		res.set_header("Content-Type", "video/mp4");
		res.body = buffer.str();

		return res;
	});
}

void Network::Sockets()
{
	CROW_WEBSOCKET_ROUTE(app, "/api/socket")
	.onopen([&](crow::websocket::connection& conn) {
		if (socket != nullptr) {
			conn.close("Another client is already connected");
			return;
		}

		socket = &conn;
		std::cout << "Client Connected" << std::endl;
	})
	.onmessage([&](crow::websocket::connection& conn, const std::string& msg, bool isBinary) {
		try {
			if (isBinary) {

			}
			else {
				auto jsonResponse = crow::json::load(msg);
				std::string event = jsonResponse["event"].s();

				if (event == "DeviceHandshake") {
					try {
						nlohmann::json bodyJson = { {"hwid", HWID} };
						auto body = bodyJson.dump();
						std::string response;

						curl_slist* headers{ nullptr };
						headers = curl_slist_append(headers, "Content-Type: application/json");

						auto url = config::url + "/auth/api/device/handshake";
						curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
						curl_easy_setopt(curl, CURLOPT_POST, 1L);
						curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
						curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());

						curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
						curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
						curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
						
						auto res = curl_easy_perform(curl);

						json msg;
						msg["event"] = "PendingDevice";
						msg["data"]["hwid"] = HWID;

						conn.send_text(msg.dump());
					}
					catch (std::exception& e) {
						std::cout << e.what() << std::endl;
					}
				}
				if (event == "get-device-data") {
					config::getData.store(true);
				}
				if (event == "add-time") {
					rjson data = jsonResponse["data"];
					int period = data["period"].s() == "PM" ? 12 : 0;
					TimeEvent time;
					time.name = data["name"].s();
					time.hours = data["hour"].i() + period;
					time.mins = data["minutes"].i();
					/*time.action = data["action"].s();
					auto apps = data["apps"].lo();
					for (auto& app : apps) 
						time.apps.push_back(app.s());*/
					
					times.push_back(time);
					{
						std::lock_guard lock(config::mutex);
						config::timesSnapshot.Swap(times);
					}
				}
				if (event == "apps-action") {
					rjson data = jsonResponse["data"];
					auto action = data["action"].s();
					auto apps = data["apps"].lo();

					for (auto& app : apps) {
						AppCommand appCommand;
						appCommand.command = action;
						auto name = app.s();
						appCommand.name = std::wstring(name.begin(), name.end());
						commands.push(appCommand);
					}
					{
						std::lock_guard lock(config::mutex);
						config::appsCommands.PushQueue(commands);
					}
				}
				
				if (event == "app-action") {
					rjson data = jsonResponse["data"];
					auto action = data["action"].s();
					auto app = data["app"].s();
					AppCommand appCommand;
					appCommand.command = action;
					appCommand.name = std::wstring(app.begin(), app.end());
					commands.push(appCommand);
					{
						std::lock_guard lock(config::mutex);
						config::appsCommands.PushQueue(commands);
					}
				}
				if (event == "time-action") {
					rjson data = jsonResponse["data"];
					auto action = data["action"].s();
					auto apps = data["apps"].lo();

					std::vector<std::wstring> appsVector;
					for (auto& app : apps) 
						appsVector.push_back(std::wstring(app.s().begin(), app.s().end()));

					{
						std::lock_guard lock(config::mutex);
						config::timeActionApps = appsVector;
					}

					if (action == "nothing")
						config::timeAction.store(TA_NOTHING);
					else if (action == "freeze")
						config::timeAction.store(TA_FREEZE);
					else if (action == "terminate")
						config::timeAction.store(TA_TERMINATE);
				}

			}
			
		}
		catch (const std::exception& e)
		{
			std::cerr << "Invalid message: " << e.what() << '\n';
		}
	})
	.onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
		std::cout << "Client disconnected\n";
		std::cout << "[WS] Closed: " << code << " reason: " << reason << std::endl;
		if (socket == &conn)
			socket = nullptr;
	});
}

Network::Network(int port)
{
	this->port = port;
	HWID = GetHWID();

	crow::mustache::set_global_base("include/WebPage");
	app.add_static_dir();

	Routes();
	Sockets();
}

Network::~Network()
{
	if (curl != nullptr)
		curl_easy_cleanup(curl);

	if (networkThread.joinable())
		networkThread.join();
	app.stop();
}

void Network::Start()
{
	networkThread = std::thread([&]() {app.bindaddr("0.0.0.0").port(port).run(); });
}

void Network::SendPacket(uint8_t* frame, size_t size)
{
	//socket->send_binary(std::string(reinterpret_cast<char*>(frame), size));
}

void Network::SendPostHttpMessage(std::string prefix, json data)
{
	try {
		curl_slist* headers{ nullptr };
		headers = curl_slist_append(headers, "Content-Type: application/json");

		std::string body = data.dump();
		std::string response;

		auto url = config::url + "/auth" + prefix;
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_POST, 1L);
		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);


		auto res = curl_easy_perform(curl);
		if (res != CURLE_OK) {
			std::cout << response << std::endl;
		}
	}
	catch (std::exception& e) {
		std::cout << e.what() << std::endl;
	}
}

void Network::SendSocketMessage(const std::string& eventName, json data)
{
	try {
		if (socket == nullptr)
			return;
		json message;
		message["event"] = eventName;
		message["data"] = std::move(data);
		auto msgStr = message.dump();
		socket->send_text(msgStr);
	}
	catch (std::exception& e) {
		std::cout << e.what() << std::endl;
	}
}

