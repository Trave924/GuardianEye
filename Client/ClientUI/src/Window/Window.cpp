#include "pch.h"
#include "Window.h"

int resize_W = 0, resize_H = 0;

using namespace ImGui;

IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT Window::winProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam))
		return 0;

	switch (uMsg)
	{
	case WM_SIZE:
		if (wParam == SIZE_MINIMIZED)
			return 0;

		resize_W = (UINT)LOWORD(lParam);
		resize_H = (UINT)HIWORD(lParam);

		return 0;

	case WM_CLOSE:
		PostQuitMessage(0);
		break;
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void Window::WindowCreate()
{
	wc.hInstance = *hInstance;
	wc.lpfnWndProc = winProc;
	wc.lpszClassName = L"appLocker";
	wc.cbSize = sizeof(WNDCLASSEX);

	::RegisterClassEx(&wc);

	RECT rc;
	SystemParametersInfo(SPI_GETWORKAREA, 0, &rc, 0);

	config::FULL_WINDOW_X = rc.right - rc.left;
	config::FULL_WINDOW_Y = rc.bottom - rc.top;

	window = CreateWindowEx(
		0,
		wc.lpszClassName,
		L"App Locker",
		WS_OVERLAPPEDWINDOW,
		config::WINDOW_X,
		config::WINDOW_Y,
		config::WINDOW_W,
		config::WINDOW_H,
		nullptr,
		nullptr,
		wc.hInstance,
		nullptr
	);

	assert(window && "failed to create window");

	SetLayeredWindowAttributes(
		window,
		RGB(0, 0, 0),
		BYTE(255),
		LWA_ALPHA
	);

	MARGINS margins{ -1 };
	DwmExtendFrameIntoClientArea(window, &margins);

	::ShowWindow(window, cmdShow);
	::UpdateWindow(window);

	sd.BufferDesc.Width = config::WINDOW_W;
	sd.BufferDesc.Height = config::WINDOW_H;
	sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	sd.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	sd.BufferCount = 2;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
	sd.OutputWindow = window;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	sd.Windowed = TRUE;

	ID3D11Device* baseDevice = nullptr;
	ID3D11DeviceContext* baseContext = nullptr;

	D3D11CreateDeviceAndSwapChain(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		0,
		nullptr,
		0,
		D3D11_SDK_VERSION,
		&sd,
		&pSwap,
		&baseDevice,
		nullptr,
		&baseContext
	);

	baseDevice->QueryInterface(
		IID_PPV_ARGS(&pDevice)
	);

	baseContext->QueryInterface(
		IID_PPV_ARGS(&pContext)
	);

	baseDevice->Release();
	baseContext->Release();

	CreateRenderTarget();
}

void Window::HandleMessages()
{
	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		::TranslateMessage(&msg);
		::DispatchMessage(&msg);

		if (msg.message == WM_QUIT)
		{
			config::isRunning = false;
			break;
		}
	}
}

void Window::CreateTextures()
{
	auto result = pDevice->OpenSharedResourceByName(
		sharedHandleName.c_str(),
		DXGI_SHARED_RESOURCE_READ,
		__uuidof(ID3D11Texture2D),
		(void**)(&renderTex)
	);

	if (FAILED(result))
	{
		std::cout << "failed: 0x"
			<< std::hex
			<< result
			<< std::endl;

		return;
	}
}

void Window::InitImGui()
{
	IMGUI_CHECKVERSION();

	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	ImGui_ImplWin32_Init(window);
	ImGui_ImplDX11_Init(pDevice, pContext);

	BuiltInStyle1();
}

void Window::SendFps()
{
	static int lastFps = config::fps;

	if (lastFps != config::fps)
	{
		if (pipe.CheckPipe())
		{
			pipe.WriteMessage(FpsMessage(config::fps));
		}

		lastFps = config::fps;
	}
}

Window::Window(HINSTANCE& hInstance, int cmdShow)
{
	this->hInstance = &hInstance;
	this->cmdShow = cmdShow;

	WindowCreate();
	InitImGui();

	pipe.ReadPipe();
	pipe.CreatePipe();

	if (pipe.CheckPipe())
	{
		pipeConnected = true;

		pipeThread = std::thread([&]()
			{
				pipe.ReadMessage();
			});
	}

	HandleEvents();

	{
		std::lock_guard<std::mutex> lock(pipeMutex);

		appsFound = config::appsFoundSnapshot.Get();
		appsListed = config::appsListedSnapshot.Get();
	}

	Sleep(3);

	CreateTextures();
}

Window::~Window()
{
	ImGui::DestroyContext();

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();

	if (pDevice != nullptr)
		pDevice->Release();

	if (pSwap != nullptr)
		pSwap->Release();

	if (pContext != nullptr)
		pContext->Release();

	if (pTarget != nullptr)
		pTarget->Release();

	if (texture != nullptr)
		texture->Release();

	::DestroyWindow(window);
	::UnregisterClass(wc.lpszClassName, wc.hInstance);

	pipeThread.join();
	pipe.ClosePipe();
}

void Window::Update()
{
	while (config::isRunning)
	{
		HandleMessages();
		timer.Update();
		events.HandleJobs();

		HandleResize();
		HandlePipe();

		GetAppsListed();
		GetAppsFound();
		GetTcpApps();

		SendFps();

		Render();

		std::this_thread::sleep_for(
			std::chrono::milliseconds(16)
		);
	}
}

void Window::Render()
{
	ImGui_ImplWin32_NewFrame();
	ImGui_ImplDX11_NewFrame();
	ImGui::NewFrame();

	MainWindow();

	ImGui::Render();

	float backColor[] = { 0, 0, 0, 0.0f };

	pContext->OMSetRenderTargets(
		1,
		&pTarget,
		nullptr
	);

	pContext->ClearRenderTargetView(
		pTarget,
		backColor
	);

	ImGui_ImplDX11_RenderDrawData(
		ImGui::GetDrawData()
	);

	pSwap->Present(1u, 0u);
}

void Window::MainWindow()
{
	ImGui::SetNextWindowSize(
		ImVec2(720.0f, 500.0f),
		ImGuiCond_FirstUseEver
	);

	ImGuiWindowFlags flags =
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoSavedSettings;

	ImGui::Begin(
		"App Locker",
		&config::mainWindowOpen,
		flags
	);

	ImGui::TextColored(ImVec4(0.25f, 0.65f, 1.0f, 1.0f),"APP LOCKER");

	ImGui::SameLine();

	ImGui::TextDisabled("  System Protection");

	ImGui::SameLine(
		ImGui::GetWindowWidth() - 145.0f
	);

	if (pipeConnected)
		ImGui::TextColored(ImVec4(0.25f, 0.85f, 0.45f, 1.0f),"● Connected");
	else
		ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f),"● Offline");
	

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();

	if (ImGui::BeginTabBar("##MainTabs",ImGuiTabBarFlags_FittingPolicyScroll)){
		MainTab();
		AppsTab();
		DataUsageTab();
		ScreenTab();
		TimeTab();

		ImGui::EndTabBar();
	}

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();

	const float buttonWidth = 125.0f;

	ImGui::SetCursorPosX(
		ImGui::GetWindowWidth()
		- buttonWidth
		- 18.0f
	);

	ImGui::PushStyleColor(
		ImGuiCol_Button,
		ImVec4(0.55f, 0.12f, 0.14f, 1.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_ButtonHovered,
		ImVec4(0.72f, 0.16f, 0.18f, 1.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_ButtonActive,
		ImVec4(0.85f, 0.20f, 0.22f, 1.0f)
	);

	if (ImGui::Button(
		"Stop Service",
		ImVec2(buttonWidth, 36.0f)
	))
	{
		pipe.WriteMessage(
			StopServiceMessage()
		);
	}

	ImGui::PopStyleColor(3);

	ImGui::End();
}

void Window::CanClick()
{
	static bool lastState = false;

	ImGuiIO& io = ImGui::GetIO();

	bool hover = io.WantCaptureMouse;

	if (hover == lastState)
		return;

	lastState = hover;

	LONG_PTR ex =
		GetWindowLongPtr(
			window,
			GWL_EXSTYLE
		);

	if (hover)
		ex &= ~WS_EX_TRANSPARENT;
	else
		ex |= WS_EX_TRANSPARENT;

	SetWindowLongPtr(
		window,
		GWL_EXSTYLE,
		ex
	);
}

void Window::HandlePipe()
{
	static double lastTick = 0;

	if (timer.Tick - lastTick > 1.f)
	{
		if (pipe.CheckPipe())
		{
			pipe.WriteMessage(
				RunningStatusMessage()
			);
		}

		if (!pipeConnected)
		{
			if (pipe.CheckPipe())
			{
				pipeConnected = true;

				pipeThread = std::thread([&]()
					{
						pipe.ReadMessage();
					});
			}
		}

		if (!pipe.CheckPipe())
		{
			pipeConnected = false;
		}

		lastTick = timer.Tick;
	}
}

void Window::HandleResize()
{
	if (resize_W != 0 || resize_H != 0)
	{
		if (pTarget)
		{
			pTarget->Release();
			pTarget = nullptr;
		}

		pSwap->ResizeBuffers(
			0,
			resize_W,
			resize_H,
			DXGI_FORMAT_UNKNOWN,
			0
		);

		resize_W = 0;
		resize_H = 0;

		CreateRenderTarget();
	}
}

void Window::CreateRenderTarget()
{
	ID3D11Texture2D* buffer;

	pSwap->GetBuffer(
		0,
		IID_PPV_ARGS(&buffer)
	);

	pDevice->CreateRenderTargetView(
		buffer,
		nullptr,
		&pTarget
	);

	buffer->Release();
}

void Window::MainTab()
{
	if (ImGui::BeginTabItem("Protected Apps"))
	{
		ImGui::TextColored(
			ImVec4(0.25f, 0.65f, 1.0f, 1.0f),
			"Application Protection"
		);

		ImGui::TextDisabled(
			"Add applications that should be monitored or blocked."
		);

		ImGui::Spacing();

		static char blockedAppText[128] = "";

		float inputWidth =
			ImGui::GetContentRegionAvail().x - 80.0f;

		ImGui::SetNextItemWidth(inputWidth);

		ImGui::InputText(
			"##block_apps",
			blockedAppText,
			sizeof(blockedAppText),
			ImGuiInputTextFlags_CharsNoBlank
		);

		ImGui::SameLine();

		if (ImGui::Button(
			"Add",
			ImVec2(65.0f, 0.0f)
		))
		{
			if (blockedAppText[0] != '\0')
			{
				std::string text = blockedAppText;

				std::wstring wtext(
					text.begin(),
					text.end()
				);

				pipe.WriteMessage(
					AppNameSearchMessage(wtext)
				);

				config::appsSearching.insert(wtext);

				blockedAppText[0] = '\0';
			}
		}

		ImGui::Spacing();

		ImGui::Text(
			"Action for selected applications"
		);

		static const char* items[] =
		{
			"Nothing",
			"Terminate",
			"Pause"
		};

		static int SelectedAppsCurrentItem = 0;

		ImGui::SetNextItemWidth(220.0f);

		if (ImGui::Combo(
			"##SelectedAppsAction",
			&SelectedAppsCurrentItem,
			items,
			IM_ARRAYSIZE(items)
		))
		{
			pipe.WriteMessage(
				SelectedAppsActionMessage(
					SelectedAppsCurrentItem
				)
			);
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		ImGui::Text(
			"Protected Applications"
		);

		ImGui::Spacing();

		TableStyle();

		if (ImGui::BeginTable(
			"listedAppsTable",
			3,
			ImGuiTableFlags_BordersInnerH |
			ImGuiTableFlags_RowBg |
			ImGuiTableFlags_Resizable |
			ImGuiTableFlags_ScrollY |
			ImGuiTableFlags_SizingStretchProp |
			ImGuiTableFlags_NoBordersInBody
		))
		{
			ImGui::TableSetupColumn(
				"Application"
			);

			ImGui::TableSetupColumn(
				"PID",
				ImGuiTableColumnFlags_WidthFixed,
				80.0f
			);

			ImGui::TableSetupColumn(
				"Uptime",
				ImGuiTableColumnFlags_WidthFixed,
				110.0f
			);

			ImGui::TableHeadersRow();

			for (auto& app : *appsListed)
			{
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);

				ImGui::Selectable(
					app.second.name.c_str(),
					false,
					ImGuiSelectableFlags_SpanAllColumns
				);

				if (ImGui::IsItemClicked())
				{
					pipe.WriteMessage(
						RemoveAppNameSearchMessage(
							app.second.wName
						)
					);
				}

				ImGui::TableSetColumnIndex(1);

				ImGui::Text(
					"%d",
					app.second.PID
				);

				ImGui::TableSetColumnIndex(2);

				ImGui::Text(
					"%.0fs",
					config::diffTime.load()
					+ timer.Tick
					- app.second.timeStarted
				);
			}

			ImGui::EndTable();
		}

		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		ImGui::EndTabItem();
	}
}

void Window::AppsTab()
{
	if (ImGui::BeginTabItem("Detected Apps"))
	{
		ImGui::TextColored(
			ImVec4(0.25f, 0.65f, 1.0f, 1.0f),
			"Running Applications"
		);

		ImGui::TextDisabled(
			"Applications currently detected on the system."
		);

		ImGui::Spacing();

		TableStyle();

		if (ImGui::BeginTable(
			"FoundAppsTable",
			2,
			ImGuiTableFlags_BordersInnerH |
			ImGuiTableFlags_RowBg |
			ImGuiTableFlags_Resizable |
			ImGuiTableFlags_ScrollY |
			ImGuiTableFlags_SizingStretchProp |
			ImGuiTableFlags_NoBordersInBody
		))
		{
			ImGui::TableSetupColumn(
				"Application"
			);

			ImGui::TableSetupColumn(
				"Running Time"
			);

			ImGui::TableHeadersRow();

			for (auto& app : *appsFound)
			{
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);

				ImGui::Selectable(
					app.second.name.c_str(),
					false,
					ImGuiSelectableFlags_SpanAllColumns
				);

				if (ImGui::IsItemClicked())
				{
					pipe.WriteMessage(
						AppNameSearchMessage(app.first)
					);
				}

				ImGui::TableSetColumnIndex(1);

				int time =
					static_cast<int>(
						app.second.timeStarted
						+ timePassed * 1000.0f
						);

				int secs = time % 60;
				int mins = (time / 60) % 60;
				int hours = time / 3600;

				ImGui::Text(
					"%02d:%02d:%02d",
					hours,
					mins,
					secs
				);
			}

			ImGui::EndTable();
		}

		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		ImGui::EndTabItem();
	}
}

void Window::ScreenTab()
{
	if (ImGui::BeginTabItem("Screen"))
	{
		ImGui::TextColored(
			ImVec4(0.25f, 0.65f, 1.0f, 1.0f),
			"Screen Capture"
		);

		ImGui::TextDisabled(
			"Monitor the captured screen stream."
		);

		ImGui::Spacing();

		ImGui::Checkbox(
			"Enable Screen Capture",
			&config::captureScreen
		);

		ImGui::SameLine();

		ImGui::SetNextItemWidth(150.0f);

		ImGui::SliderInt(
			"FPS",
			&config::fps,
			1,
			60
		);

		ImGui::Spacing();

		ImGui::Separator();

		ImGui::Spacing();

		if (!srv)
		{
			pDevice->CreateShaderResourceView(
				renderTex,
				nullptr,
				&srv
			);
		}

		if (srv && config::captureScreen)
		{
			ImGui::BeginChild(
				"ScreenPreview",
				ImVec2(0.0f, 0.0f),
				true,
				ImGuiWindowFlags_NoScrollbar
			);

			ImVec2 available =
				ImGui::GetContentRegionAvail();

			float aspect = 16.0f / 9.0f;

			float width = available.x;
			float height = width / aspect;

			if (height > available.y)
			{
				height = available.y;
				width = height * aspect;
			}

			ImGui::SetCursorPos(
				ImVec2(
					(available.x - width) * 0.5f,
					(available.y - height) * 0.5f
				)
			);

			ImGui::Image(
				(ImTextureID)srv,
				ImVec2(width, height)
			);

			ImGui::EndChild();
		}
		else
		{
			ImVec2 available =
				ImGui::GetContentRegionAvail();

			ImGui::SetCursorPos(
				ImVec2(
					available.x * 0.5f - 55.0f,
					available.y * 0.5f
				)
			);

			ImGui::TextDisabled(
				"Screen capture disabled"
			);
		}

		ImGui::EndTabItem();
	}
}

void Window::DataUsageTab()
{
	if (ImGui::BeginTabItem("Network"))
	{
		ImGui::TextColored(
			ImVec4(0.25f, 0.65f, 1.0f, 1.0f),
			"Network Usage"
		);

		ImGui::TextDisabled(
			"Bandwidth usage per detected application."
		);

		ImGui::Spacing();

		TableStyle();

		if (ImGui::BeginTable(
			"NetworkAppsTable",
			3,
			ImGuiTableFlags_BordersInnerH |
			ImGuiTableFlags_RowBg |
			ImGuiTableFlags_Resizable |
			ImGuiTableFlags_ScrollY |
			ImGuiTableFlags_SizingStretchProp |
			ImGuiTableFlags_NoBordersInBody
		))
		{
			ImGui::TableSetupColumn(
				"Application"
			);

			ImGui::TableSetupColumn(
				"Download"
			);

			ImGui::TableSetupColumn(
				"Upload"
			);

			ImGui::TableHeadersRow();

			for (auto& app : appsTCP)
			{
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);

				ImGui::TextUnformatted(
					app.second.name.c_str()
				);

				ImGui::TableSetColumnIndex(1);

				ImGui::Text(
					"%.2f MB",
					app.second.download / 10000.0f
				);

				ImGui::TableSetColumnIndex(2);

				ImGui::Text(
					"%.2f MB",
					app.second.upload / 10000.0f
				);
			}

			ImGui::EndTable();
		}

		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		ImGui::EndTabItem();
	}
}

void Window::TimeTab()
{
	if (ImGui::BeginTabItem("Time"))
	{
		ImGui::Checkbox("Add Pray Times", &config::addPrayTimes);

		static char inputName[128] = "";
		ImGui::InputText("Event Name", inputName,sizeof(inputName));
		ImGui::InputInt("Hours", &inputTime.hours);
		ImGui::InputInt("Minutes", &inputTime.mins);

		if (ImGui::Button("Add")) {
			inputTime.name = inputName;
			pipe.WriteMessage(TimeNameMessage(inputTime.name, inputTime.hours, inputTime.mins, true));
		}

		TableStyle();

		if (ImGui::BeginTable("TimesTable",3,ImGuiTableFlags_BordersInnerH |ImGuiTableFlags_RowBg |ImGuiTableFlags_Resizable |ImGuiTableFlags_ScrollY |ImGuiTableFlags_SizingStretchProp |ImGuiTableFlags_NoBordersInBody)){
			ImGui::TableSetupColumn("Name");

			ImGui::TableSetupColumn("Time");

			ImGui::TableHeadersRow();

			if (times.use_count() > 0) {
				for (auto& time : *times) {
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImGui::TextUnformatted(time.name.c_str());

					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%02d:%02d", time.hours, time.mins);
				}
			}
			

			ImGui::EndTable();
		}

		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		ImGui::EndTabItem();
	}
}

void Window::GetAppsListed()
{
	static int appsListedVersion = 0;

	int newAppsListedVersion = 0;

	{
		std::lock_guard<std::mutex> lock(pipeMutex);

		newAppsListedVersion =
			config::appsListedSnapshot.Version();
	}

	if (newAppsListedVersion != appsListedVersion)
	{
		{
			std::lock_guard<std::mutex> lock(pipeMutex);

			appsListed =
				config::appsListedSnapshot.Get();
		}

		appsListedVersion =
			newAppsListedVersion;
	}
}

void Window::GetAppsFound()
{
	static int appsFoundVersion = 0;

	int newAppsFoundVersion = 0;

	{
		std::lock_guard<std::mutex> lock(pipeMutex);

		newAppsFoundVersion =
			config::appsFoundSnapshot.Version();
	}

	if (appsFoundVersion != newAppsFoundVersion)
	{
		{
			std::lock_guard<std::mutex> lock(pipeMutex);

			appsFound =
				config::appsFoundSnapshot.Get();
		}

		appsFoundVersion =
			newAppsFoundVersion;

		timePassed = 0;
	}

	timePassed += timer.DeltaTime;
}

void Window::GetTcpApps()
{
	static int TcpAppsVersion =
		config::TcpAppsSnapshot.Version();

	if (config::TcpAppsSnapshot.Version()
		!= TcpAppsVersion)
	{
		{
			std::lock_guard<std::mutex> lock(pipeMutex);

			pAppsTCP =
				config::TcpAppsSnapshot.Get();
		}

		TcpAppsVersion =
			config::TcpAppsSnapshot.Version();

		appsTCP = *pAppsTCP;
	}
}

void Window::TableStyle()
{
	ImGui::PushStyleVar(
		ImGuiStyleVar_CellPadding,
		ImVec2(12.0f, 9.0f)
	);

	ImGui::PushStyleVar(
		ImGuiStyleVar_FramePadding,
		ImVec2(8.0f, 5.0f)
	);

	ImGui::PushStyleVar(
		ImGuiStyleVar_ItemSpacing,
		ImVec2(8.0f, 6.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_TableHeaderBg,
		ImVec4(0.09f, 0.105f, 0.13f, 1.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_TableBorderStrong,
		ImVec4(0.17f, 0.19f, 0.23f, 1.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_TableBorderLight,
		ImVec4(0.12f, 0.14f, 0.17f, 1.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_TableRowBg,
		ImVec4(0.0f, 0.0f, 0.0f, 0.0f)
	);

	ImGui::PushStyleColor(
		ImGuiCol_TableRowBgAlt,
		ImVec4(0.085f, 0.095f, 0.115f, 0.55f)
	);
}

void Window::BuiltInStyle1()
{
	ImGuiStyle& style = ImGui::GetStyle();

	style.WindowPadding =
		ImVec2(18.0f, 18.0f);

	style.FramePadding =
		ImVec2(10.0f, 8.0f);

	style.CellPadding =
		ImVec2(10.0f, 8.0f);

	style.ItemSpacing =
		ImVec2(10.0f, 10.0f);

	style.ItemInnerSpacing =
		ImVec2(8.0f, 6.0f);

	style.IndentSpacing = 20.0f;

	style.WindowRounding = 12.0f;
	style.ChildRounding = 10.0f;
	style.FrameRounding = 7.0f;
	style.PopupRounding = 8.0f;
	style.ScrollbarRounding = 8.0f;
	style.GrabRounding = 6.0f;
	style.TabRounding = 7.0f;

	style.WindowBorderSize = 1.0f;
	style.ChildBorderSize = 1.0f;
	style.PopupBorderSize = 1.0f;
	style.FrameBorderSize = 1.0f;
	style.TabBorderSize = 0.0f;

	style.ScrollbarSize = 12.0f;

	ImVec4* colors = style.Colors;

	colors[ImGuiCol_WindowBg] =
		ImVec4(0.055f, 0.065f, 0.080f, 1.00f);

	colors[ImGuiCol_ChildBg] =
		ImVec4(0.075f, 0.085f, 0.105f, 1.00f);

	colors[ImGuiCol_PopupBg] =
		ImVec4(0.070f, 0.080f, 0.095f, 1.00f);

	colors[ImGuiCol_Text] =
		ImVec4(0.92f, 0.94f, 0.97f, 1.00f);

	colors[ImGuiCol_TextDisabled] =
		ImVec4(0.45f, 0.49f, 0.56f, 1.00f);

	colors[ImGuiCol_Border] =
		ImVec4(0.16f, 0.18f, 0.22f, 1.00f);

	colors[ImGuiCol_BorderShadow] =
		ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

	colors[ImGuiCol_FrameBg] =
		ImVec4(0.095f, 0.105f, 0.125f, 1.00f);

	colors[ImGuiCol_FrameBgHovered] =
		ImVec4(0.12f, 0.14f, 0.17f, 1.00f);

	colors[ImGuiCol_FrameBgActive] =
		ImVec4(0.14f, 0.16f, 0.20f, 1.00f);

	colors[ImGuiCol_Button] =
		ImVec4(0.11f, 0.14f, 0.19f, 1.00f);

	colors[ImGuiCol_ButtonHovered] =
		ImVec4(0.16f, 0.22f, 0.30f, 1.00f);

	colors[ImGuiCol_ButtonActive] =
		ImVec4(0.20f, 0.28f, 0.38f, 1.00f);

	colors[ImGuiCol_Header] =
		ImVec4(0.10f, 0.25f, 0.38f, 1.00f);

	colors[ImGuiCol_HeaderHovered] =
		ImVec4(0.12f, 0.32f, 0.48f, 1.00f);

	colors[ImGuiCol_HeaderActive] =
		ImVec4(0.14f, 0.37f, 0.55f, 1.00f);

	colors[ImGuiCol_CheckMark] =
		ImVec4(0.20f, 0.60f, 0.95f, 1.00f);

	colors[ImGuiCol_SliderGrab] =
		ImVec4(0.18f, 0.55f, 0.90f, 1.00f);

	colors[ImGuiCol_SliderGrabActive] =
		ImVec4(0.25f, 0.65f, 1.00f, 1.00f);

	colors[ImGuiCol_Tab] =
		ImVec4(0.075f, 0.09f, 0.11f, 1.00f);

	colors[ImGuiCol_TabHovered] =
		ImVec4(0.12f, 0.25f, 0.36f, 1.00f);

	colors[ImGuiCol_TabActive] =
		ImVec4(0.10f, 0.22f, 0.32f, 1.00f);

	colors[ImGuiCol_TabUnfocused] =
		ImVec4(0.065f, 0.075f, 0.09f, 1.00f);

	colors[ImGuiCol_TabUnfocusedActive] =
		ImVec4(0.085f, 0.16f, 0.22f, 1.00f);

	colors[ImGuiCol_TableHeaderBg] =
		ImVec4(0.09f, 0.105f, 0.13f, 1.00f);

	colors[ImGuiCol_TableBorderStrong] =
		ImVec4(0.17f, 0.19f, 0.23f, 1.00f);

	colors[ImGuiCol_TableBorderLight] =
		ImVec4(0.12f, 0.14f, 0.17f, 1.00f);

	colors[ImGuiCol_TableRowBg] =
		ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

	colors[ImGuiCol_TableRowBgAlt] =
		ImVec4(0.085f, 0.095f, 0.115f, 0.55f);

	colors[ImGuiCol_ScrollbarBg] =
		ImVec4(0.045f, 0.05f, 0.06f, 1.00f);

	colors[ImGuiCol_ScrollbarGrab] =
		ImVec4(0.18f, 0.20f, 0.24f, 1.00f);

	colors[ImGuiCol_ScrollbarGrabHovered] =
		ImVec4(0.25f, 0.28f, 0.33f, 1.00f);

	colors[ImGuiCol_ScrollbarGrabActive] =
		ImVec4(0.30f, 0.34f, 0.40f, 1.00f);

	colors[ImGuiCol_Separator] =
		ImVec4(0.15f, 0.17f, 0.21f, 1.00f);

	colors[ImGuiCol_SeparatorHovered] =
		ImVec4(0.20f, 0.35f, 0.48f, 1.00f);

	colors[ImGuiCol_SeparatorActive] =
		ImVec4(0.25f, 0.45f, 0.60f, 1.00f);

	colors[ImGuiCol_TextSelectedBg] =
		ImVec4(0.15f, 0.40f, 0.60f, 0.45f);

	colors[ImGuiCol_ResizeGrip] =
		ImVec4(0.15f, 0.20f, 0.26f, 1.00f);

	colors[ImGuiCol_ResizeGripHovered] =
		ImVec4(0.20f, 0.40f, 0.55f, 1.00f);

	colors[ImGuiCol_ResizeGripActive] =
		ImVec4(0.25f, 0.50f, 0.65f, 1.00f);

	colors[ImGuiCol_ModalWindowDimBg] =
		ImVec4(0.02f, 0.03f, 0.04f, 0.65f);
}

void Window::HandleEvents()
{
	events.OnChange("PrayTimeChanged", Change([&]() {return config::timesSnapshot.Version(); }), [&]() {
		times = config::timesSnapshot.Get();
		
	});
}
