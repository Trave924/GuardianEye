#pragma once
#include "pch.h"
#include <Config/config.h>
#include <Processes/Processes.h>
#include <Pipes/Pipes.h>
#include <Events/Events.h>
#include <PrayTimeSystem/PrayTime.h>
#include <Network/Network.h>
#include <LanDiscovery/LanDiscovery.h>

struct OutputInfo {
	IDXGIOutput* output{ nullptr };
	DXGI_OUTPUT_DESC outputDesc;

	OutputInfo() = default;

	OutputInfo(IDXGIOutput* output, const DXGI_OUTPUT_DESC& desc)
		: output(output), outputDesc(desc) {}
};

struct AdapterInfo {
	IDXGIAdapter1* adapter{ nullptr };
	DXGI_ADAPTER_DESC1 adapterDesc;
	std::vector<OutputInfo> outputs;

	AdapterInfo() = default;

	AdapterInfo(IDXGIAdapter1* adapter, const DXGI_ADAPTER_DESC1& desc)
		: adapter(adapter), adapterDesc(desc) {}

};

class Core : public Processes {

	ID3D11Device1* pDevice{ nullptr };
	ID3D11DeviceContext1* pContext{ nullptr };

	IDXGIFactory1* pFactory{ nullptr };
	std::vector<AdapterInfo> adapters;
	AdapterInfo mainAdapter;
	IDXGIOutput1* output1{ nullptr };
	IDXGIOutputDuplication* duplication{ nullptr };
	DXGI_OUTDUPL_FRAME_INFO frameInfo;
	IDXGIResource* desktopResource{ nullptr };
	ID3D11Texture2D* texture{ nullptr };

	ID3D11Texture2D* stageTexture{ nullptr };
	ID3D11Texture2D* renderTex{ nullptr };
	HANDLE sharedHandle{ nullptr };
	std::wstring sharedHandleName = L"Local\\GuardianTex_7F3A9C2D";
	IDXGIResource1* dxgiRes1{ nullptr };


	uint8_t* data{ nullptr };
	std::vector<uint8_t> buffer;
	D3D11_MAPPED_SUBRESOURCE mapped;
	D3D11_TEXTURE2D_DESC texDesc;

	AVFrame* frame = av_frame_alloc();
	const AVCodec* codec{ nullptr };
	SwsContext* sws{ nullptr };
	AVCodecContext* ctx{ nullptr };
	AVPacket* pkt{ nullptr };

	ID3D11ShaderResourceView* srv{ nullptr };

	Network network;

	std::thread captureThread;
	std::thread packetsThread;

	std::mutex coreMutex;

	PipesHandler pipeUI;
	PipesHandler pipeService;
	std::thread pipeServiceThread;
	std::thread pipeReaderUIThread;
	std::thread pipeWriterUIThread;

	int appsCount = 0;
	std::shared_ptr<std::unordered_map<std::wstring,AppFound>> appsListed;
	//std::shared_ptr<std::unordered_set<std::wstring>> appsFound;
	std::shared_ptr<std::unordered_map<std::wstring, AppFound>> appsFound;

	std::queue<SIO_boolValue> localSocketsQueue;

	uint8_t* mappedData{ nullptr };

	EventHandler event;
	PrayTimeHandler pt;

	std::vector<TimeEvent> times;

	std::thread lanThread;

	void ReadMainAdapter();
	void CreateTextures();
	void InitEncoder();

	void MapFrame();
	void EncodeFrame();
	void ReadPackets();

	void ScreenCapture();

	void SendAppInfo();
	
	void InitEvents();
public:
	Core();
	~Core();

	void Update();
	void HandleCaptureThread();
	void HandlePacketsThread();
	void CanClick();

};
