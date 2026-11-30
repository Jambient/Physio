#include <algorithm>
#include <cmath>
#include <glm/ext/matrix_projection.hpp>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include "BoundsHandles.h"
#include "imgui.h"

namespace
{
	constexpr float kHandleRadius = 7.0f;
	constexpr float kHandleGrabRadius = kHandleRadius * 2.0f;
	constexpr ImU32 kOutlineColour = IM_COL32(255, 255, 255, 140);
	constexpr ImU32 kHandleColour = IM_COL32(230, 230, 230, 255);
	constexpr ImU32 kHighlightColour = IM_COL32(255, 170, 40, 255);
	constexpr ImU32 kHandleBorderColour = IM_COL32(30, 30, 30, 255);
}

void BoundsHandles::BuildWallHandles(WallHandle handles[4], glm::vec3& boundsMin, glm::vec3& boundsMax)
{
	const float centreX = (boundsMin.x + boundsMax.x) * 0.5f;
	const float centreZ = (boundsMin.z + boundsMax.z) * 0.5f;

	handles[0] = { glm::vec3(centreX, 0.0f, boundsMin.z), &boundsMin.z, 2, -kMaxBoundsExtent, boundsMax.z - kMinBoundsSize };
	handles[1] = { glm::vec3(boundsMax.x, 0.0f, centreZ), &boundsMax.x, 0, boundsMin.x + kMinBoundsSize, kMaxBoundsExtent };
	handles[2] = { glm::vec3(centreX, 0.0f, boundsMax.z), &boundsMax.z, 2, boundsMin.z + kMinBoundsSize, kMaxBoundsExtent };
	handles[3] = { glm::vec3(boundsMin.x, 0.0f, centreZ), &boundsMin.x, 0, -kMaxBoundsExtent, boundsMax.x - kMinBoundsSize };
}

bool BoundsHandles::ProjectToScreen(const glm::mat4& viewProjection, const glm::vec3& point, const glm::vec2& screenSize, glm::vec2& screen)
{
	const glm::vec4 clip = viewProjection * glm::vec4(point, 1.0f);
	if (clip.w < 0.1f) return false; // return false if the point is behind the camera

	const glm::vec2 ndc = glm::vec2(clip) / clip.w;
	screen = glm::vec2((ndc.x * 0.5f + 0.5f) * screenSize.x, (0.5f - ndc.y * 0.5f) * screenSize.y);
	return true;
}

bool BoundsHandles::MouseRayHitsFloor(const glm::mat4& viewProjection, const glm::vec2& mouse, const glm::vec2& screenSize, glm::vec3& hit)
{
	const glm::vec4 viewport(0.0f, 0.0f, screenSize.x, screenSize.y);
	const glm::vec2 window(mouse.x, screenSize.y - mouse.y);

	const glm::vec3 origin = glm::unProject(glm::vec3(window, 0.0f), glm::mat4(1.0f), viewProjection, viewport);
	const glm::vec3 farPoint = glm::unProject(glm::vec3(window, 1.0f), glm::mat4(1.0f), viewProjection, viewport);
	const glm::vec3 direction = farPoint - origin;

	// test intersection for floor plane
	if (std::abs(direction.y) < 1e-6f) return false;
	const float t = -origin.y / direction.y;
	if (t < 0.0f) return false;

	hit = origin + direction * t;
	return true;
}

void BoundsHandles::Draw(const glm::mat4& viewProjection, glm::vec3& boundsMin, glm::vec3& boundsMax, bool mouseLook)
{
	ImGuiIO& io = ImGui::GetIO();
	const glm::vec2 screenSize(io.DisplaySize.x, io.DisplaySize.y);
	if (screenSize.x <= 0.0f || screenSize.y <= 0.0f) return;

	const glm::vec2 mouse(io.MousePos.x, io.MousePos.y);

	WallHandle handles[4];
	BuildWallHandles(handles, boundsMin, boundsMax);

	// find the closest handle under the mouse
	int hovered = -1;
	if (m_draggedWall < 0 && !mouseLook && !io.WantCaptureMouse)
	{
		float closest = kHandleGrabRadius;
		for (int i = 0; i < 4; i++)
		{
			glm::vec2 screen;
			if (!ProjectToScreen(viewProjection, handles[i].position, screenSize, screen)) continue;

			const float distance = glm::distance(screen, mouse);
			if (distance < closest)
			{
				closest = distance;
				hovered = i;
			}
		}
	}

	// successful grab
	glm::vec3 hit;
	if (hovered >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && MouseRayHitsFloor(viewProjection, mouse, screenSize, hit))
	{
		m_draggedWall = hovered;
		m_dragOffset = *handles[hovered].value - hit[handles[hovered].axis];
	}

	// while dragging update handle value
	if (m_draggedWall >= 0)
	{
		if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
		{
			m_draggedWall = -1;
		}
		else if (MouseRayHitsFloor(viewProjection, mouse, screenSize, hit))
		{
			// each wall only moves along its own axis
			const WallHandle& handle = handles[m_draggedWall];
			*handle.value = std::clamp(hit[handle.axis] + m_dragOffset, handle.minValue, handle.maxValue);
		}
	}

	const int active = m_draggedWall >= 0 ? m_draggedWall : hovered;
	if (active >= 0)
	{
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
	}

	// rebuild for up to date drag positions
	BuildWallHandles(handles, boundsMin, boundsMax);

	// calculate each corner position
	const glm::vec3 corners[4] =
	{
		glm::vec3(boundsMin.x, 0.0f, boundsMin.z),
		glm::vec3(boundsMax.x, 0.0f, boundsMin.z),
		glm::vec3(boundsMax.x, 0.0f, boundsMax.z),
		glm::vec3(boundsMin.x, 0.0f, boundsMax.z)
	};

	// draw the handles behind the other imgui ui
	ImDrawList* drawList = ImGui::GetBackgroundDrawList();

	for (int i = 0; i < 4; i++)
	{
		glm::vec2 start, end;
		if (!ProjectToScreen(viewProjection, corners[i], screenSize, start)) continue;
		if (!ProjectToScreen(viewProjection, corners[(i + 1) % 4], screenSize, end)) continue;

		const bool highlighted = i == active;
		drawList->AddLine(ImVec2(start.x, start.y), ImVec2(end.x, end.y), highlighted ? kHighlightColour : kOutlineColour, highlighted ? 3.0f : 1.5f);
	}

	for (int i = 0; i < 4; i++)
	{
		glm::vec2 screen;
		if (!ProjectToScreen(viewProjection, handles[i].position, screenSize, screen)) continue;

		const bool highlighted = i == active;
		const float radius = highlighted ? kHandleRadius + 2.0f : kHandleRadius;
		drawList->AddCircleFilled(ImVec2(screen.x, screen.y), radius, highlighted ? kHighlightColour : kHandleColour);
		drawList->AddCircle(ImVec2(screen.x, screen.y), radius, kHandleBorderColour, 0, 2.0f);
	}
}
