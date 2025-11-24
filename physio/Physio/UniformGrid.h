#pragma once
#include "Vec3.h"
#include "IVec3.h"
#include "Definitions.h"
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
	void SetMinMax(const Vec3& minPos, const Vec3& maxPos);
	void SetCellSize(float cellSize);

	IVec3 WorldToCell(const Vec3& worldPosition);
	size_t CellToID(const IVec3& cellPosition);
	IVec3 IDToCell(size_t ID);
	bool InBounds(const IVec3& cellPosition);

	Vec3 IndexToColor(size_t cellIndex);

	void Clear();
};

