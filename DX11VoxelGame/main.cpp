#define UNICODE
#define _UNICODE

//cpp
#include <chrono>
#include <filesystem>
#include <vector>
#include <iostream>
#include <algorithm>
#include <memory>

// win32
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>


//linker
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")


// directx 
#include <d3d11.h>
#include <DirectXMath.h>
#include <dxgi.h>
#include <d3dcompiler.h>


//directxtk
#include <WICTextureLoader.h>
#include <SpriteBatch.h>
#include <CommonStates.h>

// headers
#include "MainWindow.hpp"
#include "input.hpp"
#include "globals.hpp"
#include "World.hpp"
#include "AABB.hpp"

#define WIDTH 1600
#define HEIGHT 900



using namespace DirectX;

ID3D11Device* device = nullptr;
IDXGISwapChain* swapChain = nullptr;
ID3D11DeviceContext* context = nullptr;
ID3D11Buffer* indexBuffer = nullptr;
ID3D11Buffer* constantBuffer = nullptr;
// vertex info



XMVECTOR camPos = XMVectorSet(0, 70, 0, 0);
XMFLOAT3 camRot(0.0, 0.0, 0);
POINT mousePos = { 0,0 };

const size_t slots = 9;
size_t hotbar[slots] = { 1, 2, 3, 4, 257, 6, 7, 8, 9 };
uint8_t currentHotbar = 0;

XMFLOAT4 flush = { 0.5f, 0.7f, 0.95f, 1.0f };


struct Uniforms	
{
	XMMATRIX mvp;
	XMMATRIX world;

	float ID;
	XMFLOAT3 pad0;

	float iTime;
	XMFLOAT2 iResolution;
	float pad1;

	XMFLOAT3 camPos;
	float pad2;

	XMFLOAT4 flushColor = flush;

};

bool saveFlag = false;

bool leftMouseDown = false;

MouseAction mouseAction = MouseAction::None;

size_t selectedSlot = 0;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	AllocConsole();

	FILE* f;
	freopen_s(&f, "CONOUT$", "w", stdout);
	freopen_s(&f, "CONOUT$", "w", stderr);
	freopen_s(&f, "CONIN$", "r", stdin);

	std::cout << "Console is active..." << std::endl;

	World world;

	CoInitializeEx(nullptr, COINIT_MULTITHREADED);


	MainWindow win;


	if (!win.Create(
		L"Voxel Game",
		WS_OVERLAPPEDWINDOW,
		0,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		WIDTH,
		HEIGHT

	)) {
		return -1;
	}

	HWND hwnd = win.Window();

	if (!hwnd) {
		MessageBox(nullptr, L"HWND is NULL. Window creation failed", L"Error", MB_OK);
		return -1;
	}

	ID3DBlob* vsBlob = nullptr;
	ID3DBlob* errorBlob = nullptr;

	D3DCompileFromFile(
		L"vert.hlsl",
		nullptr,
		nullptr,
		"main",
		"vs_5_0",
		0,
		0,
		&vsBlob,
		&errorBlob
	);

	ID3DBlob* psBlob = nullptr;
	ID3DBlob* psError = nullptr;

	D3DCompileFromFile(
		L"pix.hlsl",
		nullptr,
		nullptr,
		"main",  
		"ps_5_0",
		0,
		0,
		&psBlob,
		&psError
	);




	if (psError)
	{
		OutputDebugStringA((char*)psError->GetBufferPointer());
	}

	if (errorBlob)
	{
		OutputDebugStringA((char*)errorBlob->GetBufferPointer());
	}

	if (vsBlob == nullptr || psBlob == nullptr) {
		MessageBox(hwnd, L"Shader failed to compile", L"Error", MB_OK);
		return -1;
	}

	

	DXGI_SWAP_CHAIN_DESC sd;
	ZeroMemory(&sd, sizeof(sd));
	sd.BufferCount = 2;
	sd.BufferDesc.Width = WIDTH;
	sd.BufferDesc.Height = HEIGHT;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = hwnd;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;


	D3D_FEATURE_LEVEL FeatureLevels = D3D_FEATURE_LEVEL_11_0;

	HRESULT hr = S_OK;
	D3D_FEATURE_LEVEL FeatureLevel;

	

	if (FAILED(hr = D3D11CreateDeviceAndSwapChain(NULL,
		D3D_DRIVER_TYPE_HARDWARE,
		NULL,
		0,
		&FeatureLevels,
		1,
		D3D11_SDK_VERSION,
		&sd,
		&swapChain,
		&device,
		&FeatureLevel,
		&context)))
	{
		MessageBox(nullptr, L"D3D11CreateDeviceAndSwapChain failed", L"Error", MB_OK);
		return 0;
	}

	if (!std::filesystem::exists("texturemap.png"))
	{
		MessageBox(nullptr, L"texturemap.png NOT FOUND", L"ERROR", MB_OK);
		return -1;
	}

	ID3D11ShaderResourceView* texSRV = nullptr;
	hr = CreateWICTextureFromFile(
		device,
		context,
		L"texturemap.png",
		0,
		&texSRV

	);

	if (FAILED(hr))
	{
		wchar_t buf[256];
		swprintf_s(buf, L"Texture load FAILED. HRESULT: 0x%08X", hr);
		MessageBox(nullptr, buf, L"ERROR", MB_OK);
		return -1;
	}

	ID3D11ShaderResourceView* slotSRV = nullptr;
	hr = CreateWICTextureFromFile(
		device,
		context,
		L"slot.png",
		0,
		&slotSRV

	);

	if (FAILED(hr))
	{
		wchar_t buf[256];
		swprintf_s(buf, L"Texture load FAILED. HRESULT: 0x%08X", hr);
		MessageBox(nullptr, buf, L"ERROR", MB_OK);
		return -1;
	}

	ID3D11ShaderResourceView* crosshairSRV = nullptr;

	hr = CreateWICTextureFromFile(
		device,
		context,
		L"crosshair.png",
		nullptr,
		&crosshairSRV
	);

	if (FAILED(hr))
	{
		wchar_t buf[256];
		swprintf_s(buf, L"Texture load FAILED. HRESULT: 0x%08X", hr);
		MessageBox(nullptr, buf, L"ERROR", MB_OK);
		return -1;
	}

	ID3D11ShaderResourceView* itemsSRV = nullptr;

	hr = CreateWICTextureFromFile(
		device,
		context,
		L"itemmap.png",
		nullptr,
		&itemsSRV
	);

	if (FAILED(hr))
	{
		wchar_t buf[256];
		swprintf_s(buf, L"Texture load FAILED. HRESULT: 0x%08X", hr);
		MessageBox(nullptr, buf, L"ERROR", MB_OK);
		return -1;
	}

	ID3D11SamplerState* sampler = nullptr;

	D3D11_SAMPLER_DESC sampDesc = {};
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	sampDesc.MinLOD = 0;
	sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

	device->CreateSamplerState(&sampDesc, &sampler);

	D3D11_RASTERIZER_DESC rasterDesc = {};
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.CullMode = D3D11_CULL_BACK;
	rasterDesc.FrontCounterClockwise = false;

	ID3D11RasterizerState* rasterState = nullptr;
	device->CreateRasterizerState(&rasterDesc, &rasterState);

	context->RSSetState(rasterState);


	ID3D11Texture2D* backBuffer = nullptr;
	ID3D11RenderTargetView* rtv = nullptr;

	swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);

	device->CreateRenderTargetView(backBuffer, nullptr, &rtv);

	backBuffer->Release();

	ID3D11DepthStencilState* depthStencilState = nullptr;
	ID3D11Texture2D* depthTexture = nullptr;
	ID3D11DepthStencilView* depthView = nullptr;
	ID3D11BlendState* blendState = nullptr;


	D3D11_DEPTH_STENCIL_DESC desc = {};
	desc.DepthEnable = TRUE;
	desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	desc.DepthFunc = D3D11_COMPARISON_LESS;

	D3D11_BLEND_DESC bld = {};
	bld.RenderTarget[0].BlendEnable = TRUE;
	bld.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	bld.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	bld.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;

	bld.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	bld.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
	bld.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;

	bld.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	device->CreateBlendState(&bld, &blendState);
	context->OMSetBlendState(blendState, nullptr, 0xffffffff);

	device->CreateDepthStencilState(&desc, &depthStencilState);
	context->OMSetDepthStencilState(depthStencilState, 0);

	D3D11_TEXTURE2D_DESC depthDesc = {};
	depthDesc.Width = WIDTH;
	depthDesc.Height = HEIGHT;
	depthDesc.MipLevels = 1;
	depthDesc.ArraySize = 1;
	depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depthDesc.SampleDesc.Count = 1;
	depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

	device->CreateTexture2D(&depthDesc, nullptr, &depthTexture);
	device->CreateDepthStencilView(depthTexture, nullptr, &depthView);

	if (!depthView) {
		MessageBox(hwnd, L"DepthView failed to create", L"Error", MB_OK);
		return -1;
	}


	context->OMSetRenderTargets(1, &rtv, depthView);

	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(Uniforms);
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	device->CreateBuffer(&bd, nullptr, &constantBuffer);

	D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
		{
			"POSITION",
			0,
			DXGI_FORMAT_R32G32B32_FLOAT,
			0,
			0,
			D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"TEXCOORD",
			0,
			DXGI_FORMAT_R32G32_FLOAT,
			0,
			12,
			D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"TEXCOORD",
			2,
			DXGI_FORMAT_R32_FLOAT,
			0,
			20,
			D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"TEXCOORD",
			3,
			DXGI_FORMAT_R32_FLOAT,
			0,
			24,
			D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"TEXCOORD",
			4,
			DXGI_FORMAT_R32_FLOAT,
			0,
			28,
			D3D11_INPUT_PER_VERTEX_DATA,
			0
		}
	};

	ID3D11InputLayout* inputLayout = nullptr;

	device->CreateInputLayout(
		layoutDesc,
		5,
		vsBlob->GetBufferPointer(),
		vsBlob->GetBufferSize(),
		&inputLayout
	);

	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	context->IASetInputLayout(inputLayout);

	ID3D11VertexShader* vertexShader = nullptr;
	ID3D11PixelShader* pixelShader = nullptr;

	device->CreateVertexShader(
		vsBlob->GetBufferPointer(),
		vsBlob->GetBufferSize(),
		nullptr,
		&vertexShader
	);

	device->CreatePixelShader(
		psBlob->GetBufferPointer(),
		psBlob->GetBufferSize(),
		nullptr,
		&pixelShader
	);

	context->VSSetShader(vertexShader, nullptr, 0);
	context->PSSetShader(pixelShader, nullptr, 0);

	D3D11_VIEWPORT viewport = {};
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = WIDTH;
	viewport.Height = HEIGHT;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	context->RSSetViewports(1, &viewport);
	context->VSSetConstantBuffers(0, 1, &constantBuffer);
	context->PSSetConstantBuffers(0, 1, &constantBuffer);

	//time
	LARGE_INTEGER frequency;
	LARGE_INTEGER lastTime, currentTime;

	float timeSinceFrame = 0.0f;

	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&lastTime);

	XMVECTOR velocity = XMVectorZero();

	size_t selectedBlock = 8;

	std::unique_ptr<SpriteBatch> spriteBatch;
	std::unique_ptr<CommonStates> states;

	spriteBatch = std::make_unique<SpriteBatch>(context);
	states = std::make_unique<CommonStates>(device);

	
	
	

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);
	

	

	bool running = true;

	MSG msg = {};

	


	while (running) {

		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
				running = false;

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		//render loop

		QueryPerformanceCounter(&currentTime);

		float deltaTime = (currentTime.QuadPart - lastTime.QuadPart) / (float)frequency.QuadPart;

		int fps = (int)roundf((1 / deltaTime) / 10) * 10;
		std::wstring title = L"Voxel Game (" + std::to_wstring(fps) + L" fps)";
		SendMessage(hwnd, WM_SETTEXT, 0, (LPARAM)title.c_str());

		context->ClearDepthStencilView(depthView, D3D11_CLEAR_DEPTH, 1.0f, 0);
		
		float color[4];
		memcpy(color, &flush, sizeof(XMFLOAT4));
		context->ClearRenderTargetView(rtv, color);

		auto now = std::chrono::high_resolution_clock::now();
		std::chrono::duration<float> seconds = now.time_since_epoch();

		

		context->PSSetShaderResources(0, 1, &texSRV);
		context->PSSetSamplers(0, 1, &sampler);

		XMMATRIX proj =
			XMMatrixPerspectiveFovLH(
				XMConvertToRadians(70.0f),
				(float)WIDTH / (float)HEIGHT,
				0.1f,
				100.f
			);
		//std::sin(seconds.count()) * 3 - 4
		
		D3D11_MAPPED_SUBRESOURCE mapped;

		XMFLOAT3 camPosF3;
		XMStoreFloat3(&camPosF3, camPos);

		Uniforms u;
		u.iResolution = XMFLOAT2((float)WIDTH, (float)HEIGHT);
		u.iTime = seconds.count();
		u.camPos = camPosF3;
		u.flushColor = flush;
		

		// camera

		POINT lastMouse = mousePos;
		GetCursorPos(&mousePos);

		POINT center = { WIDTH / 2, HEIGHT / 2 };

		ClientToScreen(hwnd, &center);

		POINT mouseDelta = { center.x - mousePos.x , center.y - mousePos.y };




		SetCursorPos(center.x, center.y);
		ShowCursor(FALSE);


		camRot.x -= (float)mouseDelta.y * 0.0075;

		constexpr float maxPitch = XMConvertToRadians(89.9f);
		camRot.x = std::clamp(camRot.x, -maxPitch, maxPitch);


		camRot.y -= (float)mouseDelta.x * 0.0075;

		

		XMVECTOR eye = camPos;

		XMVECTOR forwardVector = XMVectorSet(0, 0, 1, 0);
		XMVECTOR quatEyeRot = XMQuaternionRotationRollPitchYaw(
			camRot.x,
			camRot.y,
			0.0f
		);

		XMMATRIX eyeRot = XMMatrixRotationQuaternion(quatEyeRot);

		XMVECTOR rotatedVector = XMVector3TransformNormal(forwardVector, eyeRot);
		

		XMVECTOR at = XMVectorAdd(eye, rotatedVector);

		XMVECTOR up = XMVectorSet(0, 1, 0, 0);

		XMVECTOR rightVector = XMVector3Normalize(XMVector3Cross(up, rotatedVector));

		XMMATRIX view = XMMatrixLookAtLH(eye, at, up);


		

		bool grounded = false;

		

		// handle user input

		const float gravity = -1.0 / 2.0f;
		float speed = 4.f;

		XMVECTOR move = { 0, 0, 0 };
		XMVECTOR forward = XMVectorScale(rotatedVector, speed * deltaTime);
		XMVECTOR right = XMVectorScale(rightVector, speed * deltaTime);



		// wasd
		if (GetAsyncKeyState(GAME_MOVE_FORWARD) & 0x8000) {
			move = XMVectorAdd(move, forward);
		}
		else if (GetAsyncKeyState(GAME_MOVE_BACKWARD) & 0x8000) {
			move = XMVectorAdd(move, XMVectorScale(forward, -1));
		}
		if (GetAsyncKeyState(GAME_MOVE_RIGHT) & 0x8000) {
			move = XMVectorAdd(move, right);
		}
		else if (GetAsyncKeyState(GAME_MOVE_LEFT) & 0x8000) {
			move = XMVectorAdd(move, XMVectorScale(right, -1));
		}

		if (saveFlag) {
			world.Save();
		}


		// inventory

		if (GetAsyncKeyState(GAME_INVENTORY) & 0x8000) {
			
		}

		// numbers

		// '0' is 0x30
		for (size_t i = 0; i < slots; i++) {
			uint8_t key = 0x30 + i;

			
			if (GetAsyncKeyState(key) & 0x1) {
				size_t hotbar = min(i - 1, slots);

				if (selectedSlot != hotbar) {
					selectedSlot = hotbar;
				}
				else {
					selectedSlot = -1;
				}
				
			}
		}

		// switch Hotbar
		
		SHORT upKey = GetAsyncKeyState(VK_UP);
		if (upKey & 0x1 || GetAsyncKeyState(VK_DOWN) & 0x1) {
			currentHotbar += upKey & 0x1 ? 1 : -1;
			currentHotbar %= 4;

			for (size_t i = 0; i < slots; i++) {
				hotbar[i] = (currentHotbar * slots) + i + 1;
			}
		}

		

		XMVECTOR moveVec = XMVectorSet(XMVectorGetX(move), 0.0f, XMVectorGetZ(move), 0.0f);
		moveVec = XMVector3Normalize(moveVec);
		moveVec = XMVectorScale(moveVec, speed * deltaTime);



		AABB player = {
			{ camPosF3.x - 0.3f, camPosF3.y - playerHeight, camPosF3.z - 0.3f},
			{ camPosF3.x + 0.3f, camPosF3.y, camPosF3.z + 0.3f },
		};
		AABB next = player;

		XMFLOAT3 moveVecF3 = {};
		XMStoreFloat3(&moveVecF3, moveVec);

		next.min.x += moveVecF3.x;
		next.max.x += moveVecF3.x;

		if (!IsColliding(world, next)) {
			float vx = XMVectorGetX(moveVec);
			camPos = XMVectorAdd(camPos, XMVectorSet(vx, 0.0f, 0.0f, 0.0f));
		}

		float vy = XMVectorGetY(velocity);

		next = player;
		next.min.y += vy;
		next.max.y += vy;

		XMFLOAT3 blockPos = {camPosF3.x, camPosF3.y - playerHeight, camPosF3.z};
		if (IsColliding(world, next)) {
			velocity = XMVectorSetY(velocity, 0.0f);
			
			XMFLOAT3 nextPos = { camPosF3.x, camPosF3.y - vy, camPosF3.z };
			if (!IsInBlock(nextPos, blockPos, false)) {
				grounded = true;
			}
		}

		next = player;
		next.min.z += moveVecF3.z;
		next.max.z += moveVecF3.z;

		if (!IsColliding(world, next)) {
			float vz = XMVectorGetZ(moveVec);
			camPos = XMVectorAdd(camPos, XMVectorSet(0.0f, 0.0f, vz, 0.0f));
		}

		if (IsColliding(world, player)) {
			camPos = XMVectorAdd(camPos, XMVectorSet(0.0f, 5.0f * deltaTime, 0.0f, 0.0f));
		}

		if (mouseAction == MouseAction::Left || mouseAction == MouseAction::Right) {
			Ray ray = { };

			XMStoreFloat3(&ray.Origin, camPos);
			XMStoreFloat3(&ray.Direction, XMVector3Normalize(rotatedVector));

			RaycastInfo result = world.WorldRay(ray, 10);

			if (result.block != nullptr) {


				uint8_t ID = *result.block;
				XMFLOAT3 normal = result.normal;

				XMFLOAT3 pos = result.position;
				XMFLOAT3 placePos = pos;
				XMVECTOR placeV = XMVectorSet(pos.x + normal.x, pos.y + normal.y, pos.z + normal.z, 0.0f);
				XMStoreFloat3(&placePos, placeV);

				if (mouseAction == MouseAction::Left) {
					world.SetBlock(pos.x, pos.y, pos.z, 0);
				}
				else {
					std::cout << hotbar[selectedSlot] << std::endl;
					world.SetBlock(placePos.x, placePos.y, placePos.z, hotbar[selectedSlot]);

				}


			}
		}
		mouseAction = MouseAction::None;

		if (camPosF3.y < 0) {
			camPos = XMVectorSet(16, 80, 16, 0);
			velocity = XMVectorSetY(velocity, 0);
		}

		float jump = 8 * deltaTime;

		next = player;
		next.min.y += jump;
		next.max.y += jump;

		// jump
		if (GetAsyncKeyState(GAME_JUMP) & 0x8000) {
			if (grounded && XMVectorGetY(velocity) == 0 && !IsColliding(world, next)) {
				velocity = XMVectorSet(0, jump, 0, 0);
			}

			
		}
		else {
			if (grounded) {
				velocity = XMVectorSetY(velocity, 0);
			}
		}
		velocity = XMVectorSetY(velocity, min(XMVectorGetY(velocity), 8.f * deltaTime)); // prevent any kind of jumps greater than the intended jump height
		camPos = XMVectorAdd(camPos, velocity);


		if (!grounded) {
			velocity = XMVectorAdd(
				velocity,
				XMVectorSet(0, gravity * deltaTime, 0, 0)
			);
		}

		

		SetWindowPos(hwnd, nullptr, 0, 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

		context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		context->IASetInputLayout(inputLayout);

		context->VSSetShader(vertexShader, nullptr, 0);
		context->PSSetShader(pixelShader, nullptr, 0);

		context->RSSetViewports(1, &viewport);

		context->OMSetRenderTargets(1, &rtv, depthView);

		context->OMSetDepthStencilState(depthStencilState, 0);
		context->RSSetState(rasterState);

		float blendFactor[4] = { 0,0,0,0 };
		context->OMSetBlendState(nullptr, blendFactor, 0xffffffff);

		context->PSSetShaderResources(0, 1, &texSRV);
		context->PSSetSamplers(0, 1, &sampler);

		context->VSSetConstantBuffers(0, 1, &constantBuffer);
		context->PSSetConstantBuffers(0, 1, &constantBuffer);

		int pcx = world.ChunkCoordX(camPosF3.x);
		int pcy = world.ChunkCoordX(camPosF3.y);
		int pcz = world.ChunkCoordX(camPosF3.z);

		
		timeSinceFrame += deltaTime;

		if (timeSinceFrame > 1.f) {
			Chunk& pChunk = world.Chunks[world.Hash(pcx, pcy, pcz)];

			//world.TickChunk(pChunk, pcx, pcz);

			for (int cOffsetX = -1; cOffsetX <= 1; cOffsetX++) {
				for (int cOffsetZ = -1; cOffsetZ <= 1; cOffsetZ++) {
					//world.TickChunk(pChunk, pcx + cOffsetX, pcz + cOffsetZ);
				}
			}

			timeSinceFrame = 0.0f;
		}

		for (auto& [chunkKey, chunk] : world.Chunks) {
			int cx = 0;
			int cy = 0;
			int cz = 0;


			world.Unhash(chunkKey, cx, cy, cz);

			float dx = camPosF3.x - cx * 16;
			float dz = camPosF3.z - cz * 16;

			float dist = (dx * dx) + (dz * dz);

			float renderDist = 16.0f * 4.0f;

			

			if (dist > renderDist * renderDist) {
				if (chunk.vertexBuffer)
				{
					chunk.vertexBuffer->Release();
					chunk.vertexBuffer = nullptr;
				}

				chunk.dirty = true;

				chunk.vertices.clear();
				continue;
			}

			if (chunk.dirty) {
				world.BuildChunkMesh(chunk, cx, cz);
				chunk.dirty = false;

				if (chunk.vertexBuffer) {
					chunk.vertexBuffer->Release();
					chunk.vertexBuffer = nullptr;
				}

				if (!chunk.vertices.empty()) {
					D3D11_BUFFER_DESC bd = {};
					bd.Usage = D3D11_USAGE_DEFAULT;
					bd.ByteWidth = UINT(sizeof(Vertex) * chunk.vertices.size());
					bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

					D3D11_SUBRESOURCE_DATA data = {};
					data.pSysMem = chunk.vertices.data();

					device->CreateBuffer(&bd, &data, &chunk.vertexBuffer);
				}

				
					
			}

			UINT stride = sizeof(Vertex);
			UINT offset = 0;

			context->IASetVertexBuffers(
				0, 1, 
				&chunk.vertexBuffer, 
				&stride, 
				&offset
			);

			XMMATRIX worldMat = XMMatrixIdentity();

			u.mvp = XMMatrixTranspose(worldMat * view * proj);
			u.world = XMMatrixTranspose(worldMat);

			context->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
			memcpy(mapped.pData, &u, sizeof(u));
			context->Unmap(constantBuffer, 0);

			context->Draw((UINT)chunk.vertices.size(), 0);
		}

		

		context->OMSetBlendState(states->AlphaBlend(), nullptr, 0xFFFFFFFF);
		context->OMSetDepthStencilState(states->DepthNone(), 0);
		context->RSSetState(states->CullNone());


		spriteBatch->Begin(
			SpriteSortMode_Deferred,
			states->AlphaBlend(),
			states->PointClamp(),
			states->DepthNone(),
			states->CullNone()
		);

		spriteBatch->Draw(
			crosshairSRV,
			XMFLOAT2(WIDTH / 2.0f - 32, HEIGHT / 2.0f - 32) // crosshair is 32x32
		);

		int slotSize = 32;

		float scale = 2.f;

		
		const int margin = 5; // px
		for (size_t i = 0; i < slots; i++) {
			XMVECTORF32 color;

			if (i == selectedSlot) {
				color = Colors::Red;
			}
			else {
				color = Colors::White;
			}

			spriteBatch->Draw(
				slotSRV,
				XMFLOAT2(
					WIDTH / 2 -
					slots * scale * slotSize / 2 +
					i * slotSize * scale +
					margin * i -
					(margin * slots / 2.f),
					800),
				nullptr,
				color,
				0.0f, // rot
				XMFLOAT2(0, 0),
				XMFLOAT2(scale, scale) // scale
			);
		}		

		// texture atlas is 2048 x 2048 and each texture is 64x64
		const size_t atlasSizeX = 2048;
		const size_t atlasSizeY = 2048;

		const size_t texSize = 64;

		float itemScale = scale / 2.4f;
		for (size_t i = 0; i < slots; i++) {
			size_t itemID = hotbar[i] - 1;

			

			size_t left = (itemID % (atlasSizeX / texSize));
			size_t top = floor(itemID / (atlasSizeY / texSize));



			RECT rect = {
				texSize * left, // left 
				texSize * top, // top 
				texSize * left + texSize, // right
				texSize * top + texSize, // bottom
			};

			size_t autoMargin = (size_t)(slotSize - slotSize * itemScale);

			spriteBatch->Draw(
				itemsSRV,
				XMFLOAT2(
					WIDTH / 2 -
					slots * scale * slotSize / 2 +
					i * slotSize * scale +
					margin * i -
					(margin * slots / 2.f) + autoMargin,
					800 + autoMargin),
				&rect, // rect
				Colors::White,
				0.0f, // rot
				XMFLOAT2(0, 0),
				XMFLOAT2(itemScale, itemScale) // scale
			);
		}
		

		spriteBatch->End();
		
		lastTime = currentTime;

		swapChain->Present(1, 0);

		
	}

	rtv->Release();
	swapChain->Release();
	context->Release();
	device->Release();
	vertexShader->Release();
	psBlob->Release();
	pixelShader->Release();

	CoUninitialize();

	return 0;

}