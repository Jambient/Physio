#pragma once
#include "Vec3.h"
#include "IVec3.h"
#include "globals.h"
#include <vector>

struct UniformGrid
{
	Vec3 m_min;
	Vec3 m_worldSize;
	IVec3 m_resolution;
	float m_cellSize;
	/*std::vector<std::vector<Entity>> bins;
	std::vector<size_t> activeCells;*/

	UniformGrid(const Vec3& minPos, const Vec3& maxPos, float cellSize);
	void SetCellSize(float cellSize);

	IVec3 WorldToCell(const Vec3& worldPosition);
	size_t CellToID(const IVec3& cellPosition);
	Vec3 IDToCell(size_t ID);
	bool InBounds(const IVec3& cellPosition);

	inline Vec3 IndexToColor(size_t id)
	{
		// Hash the id (Thomas Wang 64-bit mix)
		uint64_t x = id;
		x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
		x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
		x = x ^ (x >> 31);

		// Extract 3 bytes and normalize to [0,1]
		float r = ((x >> 0) & 0xFF) / 255.0f;
		float g = ((x >> 8) & 0xFF) / 255.0f;
		float b = ((x >> 16) & 0xFF) / 255.0f;

		return Vec3(r, g, b);
	}

	void Clear();
};

