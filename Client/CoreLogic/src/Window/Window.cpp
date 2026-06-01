#include "pch.h"
//#include "Window.h"
//#include <imgui_styles/imgui_spectrum.h>
//
//using namespace ImGui;
//IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
//LRESULT Window::winProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
//{
//	if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam)) {
//		return 0;
//	}
//
//	switch (uMsg) {
//	case WM_CLOSE:
//		PostQuitMessage(0);
//		break;
//	}
//
//	return DefWindowProc(hwnd, uMsg, wParam, lParam);
//}
//
//void Window::WindowCreate()
//{
//	wc.hInstance = *hInstance;
//	wc.lpfnWndProc = winProc;
//	wc.lpszClassName = L"appLocker";
//	wc.cbSize = sizeof(WNDCLASSEX);
//
//	::RegisterClassEx(&wc);
//
//	RECT rc;
//	SystemParametersInfo(SPI_GETWORKAREA, 0, &rc, 0);
//
//	config::FULL_WINDOW_X = rc.right - rc.left;
//	config::FULL_WINDOW_Y = rc.bottom - rc.top;
//
//	window = CreateWindowEx(
//		WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
//		wc.lpszClassName,
//		L"App Locker",
//		WS_POPUP,
//		config::WINDOW_X, config::WINDOW_Y, config::FULL_WINDOW_X, config::FULL_WINDOW_Y,
//		nullptr, nullptr, wc.hInstance, nullptr
//	);
//
//	assert(window && "failed to create window");
//	SetLayeredWindowAttributes(window, RGB(0, 0, 0), BYTE(255), LWA_ALPHA);
//
//	MARGINS margins{ -1 };
//	DwmExtendFrameIntoClientArea(window, &margins);
//
//
//	::ShowWindow(window, cmdShow);
//	::UpdateWindow(window);
//
//	sd.BufferDesc.Width = config::FULL_WINDOW_X;
//	sd.BufferDesc.Height = config::FULL_WINDOW_Y;
//	sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
//	sd.BufferDesc.RefreshRate.Denominator = 1;
//	sd.BufferDesc.RefreshRate.Numerator = 60;
//	sd.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
//	sd.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
//	sd.BufferCount = 2;
//	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
//	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
//	sd.OutputWindow = window;
//	sd.SampleDesc.Count = 1;
//	sd.SampleDesc.Quality = 0;
//	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
//	sd.Windowed = TRUE;
//
//	D3D11CreateDeviceAndSwapChain(
//		nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
//		D3D11_SDK_VERSION,
//		&sd, &pSwap, &pDevice, nullptr, &pContext
//	);
//
//	ID3D11Resource* pBackBuffer = nullptr;
//	pSwap->GetBuffer(0, __uuidof(ID3D11Resource), (void**)&pBackBuffer);
//	pDevice->CreateRenderTargetView(pBackBuffer, nullptr, &pTarget);
//	pBackBuffer->Release();
//}
//
//void Window::HandleMessages()
//{
//	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
//		::TranslateMessage(&msg);
//		::DispatchMessage(&msg);
//
//		if (msg.message == WM_QUIT) {
//			config::isRunning = false;
//			break;
//		}
//	}
//}
//
//void Window::ReadMainAdapter()
//{
//	if (CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&pFactory) == S_OK) {
//		for (UINT i = 0; ; i++) {
//			IDXGIAdapter1* pAdapter{ nullptr };
//			if (pFactory->EnumAdapters1(i, &pAdapter) == DXGI_ERROR_NOT_FOUND) {
//				break;
//			}
//			else {
//				DXGI_ADAPTER_DESC1 ad;
//				pAdapter->GetDesc1(&ad);
//				adapters.push_back(AdapterInfo(pAdapter, ad));
//			}
//		}
//	}
//
//	std::cout << "Main Adapter :\n" << std::endl;
//	size_t vram = 0U;
//	for (auto& info : adapters) {
//		if (info.adapterDesc.DedicatedVideoMemory > vram && !(info.adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
//			mainAdapter = std::move(info);
//			vram = info.adapterDesc.DedicatedVideoMemory;
//		}
//	}
//	std::wcout << "gpu name : " << mainAdapter.adapterDesc.Description << std::endl;
//	std::cout << "vram size : " << mainAdapter.adapterDesc.DedicatedVideoMemory / (1024 * 1024) << " MB" << std::endl << std::endl;
//
//	for (int i = 0; ; i++) {
//		IDXGIOutput* output{ nullptr };
//		if (mainAdapter.adapter->EnumOutputs(i, &output) == DXGI_ERROR_NOT_FOUND) {
//			break;
//		}
//		else {
//			DXGI_OUTPUT_DESC desc;
//			output->GetDesc(&desc);
//			mainAdapter.outputs.push_back(OutputInfo(output, desc));
//		}
//	}
//
//	std::cout << "=========================" << std::endl;
//	std::cout << "Monitors : \n" << std::endl;
//
//	for (auto& output : mainAdapter.outputs) {
//		std::wcout << "monitor name : " << output.outputDesc.DeviceName << std::endl;
//		std::cout << "is using right now ? " << output.outputDesc.AttachedToDesktop << std::endl;
//	}
//
//	mainAdapter.outputs[0].output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
//	output1->DuplicateOutput(pDevice, &duplication);
//}
//
//void Window::CreateTextures()
//{
//	duplication->AcquireNextFrame(100, &frameInfo, &desktopResource);
//	desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&texture);
//
//	D3D11_TEXTURE2D_DESC desc;
//	D3D11_TEXTURE2D_DESC renderDesc;
//	texture->GetDesc(&desc);
//	texture->GetDesc(&renderDesc);
//
//	desc.Usage = D3D11_USAGE_STAGING;
//	desc.BindFlags = 0;
//	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
//	desc.MiscFlags = 0;
//
//	renderDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
//	renderDesc.MiscFlags = 0;
//	renderDesc.CPUAccessFlags = 0;
//	renderDesc.Usage = D3D11_USAGE_DEFAULT;
//
//	pDevice->CreateTexture2D(&desc, nullptr, &stageTexture);
//	pDevice->CreateTexture2D(&renderDesc, nullptr, &renderTex);
//
//
//	duplication->ReleaseFrame();
//
//}
//
//void Window::InitEncoder()
//{
//	codec = avcodec_find_encoder(AV_CODEC_ID_H264);
//	ctx = avcodec_alloc_context3(codec);
//
//	ctx->width = config::SCREEN_W;
//	ctx->height = config::SCREEN_H;
//	ctx->pix_fmt = AV_PIX_FMT_YUV420P;
//	ctx->time_base = { 1, 1 };
//	ctx->framerate = { 1, 1 };
//	ctx->bit_rate = 5 * 1000 * 1000;
//	ctx->max_b_frames = 0;
//	ctx->gop_size = 1;
//
//	avcodec_open2(ctx, codec, nullptr);
//	pkt = av_packet_alloc();
//}
//
//void Window::InitImGui()
//{
//	ImGui::CreateContext();
//	ImGui::StyleColorsDark();
//
//	ImGui_ImplWin32_Init(window);
//	ImGui_ImplDX11_Init(pDevice, pContext);
//}
//
//void Window::MapFrame()
//{
//	pContext->CopyResource(stageTexture, texture);
//
//	D3D11_MAPPED_SUBRESOURCE mapped;
//	pContext->Map(stageTexture, 0, D3D11_MAP_READ, 0, &mapped);
//
//	texture->GetDesc(&texDesc);
//
//	uint8_t* data = (uint8_t*)mapped.pData;
//	buffer = new uint8_t[texDesc.Height * texDesc.Width * 4];
//
//	for (int y = 0; y < texDesc.Height; y++) {
//		memcpy(
//			buffer + y * texDesc.Width * 4,
//			data + y * mapped.RowPitch,
//			texDesc.Width * 4);
//	}
//
//	pContext->Unmap(stageTexture, 0);
//}
//
//void Window::EncodeFrame()
//{
//	pContext->CopyResource(renderTex, texture);
//
//	AVFrame* frame = av_frame_alloc();
//	frame->format = AV_PIX_FMT_YUV420P;
//	frame->width = texDesc.Width;
//	frame->height = texDesc.Height;
//	av_frame_get_buffer(frame, 32);
//
//	if (!sws) {
//		sws = sws_getContext(
//			texDesc.Width,
//			texDesc.Height,
//			AV_PIX_FMT_BGRA,
//
//			texDesc.Width,
//			texDesc.Height,
//			AV_PIX_FMT_YUV420P,
//			SWS_BILINEAR,
//			nullptr, nullptr, nullptr
//		);
//	}
//
//
//	int srcStride = texDesc.Width * 4;
//	sws_scale(sws, &buffer, &srcStride, 0, texDesc.Height, frame->data, frame->linesize);
//	static int64_t pts = 0;
//	frame->pts = pts++;
//	avcodec_send_frame(ctx, frame);
//	av_frame_free(&frame);
//}
//
//void Window::ReadPackets()
//{
//	while (avcodec_receive_packet(ctx, pkt) == 0)
//	{
//		std::cout << "found packet" << std::endl;
//		//std::cout << pkt->size << std::endl;
//		mgr.socket.SendPacket(pkt->data, pkt->size);
//
//		av_packet_unref(pkt);
//	}
//}
//
//Window::Window(HINSTANCE& hInstance, int cmdShow)
//{
//	this->hInstance = &hInstance;
//	this->cmdShow = cmdShow;
//
//	WindowCreate();
//	ReadMainAdapter();
//	CreateTextures();
//	InitEncoder();
//	InitImGui();
//}
//
//Window::~Window()
//{
//	ImGui::DestroyContext();
//	ImGui_ImplDX11_Shutdown();
//	ImGui_ImplWin32_Shutdown();
//
//	if (pDevice != nullptr)
//		pDevice->Release();
//
//	if (pSwap != nullptr)
//		pSwap->Release();
//
//	if (pContext != nullptr)
//		pContext->Release();
//
//	if (pTarget != nullptr)
//		pTarget->Release();
//
//	if (pFactory != nullptr)
//		pFactory->Release();
//
//	for (auto& info : adapters) {
//		for (auto &output : info.outputs) {
//			if (output.output)
//				output.output->Release();
//		}
//
//		if (info.adapter)
//			info.adapter->Release();
//	}
//
//	if (output1 != nullptr)
//		output1->Release();
//
//	if (duplication != nullptr)
//		duplication->Release();
//
//	if (desktopResource != nullptr)
//		desktopResource->Release();
//
//	if (texture != nullptr)
//		texture->Release();
//	
//	if (stageTexture != nullptr)
//		stageTexture->Release();
//
//	if (buffer != nullptr) {
//		delete buffer;
//	}
//
//	::DestroyWindow(window);
//	::UnregisterClass(wc.lpszClassName, wc.hInstance);
//}
//
//void Window::ScreenCapture()
//{
//	HRESULT hr = duplication->AcquireNextFrame(100, &frameInfo, &desktopResource);
//
//	if (FAILED(hr))
//	{
//		duplication->ReleaseFrame();
//		return;
//	}
//
//	if (frameInfo.AccumulatedFrames != 0) {
//		desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&texture);
//
//		if (texture) {
//			if (!srv)
//			{
//				pDevice->CreateShaderResourceView(renderTex, nullptr, &srv);
//			}
//
//			MapFrame();
//			EncodeFrame();
//		}
//
//
//		/*DirectX::SaveWICTextureToFile(
//			pContext,
//			texture,
//			GUID_ContainerFormatJpeg,
//			L"testphoto.jpeg");*/
//
//		duplication->ReleaseFrame();
//	}
//
//}
//
//void Window::Update()
//{
//	while (config::isRunning) {
//		HandleMessages();
//		timer.Update();
//		static double lastTick = 0;
//
//		if (timer.Tick - lastTick >= 1.f / config::fps && config::captureScreen) {
//			ScreenCapture();
//			lastTick = timer.Tick;
//		}
//
//		ReadPackets();
//
//		Render();
//		CanClick();
//		
//		{
//			std::lock_guard<std::mutex>lock(appsMutex);
//			appsCount = config::appsSearching.size();
//		}
//		static int num = appsCount;
//		if (num < appsCount) {
//			for (auto& app : appsSearching) {
//				std::wcout << app << std::endl;
//			}
//			num = appsCount;
//		}
//	
//		std::this_thread::sleep_for(std::chrono::milliseconds(16));
//	}
//}
//
//void Window::Render()
//{
//	ImGui_ImplWin32_NewFrame();
//	ImGui_ImplDX11_NewFrame();
//	ImGui::NewFrame();
//
//	MainWindow();
//
//	ImGui::Render();
//
//	float backColor[] = { 0,0,0,0.0f };
//	pContext->OMSetRenderTargets(1, &pTarget, nullptr);
//	pContext->ClearRenderTargetView(pTarget, backColor);
//	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
//
//	pSwap->Present(1u, 0u);
//}
//
//void Window::MainWindow()
//{
//	BuiltInStyle1();
//	auto& style = GetStyle();
//	style.WindowRounding = 10.f;
//	style.FramePadding = { 10.f, 10.f };
//	style.ItemSpacing = { 10.f,15.f };
//	
//	auto& io = ImGui::GetIO();
//	
//
//	ImGui::SetNextWindowSize({ 600.f,400.f});
//	ImGui::Begin("##main_window", &config::mainWindowOpen);
//	
//	if (ImGui::BeginTabBar("##tabBar")) {
//		if (ImGui::BeginTabItem("main")) {
//			ImGui::Text("Block Apps");
//
//			static char blockedAppText[128] = "app.exe";
//			ImGui::InputTextMultiline("##block_apps", blockedAppText, sizeof(blockedAppText), { 200,40 }, ImGuiInputTextFlags_CharsNoBlank);
//			
//
//			ImGui::SameLine();
//			if (ImGui::Button("Add", { 60.f,40.f })) {
//				if (blockedAppText[0] != '\0') {
//					{
//						std::string text = blockedAppText;
//						std::lock_guard<std::mutex> lock(appsMutex);
//						config::appsSearching.insert(std::wstring(text.begin(), text.end()));
//						appsSearching.insert(std::wstring(text.begin(), text.end()));
//					}
//				}
//			}
//
//			ImGui::Spacing();
//			ImGui::Checkbox("Terminate Blocked Apps", &config::terminateApps);
//
//			ImGui::Text("Found Apps");
//
//			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(10, 8));
//			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 4));
//			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 6));
//
//			ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, ImVec4(0.15f, 0.15f, 0.17f, 1.0f));
//			ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, ImVec4(0.25f, 0.25f, 0.28f, 1.0f));
//			ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(0.18f, 0.18f, 0.20f, 1.0f));
//
//			ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.24f, 0.64f, 0.77f, 1.0f));
//			ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.07f, 0.58f, 0.74f, 1.0f));
//
//			if (ImGui::BeginTable("foundAppsTable", 3,
//				ImGuiTableFlags_Borders |
//				ImGuiTableFlags_RowBg |
//				ImGuiTableFlags_Resizable |
//				ImGuiTableFlags_ScrollY |
//				ImGuiTableFlags_SizingStretchProp)) {
//
//				ImGui::TableSetupColumn("Name");
//				ImGui::TableSetupColumn("PID");
//				ImGui::TableSetupColumn("Uptime");
//
//				std::map<std::wstring, AppFound> apps;
//				{
//					std::lock_guard<std::mutex>lock(appsMutex);
//					apps = appsFound;
//				}
//
//				for (auto& app : apps) {
//					ImGui::TableNextRow();
//
//					ImGui::TableSetColumnIndex(0);
//					ImGui::Text("%s", std::string(app.second.name.begin(),app.second.name.end()).c_str());
//
//					ImGui::TableSetColumnIndex(1);
//					ImGui::Text("%d", app.second.PID);
//
//					ImGui::TableSetColumnIndex(2);
//					ImGui::Text("%f", timer.Tick - app.second.timeStarted);
//
//				}
//
//				ImGui::EndTable();
//			}
//
//			ImGui::PopStyleColor(5);
//			ImGui::PopStyleVar(3);
//
//			
//
//			ImGui::EndTabItem();
//		}
//
//
//
//		if (ImGui::BeginTabItem("screen")) {
//
//			ImGui::Checkbox("Screen Capture", &config::captureScreen);
//			ImGui::SliderInt("FPS", &config::fps,1,60);
//
//
//
//			if (srv && config::captureScreen) {
//				ImGui::Image((ImTextureID)srv, ImVec2(400, 200));
//			}
//
//			ImGui::EndTabItem();
//		}
//
//		ImGui::EndTabBar();
//	}
//
//	ImGui::End();
//}
//
//void Window::CanClick()
//{
//	static bool lastState = false;
//
//	ImGuiIO& io = ImGui::GetIO();
//	bool hover = io.WantCaptureMouse;
//
//	if (hover == lastState)
//		return;
//
//	lastState = hover;
//
//	LONG_PTR ex = GetWindowLongPtr(window, GWL_EXSTYLE);
//
//	if (hover)
//		ex &= ~WS_EX_TRANSPARENT;
//	else
//		ex |= WS_EX_TRANSPARENT;
//
//	SetWindowLongPtr(window, GWL_EXSTYLE, ex);
//}
//
//void Window::BuiltInStyle1()
//{
//	
//	ImGuiStyle* style = &ImGui::GetStyle();
//	style->GrabRounding = 4.0f;
//
//	ImVec4* colors = style->Colors;
//	colors[ImGuiCol_Text] = ColorConvertU32ToFloat4(Spectrum::GRAY800); // text on hovered controls is gray900
//	colors[ImGuiCol_TextDisabled] = ColorConvertU32ToFloat4(Spectrum::GRAY500);
//	colors[ImGuiCol_WindowBg] = ColorConvertU32ToFloat4(Spectrum::GRAY200);
//	colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
//	colors[ImGuiCol_PopupBg] = ColorConvertU32ToFloat4(Spectrum::GRAY50); // not sure about this. Note: applies to tooltips too.
//	colors[ImGuiCol_Border] = ColorConvertU32ToFloat4(Spectrum::GRAY300);
//	colors[ImGuiCol_BorderShadow] = ColorConvertU32ToFloat4(Spectrum::Static::NONE); // We don't want shadows. Ever.
//	colors[ImGuiCol_FrameBg] = ColorConvertU32ToFloat4(Spectrum::GRAY75); // this isnt right, spectrum does not do this, but it's a good fallback
//	colors[ImGuiCol_FrameBgHovered] = ColorConvertU32ToFloat4(Spectrum::GRAY50);
//	colors[ImGuiCol_FrameBgActive] = ColorConvertU32ToFloat4(Spectrum::GRAY200);
//	colors[ImGuiCol_TitleBg] = ColorConvertU32ToFloat4(Spectrum::GRAY300); // those titlebar values are totally made up, spectrum does not have this.
//	colors[ImGuiCol_TitleBgActive] = ColorConvertU32ToFloat4(Spectrum::GRAY200);
//	colors[ImGuiCol_TitleBgCollapsed] = ColorConvertU32ToFloat4(Spectrum::GRAY400);
//	colors[ImGuiCol_MenuBarBg] = ColorConvertU32ToFloat4(Spectrum::GRAY100);
//	colors[ImGuiCol_ScrollbarBg] = ColorConvertU32ToFloat4(Spectrum::GRAY100); // same as regular background
//	colors[ImGuiCol_ScrollbarGrab] = ColorConvertU32ToFloat4(Spectrum::GRAY400);
//	colors[ImGuiCol_ScrollbarGrabHovered] = ColorConvertU32ToFloat4(Spectrum::GRAY600);
//	colors[ImGuiCol_ScrollbarGrabActive] = ColorConvertU32ToFloat4(Spectrum::GRAY700);
//	colors[ImGuiCol_CheckMark] = ColorConvertU32ToFloat4(Spectrum::BLUE500);
//	colors[ImGuiCol_SliderGrab] = ColorConvertU32ToFloat4(Spectrum::GRAY700);
//	colors[ImGuiCol_SliderGrabActive] = ColorConvertU32ToFloat4(Spectrum::GRAY800);
//	colors[ImGuiCol_Button] = ColorConvertU32ToFloat4(Spectrum::GRAY75); // match default button to Spectrum's 'Action Button'.
//	colors[ImGuiCol_ButtonHovered] = ColorConvertU32ToFloat4(Spectrum::GRAY50);
//	colors[ImGuiCol_ButtonActive] = ColorConvertU32ToFloat4(Spectrum::GRAY200);
//	colors[ImGuiCol_Header] = ColorConvertU32ToFloat4(Spectrum::BLUE400);
//	colors[ImGuiCol_HeaderHovered] = ColorConvertU32ToFloat4(Spectrum::BLUE500);
//	colors[ImGuiCol_HeaderActive] = ColorConvertU32ToFloat4(Spectrum::BLUE600);
//	colors[ImGuiCol_Separator] = ColorConvertU32ToFloat4(Spectrum::GRAY400);
//	colors[ImGuiCol_SeparatorHovered] = ColorConvertU32ToFloat4(Spectrum::GRAY600);
//	colors[ImGuiCol_SeparatorActive] = ColorConvertU32ToFloat4(Spectrum::GRAY700);
//	colors[ImGuiCol_ResizeGrip] = ColorConvertU32ToFloat4(Spectrum::GRAY400);
//	colors[ImGuiCol_ResizeGripHovered] = ColorConvertU32ToFloat4(Spectrum::GRAY600);
//	colors[ImGuiCol_ResizeGripActive] = ColorConvertU32ToFloat4(Spectrum::GRAY700);
//	colors[ImGuiCol_PlotLines] = ColorConvertU32ToFloat4(Spectrum::BLUE400);
//	colors[ImGuiCol_PlotLinesHovered] = ColorConvertU32ToFloat4(Spectrum::BLUE600);
//	colors[ImGuiCol_PlotHistogram] = ColorConvertU32ToFloat4(Spectrum::BLUE400);
//	colors[ImGuiCol_PlotHistogramHovered] = ColorConvertU32ToFloat4(Spectrum::BLUE600);
//	colors[ImGuiCol_TextSelectedBg] = ColorConvertU32ToFloat4((Spectrum::BLUE400 & 0x00FFFFFF) | 0x33000000);
//	colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
//	colors[ImGuiCol_NavHighlight] = ColorConvertU32ToFloat4((Spectrum::GRAY900 & 0x00FFFFFF) | 0x0A000000);
//	colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
//	colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
//	colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.20f, 0.20f, 0.20f, 0.35f);
//	
//}
