#include "UniformGrid.h"

UniformGrid::UniformGrid(const Vec3& minPos, const Vec3& maxPos, float cellSize)
{
	m_min = minPos;
	m_worldSize = maxPos - minPos;
	m_resolution = Vec3(ceil(m_worldSize.x / cellSize), ceil(m_worldSize.y / cellSize), ceil(m_worldSize.z / cellSize));
	m_cellSize = cellSize;

	bins.resize(m_resolution.x * m_resolution.y * m_resolution.z);
	activeCells.reserve(m_resolution.x * m_resolution.y * m_resolution.z);
}

Vec3 UniformGrid::WorldToCell(const Vec3& worldPosition)
{
	Vec3 relative = (worldPosition - m_min) / m_cellSize;
	return Vec3(floor(relative.x), floor(relative.y), floor(relative.z));
}

size_t UniformGrid::CellToID(const Vec3& cellPosition)
{
	return cellPosition.z * m_resolution.x * m_resolution.y + cellPosition.y * m_resolution.x + cellPosition.x;
}

Vec3 UniformGrid::IDToCell(size_t ID)
{
	return Vec3(
		ID % (int)m_resolution.x,
		(int)(ID / m_resolution.x) % (int)m_resolution.y,
		ID / (m_resolution.x * m_resolution.y)
	);
}

bool UniformGrid::InBounds(const Vec3& cellPosition)
{
	return cellPosition.x >= 0 && cellPosition.x < m_resolution.x &&
		cellPosition.y >= 0 && cellPosition.y < m_resolution.y &&
		cellPosition.z >= 0 && cellPosition.z < m_resolution.z;
}

void UniformGrid::Clear()
{
	for (auto& bin : bins)
	{
		bin.clear();
	}
	activeCells.clear();
}
