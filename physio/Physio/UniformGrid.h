#pragma once
#include "Vec3.h"
#include "globals.h"
#include <vector>

struct UniformGrid
{
	Vec3 m_min;
	Vec3 m_worldSize;
	Vec3 m_resolution;
	float m_cellSize;
	std::vector<std::vector<Entity>> bins;
	std::vector<size_t> activeCells;

	UniformGrid(const Vec3& minPos, const Vec3& maxPos, float cellSize);

	Vec3 WorldToCell(const Vec3& worldPosition);
	size_t CellToID(const Vec3& cellPosition);
	Vec3 IDToCell(size_t ID);
	bool InBounds(const Vec3& cellPosition);

	void Clear();
};

