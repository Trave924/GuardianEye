#pragma once
#include <iostream>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <TlHelp32.h>
#include <dwmapi.h>

#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <assert.h>
#include <set>
#include <exception>
#include <fstream>
#include <unordered_set>
#include <queue>
#include <array>
#include <iomanip>
#include <sstream>
#include <filesystem>


#include <d3d11.h>
#include <d3d11_1.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <imgui/imgui_impl_win32.h>
#include <imgui/imgui_impl_dx11.h>

extern "C" {
	#include <libavcodec/avcodec.h>
	#include <libavformat/avformat.h>
	#include <libavutil/avutil.h>
	#include <libavutil/imgutils.h>
	#include <libavutil/opt.h>
	#include <libswscale/swscale.h>
}

//#include <curlpp/cURLpp.hpp>
//#include <curlpp/Easy.hpp>
//#include <curlpp/Exception.hpp>

#include <curl/curl.h>
#include <nlohmann/json.hpp>

//#include <sioClient/sio_client.h>

#include <evntrace.h>
#include <evntcons.h>

#include <openssl/evp.h>

#include <Events/Events.h>

#define CROW_STATIC_DIRECTORY "include/WebPage"
#define CROW_STATIC_ENDPOINT "/static/<path>"
#include <crow/app.h>

#include <WinSock2.h>
#include <WS2tcpip.h>
#pragma comment(lib,"ws2_32.lib")

