#pragma once
#include <chrono>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include "AppOptions.h"
#include "BoundsHandles.h"
#include "Renderer.h"

struct GLFWwindow;
class World;
class Camera;
class ProfileNode;

enum class SphereColouring
{
	Speed,
	GridCell,
	SolverSlab
};

class Application
{
public:
	Application(int argc, char* argv[]);
	~Application();

	// runs until the window closes or a recording finishes
	void Run();

	void OnKey(int key, int action);
	void OnMouseButton(int button, int action);
	void OnCursorMove(double x, double y);

private:
	void InitWindow(const std::filesystem::path& shaderDirectory);
	void InitScene();
	void Update();
	void UpdateCamera(float deltaTime);
	void StepWorld();
	void StorePreviousPositions();
	void SetPaused(bool paused);
	void Display();
	void BuildSphereInstances();
	void ColourSolverSlabs();
	void UpdateRecording();

	void DrawUI(const glm::mat4& viewProjection);
	void DrawControlsWindow();
	void DrawStatsWindow();
#ifdef MEMORY_TRACKING
	void DrawMemoryTrackerWindow();
#endif
	void DrawProfilerNode(ProfileNode* node);

private:
	GLFWwindow* m_window = nullptr;
	Renderer* m_renderer = nullptr;
	World* m_world = nullptr;
	Camera* m_camera = nullptr;
	BoundsHandles m_boundsHandles;

	std::vector<SphereInstance> m_sphereInstances;

	SphereColouring m_sphereColouring = SphereColouring::Speed;
	bool m_showWalls = false;
	bool m_showQuads = false;
	bool m_showBoundsHandles = true;
	bool m_hideUI = false;

	// camera settings
	float m_fieldOfView = 45.0f;
	float m_cameraSpeed = 30.0f;

	// positions before the last physics step indexed by sphere id
	// this is needed for interpolation
	bool m_smoothMotion = true;
	std::vector<glm::vec3> m_previousPositions;

	// application settings
	AppOptions m_options;
	bool m_vsync = false;
	int m_sphereCount = 0;
	int m_seed = 0;

	int m_framesRendered = 0;

	float m_timeAccumulator = 0.0f;
	std::chrono::steady_clock::time_point m_lastUpdateTime;

	// time controls
	bool m_paused = false;
	int m_pendingSteps = 0;
	float m_timeScale = 1.0f;
	int m_totalSteps = 0;

	// average physics step time
	int m_intervalSteps = 0;
	double m_intervalStepTime = 0.0;
	double m_averageStepTime = 0.0;
	std::chrono::steady_clock::time_point m_stepIntervalStart;

	// camera controls
	bool m_mouseLook = false;
	glm::dvec2 m_lastCursorPosition = glm::dvec2(0.0);

#ifdef MEMORY_TRACKING
	std::vector<std::pair<std::string, size_t>> m_topAllocations;
#endif
};
