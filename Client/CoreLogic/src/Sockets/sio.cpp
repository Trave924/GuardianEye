#include <pch.h>
#include "sio.h"

void DownloadFile(std::string&& program, std::string&& exe) {
	CURL* curl;
	curl = curl_easy_init();

	std::string link = "http://localhost:3000/" + program;

	curl_easy_setopt(curl, CURLOPT_URL, link.c_str());
	FILE* file{ nullptr };

	std::filesystem::create_directories("temp");

	std::string programExe = "temp/" + exe + ".exe.old";
	if (!fopen_s(&file, programExe.c_str(), "wb")) {
		std::cout << "Created File" << std::endl;
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);

		auto result = curl_easy_perform(curl);

		fclose(file);
		curl_easy_cleanup(curl);
		std::cout << curl_easy_strerror(result) << std::endl;
	}
}

std::array<unsigned char, 32> CalcHash(std::string path, unsigned int& len) {
	std::array<unsigned char, 32> hash;
	EVP_MD_CTX* ctx = EVP_MD_CTX_new();

	if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1)
		EVP_MD_CTX_free(ctx);

	std::ifstream file("temp/" + path, std::ios::binary);
	if (!file)
		return {};

	char buffer[4096];

	while (file.read(buffer, sizeof(buffer))) {
		EVP_DigestUpdate(ctx, buffer, file.gcount());
	}
	if (file.gcount() > 0)
		EVP_DigestUpdate(ctx, buffer, file.gcount());

	EVP_DigestFinal_ex(ctx, hash.data(), &len);

	EVP_MD_CTX_free(ctx);

	return hash;
}

std::string UpdateCore() {
	DownloadFile("core","Core");
	unsigned int len;
	auto hash = CalcHash("Core.exe.old", len);
	std::stringstream ss;

	for (auto& h : hash) {
		ss << std::hex
			<< std::setw(2)
			<< std::setfill('0')
			<< static_cast<int>(h);
	}

	std::cout << "Core's Hash : " << ss.str() << std::endl;
	return ss.str();
}

std::string UpdateUI() {
	DownloadFile("ui", "UI");
	unsigned int len;
	auto hash = CalcHash("UI.exe.old", len);
	std::stringstream ss;

	for (auto& h : hash) {
		ss << std::hex
			<< std::setw(2)
			<< std::setfill('0')
			<< static_cast<int>(h);
	}

	std::cout << "UI's Hash : " << ss.str() << std::endl;
	return ss.str();

}

std::string UpdateService() {
	DownloadFile("service", "ServiceWatchdog");
	unsigned int len;
	auto hash = CalcHash("ServiceWatchdog.exe.old", len);
	std::stringstream ss;

	for (auto& h : hash) {
		ss << std::hex
			<< std::setw(2)
			<< std::setfill('0')
			<< static_cast<int>(h);
	}

	std::cout << "Service's Hash : " << ss.str() << std::endl;
	return ss.str();

}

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

	client.socket()->on("GetVersion", [&](sio::event& e) {
		sio::message::ptr msg = e.get_message();

		if (msg->get_flag() == sio::message::flag_array)
		{
			static bool doUpdate = true;
			auto& vector = msg->get_vector();
			switch (vector[0]->get_int()) {
			case 0: {
				auto version = vector[1]->get_string();
				if (version != config::version) {
					sio::message::list msgCore(sio::int_message::create(1));
					SentMessage(msgCore, "VersionCheck");

					sio::message::list msgUI(sio::int_message::create(2));
					SentMessage(msgUI, "VersionCheck");

					sio::message::list msgService(sio::int_message::create(3));
					SentMessage(msgService, "VersionCheck");
				}
				std::cout << "Server's Version : " << version << std::endl;
				break;
			}
			case 1: {
				auto coreHash = UpdateCore();
				auto serverCoreHash = vector[1]->get_string();
				if (coreHash != serverCoreHash)
				{
					std::cout << "Failed to download Core file" << std::endl;
					doUpdate = false;
				}
				break;
			}
			case 2: {
				auto uiHash = UpdateUI();
				auto serverUiHash = vector[1]->get_string();
				if (uiHash != serverUiHash) {
					std::cout << "Failed to download UI file" << std::endl;
					doUpdate = false;
				}
				break;
			}
			case 3: {
				auto serviceHash = UpdateService();
				auto serverServiceHash = vector[1]->get_string();
				if (serviceHash != serverServiceHash) {
					std::cout << "Failed to download Service file" << std::endl;
					doUpdate = false;
				}

				if (doUpdate) {
					config::updateNow.store(true);
				}
				doUpdate = true;
				break;
			}
			default:

				break;
			}
		}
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

