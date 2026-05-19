#pragma once

//directx
#include <d3d11.h>
#include <DirectXMath.h>
#include <dxgi.h>

#include "World.hpp"
#include "globals.hpp"

using namespace DirectX;

struct AABB {
	XMFLOAT3 min;
	XMFLOAT3 max;
};

bool IsColliding(_In_ World& world, AABB box) {
	for(int x = floor(box.min.x); x <= floor(box.max.x); x++)
	for (int y = floor(box.min.y); y <= floor(box.max.y); y++)
	for (int z = floor(box.min.z); z <= floor(box.max.z); z++) {
		uint16_t* block = world.GetBlock(x, y, z);

		if (block && (int)*block != 0)
			return true;
	}

	return false;
}


#define COLLISION_ABOVE 0x80
#define COLLISION_BELOW 0x40
#define COLLISION 0x1
#define COLLISION_NONE 0x0
/*
uint8_t IsColliding(_In_ World& world, AABB box) {
	for (int x = floor(box.min.x); x <= floor(box.max.x); x++)
		for (int y = floor(box.min.y); y <= floor(box.max.y); y++)
			for (int z = floor(box.min.z); z <= floor(box.max.z); z++) {
				uint8_t* block = world.GetBlock(x, y, z);

				uint8_t collision = COLLISION_NONE;

				if (y > box.min.y) {
					collision = COLLISION_ABOVE;
				}
				else {
					collision = COLLISION_BELOW;
				}

				if (block && (int)*block != 0)
					return COLLISION | collision;
			}

	return COLLISION_NONE;
}
*/
bool IsInBlock(XMFLOAT3 pos, XMFLOAT3 blockPos, bool debug) {
	int x = pos.x;
	int y = pos.y;
	int z = pos.z;

	if (z <= 0) {
		blockPos.z++;
	}

	if (x <= 0) {
		blockPos.x++;
	}


	AABB blockBox = {};
	blockBox.min.x = blockPos.x - 0.5f;
	blockBox.max.x = blockPos.x + 0.5f;

	blockBox.min.y = blockPos.y;
	blockBox.max.y = blockPos.y + 1.f;

	blockBox.min.z = blockPos.z - 0.5f;
	blockBox.max.z = blockPos.z + 0.5f;

	
	bool isInX = (x < 0) ? (x >= blockBox.min.x && x <= blockBox.max.x) : (x >= blockBox.min.x && x <= blockBox.max.x);



	bool isInY = y >= blockBox.min.y && y <= blockBox.max.y;
	bool isInZ = (z < 0) ? (z >= blockBox.min.z && z <= blockBox.max.z) : (z >= blockBox.min.z && z <= blockBox.max.z);

	

	if (debug) {
		std::cout << "Player: x: " << x << ", y: " << y << ", z: " << z << std::endl;
		std::cout << "Block: x: " << blockPos.x << "y: " << blockPos.y << ", z: " << blockPos.z << std::endl;

		std::cout << "Blockbox: x: " << blockBox.min.x << "x: " << blockBox.max.x << "y: " << blockBox.min.y << "y: " << blockBox.max.z << ", z: " << blockBox.min.z << "y: " << blockBox.max.z << std::endl;

		std::cout << isInX << isInY << isInZ << std::endl;
	}

	return isInX && isInY && isInZ;
}