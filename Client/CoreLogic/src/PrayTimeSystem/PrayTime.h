#pragma once
#include <pch.h>

struct NetworkInfo {
	bool ready = false;
	std::string ip;
	std::string country;
	std::string city;
	double latitude{};
	double longitude{};
	bool vpn{};
};

class PrayTimeHandler {
	CURL* curl{ nullptr };
	const std::string ipUrl = "http://ipwho.is/?fields=ip";
	std::string infoUrl = "https://proxycheck.io/v3/";
	NetworkInfo info;
	std::unordered_map<std::string, std::string> prayTimes;

	static size_t WriteData_callback(char* ptr, size_t size, size_t nmemb, void* userdata) {
		auto totalSize = size * nmemb;
		auto* response = static_cast<std::string*>(userdata);
		response->append(ptr, totalSize);

		return totalSize;
	}
	bool RequestPrayTime() {
		std::string prayUrl = "https://api.aladhan.com/v1/timings?latitude=" + std::to_string(info.latitude) + "&longitude=" + std::to_string(info.longitude);
		if (!curl)
			curl = curl_easy_init();
		if (!curl)
			return false;

		std::string response;

		curl_easy_setopt(curl, CURLOPT_URL, prayUrl.c_str());
		curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData_callback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

		auto result = curl_easy_perform(curl);
		if (result != CURLE_OK) {
			std::cout << "failed to get pray time" << std::endl;
			return false;
		}
		else
		{
			nlohmann::json data = nlohmann::json::parse(response);
			prayTimes["fajr"] = data["data"]["timings"]["Fajr"];
			prayTimes["sunrise"] = data["data"]["timings"]["Sunrise"];
			prayTimes["duhr"] = data["data"]["timings"]["Dhuhr"];
			prayTimes["asr"] = data["data"]["timings"]["Asr"];
			prayTimes["sunset"] = data["data"]["timings"]["Sunset"];
			prayTimes["maghrib"] = data["data"]["timings"]["Maghrib"];
			prayTimes["isha"] = data["data"]["timings"]["Isha"];
			prayTimes["imsak"] = data["data"]["timings"]["Imsak"];
			prayTimes["midnight"] = data["data"]["timings"]["Midnight"];
			prayTimes["firstThird"] = data["data"]["timings"]["Firstthird"];
			prayTimes["lastThird"] = data["data"]["timings"]["Lastthird"];
		}
		return true;
	}
	std::pair<bool, std::string> GetLocationInfo() {
		if (!curl)
			curl = curl_easy_init();
		if (!curl)
			return { false, "failed to init curl" };

		std::string response;

		curl_easy_setopt(curl, CURLOPT_URL, ipUrl.c_str());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData_callback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

		auto result = curl_easy_perform(curl);
		if (result != CURLE_OK) {
			info.ready = false;
			return { false, "failed to get ip" };
		}
		else
		{
			nlohmann::json data = nlohmann::json::parse(response);
			info.ip = data["ip"];
		}

		if (info.ip.empty()) {
			return { false, "failed to get ip" };
		}

		auto url = infoUrl + info.ip;
		response.clear();

		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData_callback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

		result = curl_easy_perform(curl);
		if (result != CURLE_OK) {
			info.ready = false;
			return { false, "failed to get location info" };
		}
		else
		{
			nlohmann::json data = nlohmann::json::parse(response);
			info.country = data[info.ip]["location"]["country_name"];
			info.city = data[info.ip]["location"]["region_name"];
			info.latitude = data[info.ip]["location"]["latitude"];
			info.longitude = data[info.ip]["location"]["longitude"];
			info.vpn = data[info.ip]["detections"]["vpn"];
			if (info.vpn) {
				info.ready = false;
				return { false, "close vpn to get real pray time" };
			}
		}
		info.ready = true;
		return { true, "" };
	}
public:
	PrayTimeHandler() = default;
	~PrayTimeHandler() {
		if (curl) {
			curl_easy_cleanup(curl);
			curl = nullptr;
		}
	}

	const std::pair<const bool, const std::unordered_map<std::string, std::string>&> GetPrayTime() {
		if (info.ready) {
			if (RequestPrayTime())
				return { true, prayTimes };
		}
		auto response = GetLocationInfo();
		if (response.first) {
			if (RequestPrayTime())
				return { true,prayTimes };
		}
		std::cout << response.second << std::endl;
		return { false, {} };
	}
};