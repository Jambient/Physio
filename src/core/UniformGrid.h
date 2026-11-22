#pragma once
#include <glm/vec3.hpp>
#include "Definitions.h"
#include <vector>

struct UniformGrid
{
	glm::vec3 minPosition;
	glm::vec3 worldSize;
	glm::ivec3 resolution;
	float cellSize;

	UniformGrid(const glm::vec3& minPos, const glm::vec3& maxPos, float newCellSize);
	void SetMinMax(const glm::vec3& minPos, const glm::vec3& maxPos);
	void SetCellSize(float newCellSize);

	glm::ivec3 WorldToCell(const glm::vec3& worldPosition);
	size_t CellToID(const glm::ivec3& cellPosition);
	glm::ivec3 IDToCell(size_t ID);
	bool InBounds(const glm::ivec3& cellPosition);

	glm::vec3 IndexToColor(size_t cellIndex);
};

