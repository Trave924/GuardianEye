#include "pch.h"
#include "Core.h"

void Core::ReadMainAdapter()
{
	if (CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&pFactory) == S_OK) {
		for (UINT i = 0; ; i++) {
			IDXGIAdapter1* pAdapter{ nullptr };
			if (pFactory->EnumAdapters1(i, &pAdapter) == DXGI_ERROR_NOT_FOUND) {
				break;
			}
			else {
				DXGI_ADAPTER_DESC1 ad;
				pAdapter->GetDesc1(&ad);
				adapters.push_back(AdapterInfo(pAdapter, ad));
			}
		}
	}

	std::cout << "Main Adapter :\n" << std::endl;
	size_t vram = 0U;
	IDXGIOutput* output{ nullptr };
	for (auto& info : adapters) {
		/*if (info.adapterDesc.DedicatedVideoMemory > vram && !(info.adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
			mainAdapter = std::move(info);
			vram = info.adapterDesc.DedicatedVideoMemory;
		}*/
		if (info.adapter->EnumOutputs(0, &output) != DXGI_ERROR_NOT_FOUND) {
			mainAdapter = std::move(info);
			output->Release();
			break;
		}
	}
	std::wcout << "gpu name : " << mainAdapter.adapterDesc.Description << std::endl;
	std::cout << "vram size : " << mainAdapter.adapterDesc.DedicatedVideoMemory / (1024 * 1024) << " MB" << std::endl << std::endl;

	for (int i = 0; ; i++) {
		IDXGIOutput* output{ nullptr };
		if (mainAdapter.adapter->EnumOutputs(i, &output) == DXGI_ERROR_NOT_FOUND) {
			break;
		}
		else {
			DXGI_OUTPUT_DESC desc;
			output->GetDesc(&desc);
			mainAdapter.outputs.push_back(OutputInfo(output, desc));
		}
	}

	std::cout << "=========================" << std::endl;
	std::cout << "Monitors : \n" << std::endl;

	for (auto& output : mainAdapter.outputs) {
		std::wcout << "monitor name : " << output.outputDesc.DeviceName << std::endl;
		std::cout << "is using right now ? " << output.outputDesc.AttachedToDesktop << std::endl;
	}

	if (mainAdapter.outputs.size() > 0) {
		mainAdapter.outputs[0].output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
		output1->DuplicateOutput(pDevice, &duplication);
	}
}

	

void Core::CreateTextures()
{
	duplication->AcquireNextFrame(100, &frameInfo, &desktopResource);
	desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&texture);

	D3D11_TEXTURE2D_DESC desc;
	D3D11_TEXTURE2D_DESC renderDesc;
	texture->GetDesc(&desc);
	texture->GetDesc(&renderDesc);

	desc.Usage = D3D11_USAGE_STAGING;
	desc.BindFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.MiscFlags = 0;

	renderDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	renderDesc.CPUAccessFlags = 0;
	renderDesc.Usage = D3D11_USAGE_DEFAULT;
	renderDesc.MiscFlags = D3D11_RESOURCE_MISC_SHARED_NTHANDLE | D3D11_RESOURCE_MISC_SHARED;

	pDevice->CreateTexture2D(&desc, nullptr, &stageTexture);
	HRESULT hr = pDevice->CreateTexture2D(&renderDesc, nullptr, &renderTex);

	if (FAILED(hr))
	{
		std::cout << "CreateTexture2D failed: 0x"
			<< std::hex << hr << std::endl;
		return;
	}

	renderTex->QueryInterface(
		__uuidof(IDXGIResource1),
		(void**)&dxgiRes1
	);

	auto result = dxgiRes1->CreateSharedHandle(
		nullptr,
		DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE,
		sharedHandleName.c_str(),
		&sharedHandle
	);

	uint64_t handleValue = (uint64_t)sharedHandle;

	duplication->ReleaseFrame();

}

void Core::InitEncoder()
{
	codec = avcodec_find_encoder(AV_CODEC_ID_H264);
	ctx = avcodec_alloc_context3(codec);

	ctx->width = config::SCREEN_W;
	ctx->height = config::SCREEN_H;
	ctx->pix_fmt = AV_PIX_FMT_YUV420P;
	ctx->time_base = { 1, 1 };
	ctx->framerate = { 1, 1 };
	ctx->bit_rate = 5 * 1000 * 1000;
	ctx->max_b_frames = 0;
	ctx->gop_size = 1;

	avcodec_open2(ctx, codec, nullptr);
	pkt = av_packet_alloc();
}

void Core::MapFrame()
{
	pContext->CopyResource(stageTexture, texture);

	D3D11_MAPPED_SUBRESOURCE mapped;
	pContext->Map(stageTexture, 0, D3D11_MAP_READ, 0, &mapped);

	texture->GetDesc(&texDesc);

	mappedData = (uint8_t*)mapped.pData;
	buffer.resize(texDesc.Height * texDesc.Width * 4);

	for (int y = 0; y < texDesc.Height; y++) {
		memcpy(
			buffer.data() + y * texDesc.Width * 4,
			mappedData + y * mapped.RowPitch,
			texDesc.Width * 4);
	}

	pContext->Unmap(stageTexture, 0);
}

void Core::EncodeFrame()
{
	pContext->CopyResource(renderTex, texture);

	AVFrame* frame = av_frame_alloc();
	frame->format = AV_PIX_FMT_YUV420P;
	frame->width = texDesc.Width;
	frame->height = texDesc.Height;
	av_frame_get_buffer(frame, 32);

	if (!sws) {
		sws = sws_getContext(
			texDesc.Width,
			texDesc.Height,
			AV_PIX_FMT_BGRA,

			texDesc.Width,
			texDesc.Height,
			AV_PIX_FMT_YUV420P,
			SWS_BILINEAR,
			nullptr, nullptr, nullptr
		);
	}


	int srcStride = texDesc.Width * 4;
	uint8_t* data = buffer.data();
	sws_scale(sws, &data, &srcStride, 0, texDesc.Height, frame->data, frame->linesize);
	static int64_t pts = 0;
	frame->pts = pts++;
	avcodec_send_frame(ctx, frame);
	av_frame_free(&frame);
}

void Core::ReadPackets()
{
	while (avcodec_receive_packet(ctx, pkt) == 0)
	{
		//std::cout << "found packet" << std::endl;
		//std::cout << pkt->size << std::endl;
		network.SendPacket(pkt->data, pkt->size);

		av_packet_unref(pkt);
	}
}

Core::Core()
{
	ID3D11Device* baseDevice{ nullptr };
	ID3D11DeviceContext* baseContext{ nullptr };


	D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,D3D11_SDK_VERSION,&baseDevice, 0, &baseContext);
	baseDevice->QueryInterface(IID_PPV_ARGS(&pDevice));
	baseContext->QueryInterface(IID_PPV_ARGS(&pContext));

	ReadMainAdapter();
	CreateTextures();
	InitEncoder();
	
	/*pipeService = PipesHandler(L"Service");
	pipeService.CreatePipe();
	pipeService.ReadPipe();
	pipeServiceThread = std::thread([&]() {
		pipeService.Read();
	});*/

	/*pipeUI = PipesHandler(L"UI");
	pipeUI.CreatePipe();
	pipeUI.ReadPipe();

	pipeReaderUIThread = std::thread([&]() {
		pipeUI.Read();
	});*/

	appsListed = appsListedSnapshot.Get();

	InitEvents();

	network.Start();

	try {
		LanDiscovery lanDiscovery;
		lanThread = std::thread([&]() {
			lanDiscovery.Search();
		});
	}
	catch (std::exception& e) {
		std::cout << e.what() << std::endl;
	}
}

Core::~Core()
{
	
	if (pDevice != nullptr)
		pDevice->Release();

	if (pContext != nullptr)
		pContext->Release();


	if (pFactory != nullptr)
		pFactory->Release();

	for (auto& info : adapters) {
		for (auto& output : info.outputs) {
			if (output.output)
				output.output->Release();
		}

		if (info.adapter)
			info.adapter->Release();
	}

	if (output1 != nullptr)
		output1->Release();

	if (duplication != nullptr)
		duplication->Release();

	if (desktopResource != nullptr)
		desktopResource->Release();

	if (texture != nullptr)
		texture->Release();

	if (stageTexture != nullptr)
		stageTexture->Release();

	if (mappedData != nullptr)
		delete mappedData;

	pipeServiceThread.join();
	pipeReaderUIThread.join();
	pipeWriterUIThread.join();
	pipeUI.ClosePipes();
	lanThread.join();

	CloseHandle(sharedHandle);
}

void Core::ScreenCapture()
{
	HRESULT hr = duplication->AcquireNextFrame(100, &frameInfo, &desktopResource);

	if (FAILED(hr))
	{
		duplication->ReleaseFrame();
		return;
	}

	if (frameInfo.AccumulatedFrames != 0) {
		desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&texture);

		if (texture) {
			MapFrame();
			EncodeFrame();
			ReadPackets();
		}

		duplication->ReleaseFrame();
	}

}

void Core::SendAppInfo()
{

}

void Core::InitEvents()
{
	event.While("ScreenCapture", When(config::captureScreen), [&]() {ScreenCapture(); }, nullptr, Timed([&]() {return (1.f / config::fps); }));
	event.While("VersionCheck", When(true), [&]() {
		json msg;
		msg["num"] = 0;
		msg["version"] = config::version;
		network.SendSocketMessage("VersionCheck", msg);
	}, nullptr, Timed(600.f));
	/*event.On("pipeServiceOffline", When(pipeService.isOnline, ET::EqualTo(false)), [&]() {
		pipeService.CreatePipe();
		pipeService.ReadPipe();

		if (pipeServiceThread.joinable()) {
			pipeServiceThread.join();
		}

		pipeServiceThread = std::thread([&]() {
			pipeService.Read();
		});
	});*/
	// TODO : there's a block in while find out why later
	event.While("pipeUiOffline", When(pipeUI.isOnline, ET::EqualTo(false)), [&]() {
		if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState('G') & 0x8000)) {
			pipeService.WriteMessage(OpenUiMessage());

			pipeUI.CreatePipe();
			pipeUI.ReadPipe();

			if (pipeReaderUIThread.joinable()) {
				pipeReaderUIThread.join();
			}

			pipeReaderUIThread = std::thread([&]() {
				pipeUI.Read();
			});
		}
	});
	// not thread safe , check later
	event.OnChange("newApps", Change([&]() {return config::appsSearching.size(); }), [&]() {
		for (auto& app : config::appsSearching) {
			std::wcout << app << std::endl;
		}
	});
	event.OnChange("newAppsListed", Change([&]() {return appsListedSnapshot.Version(); }), [&]() {
		appsListed = appsListedSnapshot.Get();
		//json::list msg;
		for (auto& app : *appsListed) {
			pipeUI.WriteMessage(AppMessage(app.second));
			//SioSendApp(msg, app.second);
		}
		/*json data;
		data["hwid"] = network.HWID;
		data["times"] = std::move(msg);
		network.SendSocketMessage("ListedApps", json(std::move(data)));*/
	});
	event.OnChange("newAppsFound", Change([&]() {return appsFoundSnapshot.Version(); }), [&]() {
		appsFound = appsFoundSnapshot.Get();
		json::list msg;
		for (auto& app : *appsFound) {
			pipeUI.WriteMessage(AppFoundMessage(app.second));
			SioSendApp(msg, app.second);
		}
		pipeUI.WriteMessage(vectorFinished(MT_STATUS_APP_FOUND));
		json data;
		data["hwid"] = network.HWID;
		data["times"] = std::move(msg);
		network.SendSocketMessage("apps-usage", json(data));
		network.SendPostHttpMessage("/api/device/sendData", std::move(data));

	});
	event.On("newTcpApps", When(appsTcpNewData), [&]() {
		json::list msg;
		msg.push_back({ { "hwid",network.HWID } });
		for (auto& app : appsTCP) {
			pipeUI.WriteMessage(TcpVectorMessageWithName(app.second));
			SioSendAppTCP(msg, app.second);
		}
		json data;
		data["hwid"] = network.HWID;
		data["session"] = std::move(msg);
		network.SendSocketMessage("tcp-usage", json(data));
		network.SendPostHttpMessage("/api/device/sendData", std::move(data));
		pipeUI.WriteMessage(vectorFinished(MT_STATUS_APP_DATA_USAGE_WITH_NAME));
	});
	event.On("IsServiceRunning", When(config::isServiceRunning, ET::EqualTo(false)), [&]() {pipeService.WriteMessage(StopServiceMessage()); });
	event.OnChange("AutoOpenCore", Change(config::autoOpenCore), [&]() {pipeService.WriteMessage(AutoOpenCoreMessage(config::autoOpenCore.load())); });
	event.On("UpdateNow", When(config::updateNow), [&]() {
		pipeUI.WriteMessage(StopUiMessage());
		pipeService.WriteMessage(StopServiceMessage());
		std::exit(0);
	});
	event.On("GetPrayTime", When(config::prayTimeReady, ET::EqualTo(false)), [&]() {
		auto response = pt.GetPrayTime();
		if (response.first) 
			config::prayTimeReady = response.first;

		for (auto& time : response.second) {
			int hours = std::stoi(time.second.substr(0, 2));
			int minutes = std::stoi(time.second.substr(3, 2));
			times.push_back({ time.first, hours,minutes });			
		}
		std::sort(times.begin(), times.end());

		for (auto& time : times) {
			pipeUI.WriteMessage(TimeNameMessage(time.name, time.hours, time.mins, true));
		}
		pipeUI.WriteMessage(vectorFinished(MT_SETTINGS_TIME_NAMES));

	});
	event.On("PrayTimeStarted", When(config::prayTimeReady), [&]() {
		event.BeginBatch();

		for (auto& data : times) 
			event.On(data.name, When(config::prayTimeReady), PrintCopy(data.name, " Started"), nullptr, Timed(0.f), false, StaticTimed(data.hours,data.mins));

		event.EndBatch();
	});
	event.OnChange("GetTime", Change([&]() {return config::timesSnapshot.Version(); }), [&]() {
		std::vector<TimeEvent> newTimes;
		{
			std::lock_guard lock(config::mutex);
			newTimes = *(config::timesSnapshot.Get());
		}
		for (const auto& time : newTimes) {
			if (time.state) {
				if (std::find_if(times.begin(), times.end(), [&time](const TimeEvent& t) {return t.name == time.name; }) == times.end ()) {
					times.push_back(time);
					event.On(time.name, When(config::prayTimeReady), Do(PrintCopy(time.name, " Started"), [&](){
						std::vector<std::wstring> apps;
						auto action = config::timeAction.load();
						{ std::lock_guard lock(config::mutex); apps = config::timeActionApps; }
						if (action == TA_NOTHING) {
							for (auto& name : apps) 
								ResumeProcess(name);
						}
						else if (action == TA_FREEZE) {
							for (auto& name : apps)
								SuspendProcess(name);
						}
						else if (action == TA_TERMINATE) {
							for (auto& name : apps)
								TermenaiteProcess(name);
						}
							
					}), nullptr, Timed(0.f), false, StaticTimed(time.hours, time.mins));
				}
				else {
					event.Remove(time.name);
					event.On(time.name, When(config::prayTimeReady), Do(PrintCopy(time.name, " Started"),[&](){
						std::vector<std::wstring> apps;
						auto action = config::timeAction.load();
						{ std::lock_guard lock(config::mutex); apps = config::timeActionApps; }
						if (action == TA_NOTHING) {
							for (auto& name : apps)
								ResumeProcess(name);
						}
						else if (action == TA_FREEZE) {
							for (auto& name : apps)
								SuspendProcess(name);
						}
						else if (action == TA_TERMINATE) {
							for (auto& name : apps)
								TermenaiteProcess(name);
						}
					}), nullptr, Timed(0.f), false, StaticTimed(time.hours, time.mins));
					// add overwrite
				}
			}
			else {
				std::erase_if(times, [&time](const TimeEvent& t) {return t.name == time.name; });
				event.Remove(time.name);
			}
		}

		std::sort(times.begin(), times.end());
		json::list msg;
		for (auto& time : times) {
			pipeUI.WriteMessage(TimeNameMessage(time.name, time.hours, time.mins, time.state));
			msg.push_back({ {"name",time.name},{"hours",time.hours},{"mins",time.mins} });
		}
		json data;
		data["hwid"] = network.HWID;
		data["events"] = std::move(msg);
		network.SendSocketMessage("time-usage", data);
		network.SendPostHttpMessage("/api/device/sendData", std::move(data));
		pipeUI.WriteMessage(vectorFinished(MT_SETTINGS_TIME_NAMES));
	});
	event.On("GetData", When(config::getData), [&]() {
		json::list msg;
		for (auto& time : times) {
			msg.push_back({ {"name",time.name},{"hours",time.hours},{"mins",time.mins} });
		}
		json data;
		data["hwid"] = network.HWID;
		data["events"] = std::move(msg);
		network.SendSocketMessage("time-usage", data);
		msg.clear();
		data.clear();

		for (auto& app : *appsFound) {
			SioSendApp(msg, app.second);
		}
		data["hwid"] = network.HWID;
		data["times"] = std::move(msg);
		network.SendSocketMessage("apps-usage", json(data));
		msg.clear();
		data.clear();

		msg.push_back({ { "hwid",network.HWID } });
		for (auto& app : appsTCP) {
			SioSendAppTCP(msg, app.second);
		}
		data["hwid"] = network.HWID;
		data["session"] = std::move(msg);
		network.SendSocketMessage("tcp-usage", json(data));

		config::getData.store(false);
	});
	event.OnChange("NewCommands", Change([&]() {return config::appsCommands.Version(); }),[&](){
		std::lock_guard lock(config::mutex);
		commands = *(config::appsCommands.Get());
	});
}

void Core::Update()
{
	while (config::isRunning) {
		timer.Update();
		event.HandleJobs();

		//ReadPackets();

		{
			std::lock_guard<std::mutex>lock(config::mutex);
			appsCount = config::appsSearching.size();
		}
	
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
}


