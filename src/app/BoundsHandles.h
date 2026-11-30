#pragma once
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

// handles used to resize the box the spheres are inside
class BoundsHandles
{
public:
	static constexpr float kMaxBoundsExtent = 100.0f;
	static constexpr float kMinBoundsSize = 5.0f;

	void Draw(const glm::mat4& viewProjection, glm::vec3& boundsMin, glm::vec3& boundsMax, bool mouseLook);
	void Release() { m_draggedWall = -1; }

private:
	struct WallHandle
	{
		glm::vec3 position;
		float* value;
		int axis;
		float minValue;
		float maxValue;
	};

	static void BuildWallHandles(WallHandle handles[4], glm::vec3& boundsMin, glm::vec3& boundsMax);

	// world position to screen pixels
	static bool ProjectToScreen(const glm::mat4& viewProjection, const glm::vec3& point, const glm::vec2& screenSize, glm::vec2& screen);

	// casts a ray through the mouses screen position
	static bool MouseRayHitsFloor(const glm::mat4& viewProjection, const glm::vec2& mouse, const glm::vec2& screenSize, glm::vec3& hit);

	int m_draggedWall = -1;
	float m_dragOffset = 0.0f;
};
