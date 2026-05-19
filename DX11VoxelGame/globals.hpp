#pragma once

//directx
#include <d3d11.h>
#include <DirectXMath.h>
#include <dxgi.h>

#define playerHeight 1.7f
#define CHUNK_X 16
#define CHUNK_Y 128
#define CHUNK_Z 16

extern bool saveFlag;
extern bool leftMouseDown;
extern size_t selectedSlot;

struct RaycastInfo {
	uint16_t* block;
	DirectX::XMFLOAT3 normal;
	DirectX::XMFLOAT3 position;

};

struct Ray {
	DirectX::XMFLOAT3 Origin;
	DirectX::XMFLOAT3 Direction;
};

struct Vertex {
	DirectX::XMFLOAT3 Pos;
	DirectX::XMFLOAT2 UV;
	float ID;
	float faceID;
	float lighting;
};


struct BufferBlock {
	int x, y, z;
	uint16_t id;
};

enum class MouseAction {
	None,
	Left,
	Right,
	ScrollUp,
	ScrollDown
};

extern MouseAction mouseAction;