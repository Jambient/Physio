#pragma once
#include "Vec3.h"
#include "IVec3.h"
#include "Definitions.h"
#include <vector>

struct UniformGrid
{
	Vec3 minPosition;
	Vec3 worldSize;
	IVec3 resolution;
	float cellSize;

	UniformGrid(const Vec3& minPos, const Vec3& maxPos, float newCellSize);
	void SetMinMax(const Vec3& minPos, const Vec3& maxPos);
	void SetCellSize(float newCellSize);

	IVec3 WorldToCell(const Vec3& worldPosition);
	size_t CellToID(const IVec3& cellPosition);
	IVec3 IDToCell(size_t ID);
	bool InBounds(const IVec3& cellPosition);

	Vec3 IndexToColor(size_t cellIndex);
};

