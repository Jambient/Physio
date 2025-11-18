#include "UniformGrid.h"

#include "TrackerMacros.h"

Vec3 hsvToRgb(float h, float s, float v) {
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

UniformGrid::UniformGrid(const Vec3& minPos, const Vec3& maxPos, float cellSize)
{
	m_min = minPos;
	m_worldSize = maxPos - minPos;
	SetCellSize(cellSize);
}

void UniformGrid::SetMinMax(const Vec3& minPos, const Vec3& maxPos)
{
	m_min = minPos;
	m_worldSize = maxPos - minPos;
}

void UniformGrid::SetCellSize(float cellSize)
{
	m_resolution = IVec3(static_cast<int>(ceil(m_worldSize.x / cellSize)), static_cast<int>(ceil(m_worldSize.y / cellSize)), static_cast<int>(ceil(m_worldSize.z / cellSize)));
	m_cellSize = cellSize;
}

IVec3 UniformGrid::WorldToCell(const Vec3& worldPosition)
{
	Vec3 relative = (worldPosition - m_min) / m_cellSize;
	return IVec3(static_cast<int>(floor(relative.x)), static_cast<int>(floor(relative.y)), static_cast<int>(floor(relative.z)));
}

size_t UniformGrid::CellToID(const IVec3& cellPosition)
{
	return static_cast<size_t>(cellPosition.z) * m_resolution.x * m_resolution.y + cellPosition.y * m_resolution.x + cellPosition.x;
}

IVec3 UniformGrid::IDToCell(size_t ID)
{
	return IVec3(
		ID % (int)m_resolution.x,
		(int)(ID / m_resolution.x) % (int)m_resolution.y,
		ID / (m_resolution.x * m_resolution.y)
	);
}

bool UniformGrid::InBounds(const IVec3& cellPosition)
{
	return cellPosition.x >= 0 && cellPosition.x < m_resolution.x &&
		cellPosition.y >= 0 && cellPosition.y < m_resolution.y &&
		cellPosition.z >= 0 && cellPosition.z < m_resolution.z;
}

//Vec3 UniformGrid::IndexToColor(int cellIndex)
//{
//	Vec3 cell = IDToCell(cellIndex);
//
//	// Normalize coordinates to [0,1]
//	float nx = static_cast<float>(cell.x) / m_resolution.x;
//	float ny = static_cast<float>(cell.y) / m_resolution.y;
//	float nz = static_cast<float>(cell.z) / m_resolution.z;
//
//	// Combine coordinates to get a hue — this gives spatial variation
//	float hue = fmodf(nx * 0.45f + ny * 0.63f + nz * 0.85f, 1.0f);
//
//	return hsvToRgb(hue, 0.8f, 1.0f);
//}

Vec3 UniformGrid::IndexToColor(size_t cellIndex)
{
	IVec3 cell = IDToCell(cellIndex);
	uint32_t h = hash3D(cell.x, cell.y, cell.z);

	float hue = (h % 360) / 360.0f;
	return hsvToRgb(hue, 0.8f, 1.0f);
}

void UniformGrid::Clear()
{
	/*for (size_t index : activeCells)
	{
		bins[index].clear();
	}
	activeCells.clear();*/
}
