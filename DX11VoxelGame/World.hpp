#pragma once

#include "iostream"
#include <unordered_map>
#include <fstream>

#include "globals.hpp"
#include "PlaceBuffer.hpp"

// directx 
#include <d3d11.h>
#include <DirectXMath.h>
#include <dxgi.h>

//perlin noise
#include "PerlinNoise.hpp"

#define Block uint16_t

#define MakeBlock(ID, metadata) ((metadata << 7) + ID)
#define GetID(block) (block & 0xF)
#define GetMetadata(block) (block & 0xF0)
#define M_GetState(metadata) (metadata & 0x7)
#define M_GetRotation(metadata) (metadata & 0xE0)

/*
Block (unsigned short / Block)
00000000 00000000
FEDCBA98 76543210
metadata blockID

Metadata:
[FE] = Rotation:
00 - north
01 - east
10 - south
11 - west

[A98] = State (0 low - 7 high)
i.e. water

*/


Vertex cubeFaces[6][4] =
{
	// front (-z)
	{
		{ {0,0,0}, {0,1} },
		{ {0,1,0}, {0,0} },
		{ {1,1,0}, {1,0} },
		{ {1,0,0}, {1,1} },
	},

	// back (+z)
	{
		{ {1,0,1}, {0,1} },
		{ {1,1,1}, {0,0} },
		{ {0,1,1}, {1,0} },
		{ {0,0,1}, {1,1} },
	},

	// left (-x)
	{
		{ {0,0,1}, {0,1} },
		{ {0,1,1}, {0,0} },
		{ {0,1,0}, {1,0} },
		{ {0,0,0}, {1,1} },
	},

	// right (+x)
	{
		{ {1,0,0}, {0,1} },
		{ {1,1,0}, {0,0} },
		{ {1,1,1}, {1,0} },
		{ {1,0,1}, {1,1} },
	},

	// top (+y)
	{
		{ {0,1,0}, {0,1} },
		{ {0,1,1}, {0,0} },
		{ {1,1,1}, {1,0} },
		{ {1,1,0}, {1,1} },
	},

	// bottom (-y)
	{
		{ {0,0,1}, {0,1} },
		{ {0,0,0}, {0,0} },
		{ {1,0,0}, {1,0} },
		{ {1,0,1}, {1,1} },
	},
};

UINT indices[] =
{
	0,1,2, 0,2,3,        // front
	4,5,6, 4,6,7,        // back
	8,9,10, 8,10,11,     // left
	12,13,14, 12,14,15,  // right
	16,17,18, 16,18,19,  // top
	20,21,22, 20,22,23   // bottom
};

void AddFace(std::vector<Vertex>& out, int face, float x, float y, float z, uint16_t blockID, uint8_t flags) {
	const Vertex* f = cubeFaces[face];



	Vertex tris[4];
	for (int i = 0; i < 4; i++) {
		Vertex v = f[i];

		v.Pos.x += x;
		v.Pos.y += y;
		v.Pos.z += z;

		v.ID = blockID;
		v.faceID = face;


		v.lighting = (float)(flags & 0x1);

		tris[i] = v;
	}



	out.push_back(tris[0]);
	out.push_back(tris[1]);
	out.push_back(tris[2]);

	out.push_back(tris[0]);
	out.push_back(tris[2]);
	out.push_back(tris[3]);

}

bool isTransparent(int blockID) {
	return blockID == 8 || blockID == 12 || blockID == 13 || blockID == 14;
}

struct ChunkHeader {
	int cx;
	int cy;
	int cz;
};

struct Chunk {
	uint16_t blocks[CHUNK_X][CHUNK_Y][CHUNK_Z] = {};

	std::vector<Vertex> vertices;

	ID3D11Buffer* vertexBuffer = nullptr;

	bool dirty = true;
	bool modified = false;
	bool loaded = false;
};

class World {
public:
	std::unordered_map<int64_t, Chunk> Chunks;

	static inline int64_t Hash(int x, int y, int z) {
		uint64_t ux = (uint64_t)(uint32_t)x & 0x1FFFFF;
		uint64_t uy = (uint64_t)(uint32_t)y & 0x1FFFFF;
		uint64_t uz = (uint64_t)(uint32_t)z & 0x1FFFFF;
		return (ux << 42) | (uy << 21) | uz;
	}

	static inline void Unhash(int64_t hash, int& x, int& y, int& z) {
		x = (hash >> 42) & 0x1FFFFF;
		y = (hash >> 21) & 0x1FFFFF;
		z = hash & 0x1FFFFF;

		if (x & (1 << 20)) x |= ~0x1FFFFF;
		if (y & (1 << 20)) y |= ~0x1FFFFF;
		if (z & (1 << 20)) z |= ~0x1FFFFF;
	}

	int ChunkCoordX(int v) {
		return floor((float)v / CHUNK_X);
	}

	int ChunkCoordY(int v) {
		return floor((float)v / CHUNK_Y);
	}

	int ChunkCoordZ(int v) {
		return floor((float)v / CHUNK_Z);
	}

	Chunk* GetChunk(int cx, int cy, int cz) {
		auto it = Chunks.find(Hash(cx, cy, cz));

		if (it != Chunks.end()) {
			return &it->second;
		}

		return nullptr;
	}

	bool inChunk(int64_t chunkHash, DirectX::XMFLOAT3 pos) {
		int x = 0;
		int y = 0;
		int z = 0;

		Unhash(chunkHash, x, y, z);
		// not finished
		return false;


	}

	void SaveChunk(std::ofstream& file, Chunk* chunk, int cx, int cy, int cz) {

		ChunkHeader header{ cx, cy, cz };
		file.write(
			reinterpret_cast<const char*>(&header),
			sizeof(header)
		);

		file.write(
			reinterpret_cast<const char*>(chunk->blocks),
			CHUNK_X * CHUNK_Y * CHUNK_Z
		);
	}

	void AddDoor(std::vector<Vertex>& out, float x, float y, float z, uint16_t id);

	void Load() {
		std::ifstream file("save.bin", std::ios::binary);

		while (file) {
			ChunkHeader header;

			file.read(reinterpret_cast<char*>(&header), sizeof(header));
			if (!file) break;

			int64_t key = Hash(header.cx, header.cy, header.cz);

			Chunk& chunk = Chunks[key];

			file.read(
				reinterpret_cast<char*>(chunk.blocks),
				CHUNK_X * CHUNK_Y * CHUNK_Z
			);

			chunk.dirty = true;
		}
	}

	void Save() {
		std::ofstream file("save.bin", std::ios::binary);

		for (auto& it : Chunks) {
			int cx, cy, cz;
			Unhash(it.first, cx, cy, cz);

			SaveChunk(file, &it.second, cx, cy, cz);
		}
	}

	template<typename T>
	void SetBlock(int wx, int wy, int wz, T id) {
		int cx = ChunkCoordX(wx);
		int cy = ChunkCoordY(wy);
		int cz = ChunkCoordZ(wz);

		int lx = wx - cx * CHUNK_X;
		int ly = wy - cy * CHUNK_Y;
		int lz = wz - cz * CHUNK_Z;

		int64_t key = Hash(cx, cy, cz);

		Chunk& chunk = Chunks[key];

		chunk.blocks[lx][ly][lz] = id;
		chunk.dirty = true;
	}

	void PlaceTree(int wx, int wy, int wz) {
		float random = (rand() % 100) / 100.f;
		int treeHeight = (int)std::round(random * 2) + 4;

		for (int y = 0; y < treeHeight; y++) {
			SetBlock(wx, wy + y, wz, 7);
		}

		for (int x = -2; x <= 2; x++)
			for (int y = 0; y < 5; y++)
				for (int z = -2; z <= 2; z++) {
					// remove corners
					if (abs(x + z) == 4 || abs(x - z) == 4) {
						continue;
					}

					// second to top layer
					if (y >= 3 && (abs(x) > 1 || abs(z) > 1)) {
						continue;
					}
					// top layer
					if (y == 4 && (abs(x + z) == 2 || abs(x - z) == 2)) {
						continue;
					}

					//put log in the middle instead
					if (y <= 1 && x == 0 && z == 0) {
						SetBlock(wx + x, wy + treeHeight + y, wz + z, 7);
						continue;
					}

					SetBlock(wx + x, wy + treeHeight + y, wz + z, 8);
				}
	}

	inline int GetHeight(double base, double detail, double mountain) {
		return max((int)(base * 80.0 + detail * 20), (int)(mountain * 100));
	}

	World() {
		const siv::PerlinNoise::seed_type seed = 12371232u;

		const siv::PerlinNoise perlin{ seed };

		for (int cx = -64 / CHUNK_X; cx < 64 / CHUNK_X; cx++) {
			for (int cz = -64 / CHUNK_X; cz < 64 / CHUNK_Z; cz++) {
				int64_t key = Hash(cx, 0, cz);
				Chunk& chunk = Chunks[key];

				for (int lx = 0; lx < CHUNK_X; lx++)
					for (int lz = 0; lz < CHUNK_Z; lz++) {
						int x = cx * CHUNK_X + lx;
						int z = cz * CHUNK_Z + lz;

						const double base = perlin.octave2D_01(x * 0.001, z * 0.001, 2);
						const double detail = perlin.octave2D_01(x * 0.01, z * 0.01, 4);
						const double mountain = perlin.octave2D_01(x * 0.01, z * 0.01, 6);

						int height = GetHeight(base, detail, mountain);

						for (int ly = 0; ly < CHUNK_Y; ly++) {
							uint16_t id = 3;

							if (ly < height) {
								if (ly > height - 5) {
									id = 3;
								}
								else {
									id = 4;
								}

								const double coal = perlin.octave3D_01(x * 0.15, ly * 0.15, z * 0.15, 4);
								const double gold = perlin.octave3D_01(x * 0.4, ly * 0.4, z * 0.4, 4);
								const double diamond = perlin.octave3D_01(x * 0.25, ly * 0.25, z * 0.25, 4);

								if (coal > .82) {
									id = 15;
								}

								if (gold > .9 && ly < 40) {
									id = 5;
								}

								if (diamond > .95 && ly < 18) {
									id = 6;
								}


							}
							else if (ly <= height && ly > height - 1) {
								id = 1;
							}
							else if (ly < height) {
								id = 3;
							}
							else {
								id = 0;
							}

							chunk.blocks[lx][ly][lz] = id;
						}
					}

				for (int lx = 0; lx < CHUNK_X; lx++)
					for (int lz = 0; lz < CHUNK_Z; lz++) {
						int x = cx * CHUNK_X + lx;
						int z = cz * CHUNK_Z + lz;

						const double n = perlin.octave2D_01(x * 0.05, z * 0.05, 1);

						const double base = perlin.octave2D_01(x * 0.001, z * 0.001, 4);
						const double detail = perlin.octave2D_01(x * 0.01, z * 0.01, 4);
						const double mountain = perlin.octave2D_01(x * 0.01, z * 0.01, 6);

						int height = GetHeight(base, detail, mountain);

						if (n > 0.65 && x % 8 == 0 && z % 8 == 0) {
							if ((int)*GetBlock(x, height, z) == 1) {
								PlaceTree(x, height + 1, z);
							}
						}
					}




				chunk.dirty = true;

			}
		}

		Load();
	}

	~World() {

	}

	uint16_t* GetBlock(int x, int y, int z) {
		int cx = ChunkCoordX(x);
		int cy = ChunkCoordY(y);
		int cz = ChunkCoordZ(z);

		Chunk* chunk = GetChunk(cx, cy, cz);

		if (!chunk)
			return nullptr;

		int lx = x - cx * CHUNK_X;
		int ly = y - cy * CHUNK_Y;
		int lz = z - cz * CHUNK_Z;

		return &chunk->blocks[lx][ly][lz];
	}



	void TickChunk(Chunk& chunk, int cx, int cz) {

		int worldX = cx * CHUNK_X;
		int worldZ = cz * CHUNK_Z;

		//std::cout << std::format("Chunk Tick x:{} z: {}\n", cx, cz);

		PlaceBuffer pb(*this);

		for (int lx = 0; lx < CHUNK_X; lx++)
			for (int ly = 0; ly < CHUNK_Y; ly++)
				for (int lz = 0; lz < CHUNK_Z; lz++) {
					int x = worldX + lx;
					int z = worldZ + lz;

					uint16_t block = *GetBlock(x, ly, z);

					if (block == 10) {
						std::cout << "block 10" << std::endl;

						for (int offsetX = -1; offsetX <= 1; offsetX++)
							for (int offsetZ = -1; offsetZ <= 1; offsetZ++) {
								uint16_t* offsetBlockPtr = GetBlock(x + offsetX, ly, z + offsetZ);

								if (offsetBlockPtr == nullptr) continue;
								uint16_t offsetBlock = *offsetBlockPtr;



								if (offsetBlock == 0) {
									//pb.SetBufferBlock(x + offsetX, ly, z + offsetZ, 10);

								}

							}

					}
				}

		std::vector<BufferBlock> buffer(pb.BufferSize() / sizeof(BufferBlock));
		std::cout << buffer.size() << std::endl;
		pb.LoadBufferBlocks(buffer.data());

		for (const auto& block : buffer) {
			std::cout << std::format("x: {} y: {} z: {} w: {}\n", block.x, block.y, block.z, (int)block.id);
			SetBlock(block.x, block.y, block.z, block.id);
		}
	}

	void BuildChunkMesh(Chunk& chunk, int cx, int cz) {
		chunk.vertices.clear();

		int worldX = cx * CHUNK_X;
		int worldZ = cz * CHUNK_Z;

		for (int lx = 0; lx < CHUNK_X; lx++) {
			for (int lz = 0; lz < CHUNK_Z; lz++) {
				uint8_t obstruction = 0x0;

				for (int ly = CHUNK_Y - 1; ly >= 0; ly--) {
					int x = worldX + lx;
					int z = worldZ + lz;

					uint16_t block = chunk.blocks[lx][ly][lz];

					if (!block || block == 0)
						continue;

					if (block == 13 || block == 14)
					{
						AddDoor(chunk.vertices, (float)x, (float)ly, (float)z, block);
						continue;
					}

					uint16_t* nx = GetBlock(x + 1, ly, z);
					uint16_t* px = GetBlock(x - 1, ly, z);
					uint16_t* ny = GetBlock(x, ly - 1, z);
					uint16_t* py = GetBlock(x, ly + 1, z);
					uint16_t* nz = GetBlock(x, ly, z - 1);
					uint16_t* pz = GetBlock(x, ly, z + 1);

					uint8_t flags = 0x0;



					if (!nz || *nz == 0 || isTransparent(*nz))
						AddFace(chunk.vertices, 0, (float)x, (float)ly, (float)z, block, flags); // front

					if (!pz || *pz == 0 || isTransparent(*pz))
						AddFace(chunk.vertices, 1, (float)x, (float)ly, (float)z, block, flags); // back

					if (!px || *px == 0 || isTransparent(*px))
						AddFace(chunk.vertices, 2, (float)x, (float)ly, (float)z, block, flags); // left

					if (!nx || *nx == 0 || isTransparent(*nx))
						AddFace(chunk.vertices, 3, (float)x, (float)ly, (float)z, block, flags); // right

					if (!py || *py == 0 || isTransparent(*py))
						AddFace(chunk.vertices, 4, (float)x, (float)ly, (float)z, block, flags | obstruction); // top

					if (!ny || *ny == 0 || isTransparent(*ny))
						AddFace(chunk.vertices, 5, (float)x, (float)ly, (float)z, block, flags); // bottom


					obstruction = 0x1;
				}
			}
		}
	}


	RaycastInfo WorldRay(Ray ray, float dist) {
		float ox = ray.Origin.x;
		float oy = ray.Origin.y;
		float oz = ray.Origin.z;

		float dx = ray.Direction.x;
		float dy = ray.Direction.y;
		float dz = ray.Direction.z;

		int x = (int)floor(ox);
		int y = (int)floor(oy);
		int z = (int)floor(oz);

		int stepX = (dx > 0) ? 1 : -1;
		int stepY = (dy > 0) ? 1 : -1;
		int stepZ = (dz > 0) ? 1 : -1;

		float deltaX = (dx == 0) ? FLT_MAX : fabsf(1.0f / dx);
		float deltaY = (dy == 0) ? FLT_MAX : fabsf(1.0f / dy);
		float deltaZ = (dz == 0) ? FLT_MAX : fabsf(1.0f / dz);

		float nextX = x + (stepX > 0 ? 1.0f : 0.0f);
		float nextY = y + (stepY > 0 ? 1.0f : 0.0f);
		float nextZ = z + (stepZ > 0 ? 1.0f : 0.0f);


		float tMaxX;
		float tMaxY;
		float tMaxZ;

		float voxelX = floor(ox);
		float voxelY = floor(oy);
		float voxelZ = floor(oz);

		float fracX = ox - voxelX;
		float fracY = oy - voxelY;
		float fracZ = oz - voxelZ;

		float t = 0.0f;

		if (dx > 0)
			tMaxX = (1.0f - fracX) / dx;
		else
			tMaxX = fracX / -dx;

		if (dy > 0)
			tMaxY = (1.0f - fracY) / dy;
		else
			tMaxY = fracY / -dy;

		if (dz > 0)
			tMaxZ = (1.0f - fracZ) / dz;
		else
			tMaxZ = fracZ / -dz;

		int it = 0;

		uint16_t* result = GetBlock(x, y, z);
		DirectX::XMFLOAT3 hitNormal = { 0.0f, 0.0f, 0.0f };
		RaycastInfo rayInfo = {};

		for (int i = 0; i < 500; i++) {
			DirectX::XMFLOAT3 rayHead = { (float)ox, (float)oy, (float)oz };

			uint16_t* b = GetBlock(x, y, z);

			if (b != nullptr && (int)*b != 0) {
				result = b;
				break;
			}



			if (tMaxX < tMaxY) {
				if (tMaxX < tMaxZ) {
					x += stepX;
					tMaxX += deltaX;

					hitNormal = { (float)-stepX, 0, 0 };
				}
				else {
					z += stepZ;
					tMaxZ += deltaZ;

					hitNormal = { 0, 0, (float)-stepZ };
				}
			}
			else {
				if (tMaxY < tMaxZ) {
					y += stepY;
					tMaxY += deltaY;

					hitNormal = { 0, (float)-stepY, 0 };
				}
				else {
					z += stepZ;
					tMaxZ += deltaZ;

					hitNormal = { 0, 0, (float)-stepZ };
				}
			}


		}

		if (result != nullptr && *result == 0) {
			result = nullptr;
		}

		rayInfo.block = result;
		rayInfo.normal = hitNormal;
		rayInfo.position = DirectX::XMFLOAT3(x, y, z);



		return rayInfo;

	}
};

inline DirectX::XMFLOAT3 RotateY(const DirectX::XMFLOAT3& p)
{
	return {
		p.z,
		p.y,
		-p.x
	};
}

inline void World::AddDoor(std::vector<Vertex>& out, float x, float y, float z, uint16_t id) {
	float th = 0.25f;

	auto R = [&](float px, float py, float pz, float u, float v, float faceID) {
		DirectX::XMFLOAT3 p = { px, py, pz };

		return Vertex{
			{ x + p.x, y + p.y, z + p.z },
			{ u, v },
			(float)(int)id,
			faceID
		};
		};

	Vertex f[4] = {
		R(0,0,0, 0, 1, 2),
		R(0,1,0, 0, 0, 2),
		R(1,1,0, 1, 0, 2),
		R(1,0,0, 1, 1, 2),
	};

	Vertex bk[4] = {
		R(0,0,th, 0, 1, 3),
		R(0,1,th, 0, 0, 3),
		R(1,1,th, 1, 0, 3),
		R(1,0,th, 1, 1, 3),
	};

	Vertex l[4] = {
		R(1,0,0, 0, 1, 0),
		R(1,1,0, 0, 0, 0),
		R(1,1,th, th, 0, 0),
		R(1,0,th, th, 1, 0),
	};

	Vertex r[4] = {
		R(0,0,0, 0, 1, 1),
		R(0,1,0, 0, 0, 1),
		R(0,1,th, th, 0, 1),
		R(0,0,th, th, 1, 1),
	};

	Vertex t[4] = {
		R(0,1,0, 0, th, 4),
		R(0,1,th, 0, 0, 4),
		R(1,1,th, 1, 0, 4),
		R(1,1,0, 1, th, 4),
	};

	Vertex b[4] = {
		R(0,0,0, 0, th, 5),
		R(0,0,th, 0, 0, 5),
		R(1,0,th, 1, 0, 5),
		R(1,0,0, 1, th, 5),
	};

	auto pushQuad = [&](Vertex* v, bool inverted) {
		int i = (inverted ? 3 : 0);

		out.push_back(v[abs(i - 0)]);
		out.push_back(v[abs(i - 1)]);
		out.push_back(v[abs(i - 2)]);

		out.push_back(v[abs(i - 0)]);
		out.push_back(v[abs(i - 2)]);
		out.push_back(v[abs(i - 3)]);
		};

	pushQuad(f, false);
	pushQuad(bk, true);
	pushQuad(t, false);
	pushQuad(b, true);
	pushQuad(l, false);
	pushQuad(r, true);
}