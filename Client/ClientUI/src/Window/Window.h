#pragma once
#include "pch.h"
#include <Config/config.h>
#include <Time/timer.h>

#include<Pipes/Pipes.h>

//struct AppFound {
//	std::wstring name;
//	HANDLE process;
//	int PID;
//	float timeStarted;
//	bool isOpen = false;
//
//	AppFound(std::wstring n, HANDLE proc, int p, float time) : name(n), process(proc), PID(p), timeStarted(time), isOpen(true) {}
//	AppFound() = default;
//};

class Window {
	HINSTANCE* hInstance{ nullptr };
	int cmdShow = 0;
	WNDCLASSEX wc{};
	HWND window;
	MSG msg{};

	//ID3D11Device* pDevice{ nullptr };
	ID3D11Device1* pDevice{ nullptr };
	ID3D11DeviceContext* pContext{ nullptr };
	IDXGISwapChain* pSwap{ nullptr };
	ID3D11RenderTargetView* pTarget{ nullptr };

	ID3D11Texture2D* texture{ nullptr };

	DXGI_SWAP_CHAIN_DESC sd;

	ID3D11ShaderResourceView* srv{ nullptr };
	ID3D11Texture2D* renderTex{ nullptr };
	HANDLE sharedHandle{ nullptr };
	std::wstring sharedHandleName = L"Local\\GuardianTex_7F3A9C2D";

	Time timer;
	PipesHandler pipe;
	std::thread pipeThread;
	bool pipeConnected = false;


	int appsCount = 0;
	std::unordered_map<int ,AppFound> apps;
	std::shared_ptr<std::unordered_map<std::wstring, AppFound>> appsListed;
	std::shared_ptr<std::unordered_map<std::wstring, AppFound>> appsFound;
	std::mutex pipeMutex;

	std::shared_ptr<std::unordered_map<DWORD, AppTCP>>pAppsTCP;
	std::unordered_map<DWORD, AppTCP> appsTCP;

	float timePassed = 0;

	void WindowCreate();
	void HandleMessages();

	void CreateTextures();
	void InitImGui();

	void SendFps();

	EventHandler events;
	std::shared_ptr<std::vector<TimeEvent>> times;

	TimeEvent inputTime;

public:
	Window(HINSTANCE& hInstance, int cmdShow);
	~Window();

	void Update();
	void Render();
	void MainWindow();
	void CanClick();
	void HandlePipe();
	void HandleResize();
	void CreateRenderTarget();

	void MainTab();
	void AppsTab();
	void ScreenTab();
	void DataUsageTab();
	void TimeTab();

	void GetAppsListed();
	void GetAppsFound();
	void GetTcpApps();

	void TableStyle();
	void BuiltInStyle1();

	void HandleEvents();

	static LRESULT CALLBACK winProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
};
