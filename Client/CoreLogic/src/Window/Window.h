//#pragma once
//#include "pch.h"
//#include <Config/config.h>
//#include <Processes/Processes.h>
//#include <Manager/manager.h>
//
//
//struct OutputInfo {
//	IDXGIOutput* output{ nullptr };
//	DXGI_OUTPUT_DESC outputDesc;
//
//	OutputInfo() = default;
//
//	OutputInfo(IDXGIOutput* output, const DXGI_OUTPUT_DESC& desc)
//		: output(output), outputDesc(desc) {}
//};
//
//struct AdapterInfo {
//	IDXGIAdapter1* adapter{ nullptr };
//	DXGI_ADAPTER_DESC1 adapterDesc;
//	std::vector<OutputInfo> outputs;
//
//	AdapterInfo() = default;
//
//	AdapterInfo(IDXGIAdapter1* adapter, const DXGI_ADAPTER_DESC1& desc)
//        : adapter(adapter), adapterDesc(desc) {}
//
//};
//
//class Window : public Processes {
//	HINSTANCE* hInstance{ nullptr };
//	int cmdShow = 0;
//	WNDCLASSEX wc{};
//	HWND window;
//	MSG msg{};
//
//	ID3D11Device* pDevice{ nullptr };
//	ID3D11DeviceContext* pContext{ nullptr };
//	IDXGISwapChain* pSwap{ nullptr };
//	ID3D11RenderTargetView* pTarget{ nullptr };
//
//	IDXGIFactory1* pFactory{ nullptr };
//	std::vector<AdapterInfo> adapters;
//	AdapterInfo mainAdapter;
//	IDXGIOutput1* output1{ nullptr };
//	IDXGIOutputDuplication* duplication{ nullptr };
//	DXGI_OUTDUPL_FRAME_INFO frameInfo;
//	IDXGIResource* desktopResource{ nullptr };
//	ID3D11Texture2D* texture{ nullptr };
//
//	ID3D11Texture2D* stageTexture{ nullptr };
//
//	DXGI_SWAP_CHAIN_DESC sd;
//
//	uint8_t* data{ nullptr };
//	uint8_t* buffer{ nullptr };
//	D3D11_MAPPED_SUBRESOURCE mapped;
//	D3D11_TEXTURE2D_DESC texDesc;
//
//	AVFrame* frame = av_frame_alloc();
//	const AVCodec* codec{ nullptr };
//	SwsContext* sws{ nullptr };
//	AVCodecContext* ctx{ nullptr };
//	AVPacket* pkt{ nullptr };
//
//	ID3D11ShaderResourceView* srv{ nullptr };
//	ID3D11Texture2D* renderTex{ nullptr };
//
//	Manager mgr;
//
//	std::thread captureThread;
//	std::thread packetsThread;
//	
//	std::mutex packetsMutex;
//
//	int appsCount = 0;
//
//	void WindowCreate();
//	void HandleMessages();
//
//	void ReadMainAdapter();
//	void CreateTextures();
//	void InitEncoder();
//	void InitImGui();
//
//	void MapFrame();
//	void EncodeFrame();
//	void ReadPackets();
//
//	void ScreenCapture();
//
//public:
//	Window(HINSTANCE& hInstance, int cmdShow);
//	~Window();
//
//	void Update();
//	void Render();
//	void MainWindow();
//	void BuiltInStyle1();
//	void HandleCaptureThread();
//	void HandlePacketsThread();
//	void CanClick();
//
//	static LRESULT CALLBACK winProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
//};
