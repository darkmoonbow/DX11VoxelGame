#pragma once

#include <stdlib.h>


// directx 
#include <d3d11.h>
#include <DirectXMath.h>
#include <dxgi.h>
#include <d3dcompiler.h>

#include "globals.hpp"

using namespace DirectX;

class World;

class PlaceBuffer {
public:
	PlaceBuffer(World& _world) : world(_world), index(0), capacity(CHUNK_X* CHUNK_Y* CHUNK_Z), buffer((BufferBlock*)malloc(sizeof(BufferBlock) * capacity)) {}

	~PlaceBuffer() {
		free(buffer);
	}

	void SetBufferBlock(int x, int y, int z, uint16_t id) {
		if (index >= capacity)
			return;

		buffer[index++] = { x, y, z, id };
		
	}

	const void LoadBufferBlocks(_Out_ BufferBlock* newBuffer) {
		memcpy(newBuffer, buffer, sizeof(BufferBlock) * index);
	}

	const size_t BufferSize() {
		return index * sizeof(BufferBlock);
	}

private:
	World& world;
	BufferBlock* buffer;
	size_t index = 0;
	size_t capacity = 0;
};