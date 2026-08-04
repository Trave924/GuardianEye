#pragma once
#include <pch.h>
#include <Config/config.h>


inline void SioSendApp(sio::message::list& msg, const AppFound& app) {
	//msg.push(sio::bool_message::create(app.isOpen));
	msg.push(sio::string_message::create(app.name));
	//msg.push(sio::int_message::create(app.PID));
	msg.push(sio::double_message::create(static_cast<double>(app.timeStarted)));
}

inline void SioSendAppTCP(sio::message::list & msg, const AppTCP& app) {
	msg.push(sio::string_message::create(app.name));
	msg.push(sio::double_message::create(app.download));
	msg.push(sio::double_message::create(static_cast<double>(app.upload)));
}

//inline void SendFoundApp(sio::message::list& msg, const std::string app) {
//	msg.push(sio::string_message::create(app));
//}

struct SIO_MESSAGE {
	sio::message::list msg;

	template<typename Func,typename... Args>
	void Push(Func&& func,Args&&... args) {
		func(msg,std::forward<Args>(args)...);
	}
};

class SIO {
	sio::client client;

public:
	std::string HWID;

	SIO();
	~SIO() = default;

	void Update();

	void Login();
	void SendPacket(uint8_t* frame, size_t size);

	void SentMessage(const sio::message::list& msg, std::string socketName);
};
inline std::string GetHWID() {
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