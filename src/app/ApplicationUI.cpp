#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include "Application.h"
#include "Definitions.h"
#include "World.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "Profiler.h"
#include "MemoryTracker.h"

#include "TrackerMacros.h"

// this file is just for ui implementation for the applicaiton

namespace
{
	// time controls
	constexpr float kTimeScales[] = { 0.1f, 0.25f, 0.5f, 1.0f, 2.0f };
	constexpr const char* kTimeScaleNames[] = { "0.1x", "0.25x", "0.5x", "1x", "2x" };
	constexpr float kTimeScaleIncrement = 0.05f;
	constexpr float kMinTimeScale = 0.05f;
	constexpr float kMaxTimeScale = 2.0f;

	// default ui layout
	constexpr float kUiMargin = 10.0f;
	constexpr float kControlsWidth = 420.0f;
	constexpr float kStatsWidth = 480.0f;
	constexpr float kMemoryTrackerHeight = 300.0f;
	constexpr float kPushButtonWidth = 80.0f;
	constexpr float kPushSpeed = 10.0f;
	constexpr ImVec4 kPausedColour = ImVec4(1.0f, 0.67f, 0.16f, 1.0f);

	void SetDefaultWindow(float x, float y, float width, float height)
	{
		ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize(ImVec2(width, height), height == 0.0f ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
	}

	void PushSpheres(World& world, const glm::vec3& velocityChange)
	{
		for (glm::vec3& velocity : world.velocities)
		{
			velocity += velocityChange;
		}
	}

	// slider for width and depth sliders that control the bounds
	void BoundsSizeSlider(const char* label, float& boundsMin, float& boundsMax)
	{
		float size = boundsMax - boundsMin;
		if (ImGui::SliderFloat(label, &size, BoundsHandles::kMinBoundsSize, BoundsHandles::kMaxBoundsExtent * 2.0f, "%.1f"))
		{
			const float centre = (boundsMin + boundsMax) * 0.5f;
			boundsMin = std::max(centre - size * 0.5f, -BoundsHandles::kMaxBoundsExtent);
			boundsMax = std::min(centre + size * 0.5f, BoundsHandles::kMaxBoundsExtent);
		}
	}
}

void Application::DrawControlsWindow()
{
	SetDefaultWindow(kUiMargin, kUiMargin, kControlsWidth, 0.0f);
	ImGui::Begin("Controls");

	if (ImGui::CollapsingHeader("Simulation", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::Button(m_paused ? "Resume###Pause" : "Pause###Pause", ImVec2(kPushButtonWidth, 0.0f)))
		{
			SetPaused(!m_paused);
		}

		// when the sim is paused enable stepping
		ImGui::BeginDisabled(!m_paused);
		ImGui::SameLine();
		if (ImGui::Button("Step"))
		{
			m_pendingSteps++;
		}
		ImGui::SameLine();
		if (ImGui::Button("Step x10"))
		{
			m_pendingSteps += 10;
		}
		ImGui::EndDisabled();

		ImGui::Text("Speed");
		for (int i = 0; i < IM_ARRAYSIZE(kTimeScales); i++)
		{
			ImGui::SameLine();

			// check if the slider is currently at the preset value
			const bool selected = std::abs(m_timeScale - kTimeScales[i]) < 0.001f;
			if (ImGui::RadioButton(kTimeScaleNames[i], selected))
			{
				m_timeScale = kTimeScales[i];
			}
		}

		if (ImGui::SliderFloat("Time Scale", &m_timeScale, kMinTimeScale, kMaxTimeScale, "%.2fx"))
		{
			// snap to the nearest increment
			m_timeScale = std::clamp(std::round(m_timeScale / kTimeScaleIncrement) * kTimeScaleIncrement, kMinTimeScale, kMaxTimeScale);
		}

		ImGui::Text("Steps run: %d", m_totalSteps);
		if (m_paused)
		{
			ImGui::SameLine();
			ImGui::TextColored(kPausedColour, "PAUSED");
		}
	}

	if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::SliderInt("Sphere Count", &m_sphereCount, 1, MAX_OBJECTS);
		ImGui::InputInt("Seed", &m_seed);
		if (ImGui::Button("Reset"))
		{
			m_world->Clear();
			InitScene();
			m_totalSteps = 0;
		}

		BoundsSizeSlider("Width", m_world->config.boundsMin.x, m_world->config.boundsMax.x);
		BoundsSizeSlider("Depth", m_world->config.boundsMin.z, m_world->config.boundsMax.z);

		ImGui::Text("Push Spheres");
		const ImVec2 buttonSize(kPushButtonWidth, 0.0f);
		if (ImGui::Button("Down", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(0.0f, -kPushSpeed, 0.0f));
		}
		ImGui::SameLine();
		if (ImGui::Button("Forward", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(0.0f, 0.0f, kPushSpeed));
		}
		ImGui::SameLine();
		if (ImGui::Button("Up", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(0.0f, kPushSpeed, 0.0f));
		}
		if (ImGui::Button("Left", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(-kPushSpeed, 0.0f, 0.0f));
		}
		ImGui::SameLine();
		if (ImGui::Button("Back", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(0.0f, 0.0f, -kPushSpeed));
		}
		ImGui::SameLine();
		if (ImGui::Button("Right", buttonSize))
		{
			PushSpheres(*m_world, glm::vec3(kPushSpeed, 0.0f, 0.0f));
		}
	}

	if (ImGui::CollapsingHeader("Physics"))
	{
		ImGui::SliderInt("Velocity Iterations", &m_world->config.velocityIterations, 1, 20);
		ImGui::SliderInt("Position Iterations", &m_world->config.positionIterations, 0, 20);
		ImGui::SliderFloat("Position Correction", &m_world->config.positionCorrection, 0.0f, 1.0f, "%.2f");
		ImGui::SliderFloat("Gravity", &m_world->config.gravity, -50.0f, 0.0f, "%.2f");
		ImGui::SliderInt("Solver Slabs", &m_world->config.solverSlabCount, 1, 64);
	}

	if (ImGui::CollapsingHeader("Camera"))
	{
		ImGui::SliderFloat("Field of View", &m_fieldOfView, 10.0f, 100.0f, "%.0f deg");
		ImGui::SliderFloat("Camera Speed", &m_cameraSpeed, 1.0f, 100.0f, "%.0f");
	}

	if (ImGui::CollapsingHeader("Rendering"))
	{
		const char* colouringNames[] = { "Speed", "Grid Cells", "Solver Slabs" };
		int colouring = static_cast<int>(m_sphereColouring);
		if (ImGui::Combo("Sphere Colours", &colouring, colouringNames, IM_ARRAYSIZE(colouringNames)))
		{
			m_sphereColouring = static_cast<SphereColouring>(colouring);
		}
		ImGui::Checkbox("Show Walls", &m_showWalls);
		ImGui::SameLine(kControlsWidth * 0.5f);
		ImGui::Checkbox("Show Wall Handles", &m_showBoundsHandles);
		ImGui::Checkbox("Impostor Quads", &m_showQuads);
		ImGui::SameLine(kControlsWidth * 0.5f);
		if (ImGui::Checkbox("VSync", &m_vsync))
		{
			glfwSwapInterval(m_vsync ? 1 : 0);
		}
		if (ImGui::Checkbox("Smooth Motion", &m_smoothMotion) && m_smoothMotion)
		{
			StorePreviousPositions();
		}
	}

	ImGui::End();
}

void Application::DrawStatsWindow()
{
	const ImGuiIO& io = ImGui::GetIO();
	SetDefaultWindow(io.DisplaySize.x - kUiMargin - kStatsWidth, kUiMargin, kStatsWidth, 0.0f);
	ImGui::Begin("Stats");

	ImGui::Text("Frame: %.2f ms (%.0f FPS)", 1000.0f / io.Framerate, io.Framerate);
	ImGui::Text("Physics step: %.2f ms", m_averageStepTime);
	ImGui::Text("Spheres: %zu", m_world->SphereCount());
	ImGui::Text("Contacts: %zu", m_world->lastCollisionCount);
	ImGui::Separator();

	Profiler& profiler = Profiler::Get();
	if (!profiler.IsRecording())
	{
		if (ImGui::Button("Start Recording"))
		{
			profiler.SetRecording(true);
		}
	}
	else
	{
		ImGui::Text("Recording: %zu frames", profiler.GetRecordedFrames().size());
		if (ImGui::Button("Stop and Save CSV"))
		{
			profiler.SetRecording(false);
			profiler.WriteCSV("profiler-results.csv");
		}
	}

	ProfileNode* root = profiler.GetRoot();
	if (root != nullptr)
	{
		// the frame node starts open
		ImGui::SetNextItemOpen(true, ImGuiCond_Once);
		DrawProfilerNode(root);
	}

	ImGui::End();
}

#ifdef MEMORY_TRACKING
void Application::DrawMemoryTrackerWindow()
{
	const ImGuiIO& io = ImGui::GetIO();
	SetDefaultWindow(io.DisplaySize.x - kUiMargin - kStatsWidth, io.DisplaySize.y - kUiMargin - kMemoryTrackerHeight, kStatsWidth, kMemoryTrackerHeight);
	ImGui::Begin("Memory Tracker");

	MemoryTracker& memoryTracker = MemoryTracker::Get();

	ImGui::Text("Allocations: %d", memoryTracker.GetAllocationCount());
	ImGui::Text("Total Size: %.2f KB", memoryTracker.GetAllocationSize() / 1024.0f);
	if (ImGui::Button("Walk the Heap"))
	{
		memoryTracker.WalkTheHeap();
	}

	if (ImGui::Button("Measure Top Allocations"))
	{
		m_topAllocations = memoryTracker.CalculateTopAllocations();
	}
	if (m_topAllocations.size() > 0)
	{
		size_t displayCount = std::min<size_t>(10, m_topAllocations.size());

		if (ImGui::BeginTable("TopFiles", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("File");
			ImGui::TableSetupColumn("Total Bytes");
			ImGui::TableHeadersRow();

			for (size_t i = 0; i < displayCount; i++)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0); ImGui::Text("%s", m_topAllocations[i].first.c_str());
				ImGui::TableSetColumnIndex(1); ImGui::Text("%.2f KB", m_topAllocations[i].second / 1024.0f);
			}

			ImGui::EndTable();
		}
	}

	ImGui::End();
}
#endif

void Application::DrawUI(const glm::mat4& viewProjection)
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	if (!m_hideUI)
	{
		if (m_showBoundsHandles)
		{
			m_boundsHandles.Draw(viewProjection, m_world->config.boundsMin, m_world->config.boundsMax, m_mouseLook);
		}

		DrawControlsWindow();
		DrawStatsWindow();

#ifdef MEMORY_TRACKING
		DrawMemoryTrackerWindow();
#endif
	}

	ImGui::Render();
}

void Application::DrawProfilerNode(ProfileNode* node)
{
	if (!node) return;

	bool hasChildren = !node->children.empty();

	if (hasChildren)
	{
		if (ImGui::TreeNode((void*)node, "%s: %.2f ms", node->GetName().c_str(), node->GetAverageTime()))
		{
			for (auto& pair : node->children)
			{
				DrawProfilerNode(pair.second.get());
			}

			ImGui::TreePop();
		}
	}
	else
	{
		ImGui::TreeNodeEx((void*)node,
			ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen,
			"%s: %.2f ms",
			node->GetName().c_str(), node->GetAverageTime());
	}
}
