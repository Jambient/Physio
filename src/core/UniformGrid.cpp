#include "UniformGrid.h"
#include <algorithm>
#include <cmath>

#include "TrackerMacros.h"

glm::vec3 hsvToRgb(float h, float s, float v) {
	float c = v * s;
	float x = c * (1.0f - fabsf(fmodf(h * 6.0f, 2.0f) - 1.0f));
	float m = v - c;

	float r, g, b;
	if (h < 1.0f / 6.0f) { r = c; g = x; b = 0; }
	else if (h < 2.0f / 6.0f) { r = x; g = c; b = 0; }
	else if (h < 3.0f / 6.0f) { r = 0; g = c; b = x; }
	else if (h < 4.0f / 6.0f) { r = 0; g = x; b = c; }
	else if (h < 5.0f / 6.0f) { r = x; g = 0; b = c; }
	else { r = c; g = 0; b = x; }

	return { r + m, g + m, b + m };
}

static uint32_t hash3D(int x, int y, int z) {
	uint32_t h = x * 73856093u ^ y * 19349663u ^ z * 83492791u;
	return h;
}

UniformGrid::UniformGrid(const glm::vec3& minPos, const glm::vec3& maxPos, float newCellSize)
{
	minPosition = minPos;
	worldSize = maxPos - minPos;
	SetCellSize(newCellSize);
}

void UniformGrid::SetMinMax(const glm::vec3& minPos, const glm::vec3& maxPos)
{
	minPosition = minPos;
	worldSize = maxPos - minPos;
}

void UniformGrid::SetCellSize(float newCellSize)
{
	// at least one cell on each axis, even for an empty world
	resolution = glm::ivec3(
		std::max(1, static_cast<int>(ceil(worldSize.x / newCellSize))),
		std::max(1, static_cast<int>(ceil(worldSize.y / newCellSize))),
		std::max(1, static_cast<int>(ceil(worldSize.z / newCellSize)))
	);
	cellSize = newCellSize;
}

glm::ivec3 UniformGrid::WorldToCell(const glm::vec3& worldPosition)
{
	// clamped so positions outside the grid land in the nearest edge cell
	glm::vec3 relative = (worldPosition - minPosition) / cellSize;
	return glm::ivec3(
		std::clamp(static_cast<int>(floor(relative.x)), 0, resolution.x - 1),
		std::clamp(static_cast<int>(floor(relative.y)), 0, resolution.y - 1),
		std::clamp(static_cast<int>(floor(relative.z)), 0, resolution.z - 1)
	);
}

size_t UniformGrid::CellToID(const glm::ivec3& cellPosition)
{
	return static_cast<size_t>(cellPosition.z) * resolution.x * resolution.y + cellPosition.y * resolution.x + cellPosition.x;
}

glm::ivec3 UniformGrid::IDToCell(size_t ID)
{
	return glm::ivec3(
		static_cast<int>(ID % resolution.x),
		static_cast<int>(ID / resolution.x % resolution.y),
		static_cast<int>(ID / (resolution.x * resolution.y))
	);
}

bool UniformGrid::InBounds(const glm::ivec3& cellPosition)
{
	return cellPosition.x >= 0 && cellPosition.x < resolution.x &&
		cellPosition.y >= 0 && cellPosition.y < resolution.y &&
		cellPosition.z >= 0 && cellPosition.z < resolution.z;
}

glm::vec3 UniformGrid::IndexToColor(size_t cellIndex)
{
	glm::ivec3 cell = IDToCell(cellIndex);
	uint32_t h = hash3D(cell.x, cell.y, cell.z);

	float hue = (h % 360) / 360.0f;
	return hsvToRgb(hue, 0.8f, 1.0f);
}