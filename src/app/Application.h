#pragma once
#include <chrono>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#include <glm/vec2.hpp>
#include "Renderer.h"

struct GLFWwindow;
class World;
class Camera;
class ProfileNode;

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
	void ParseOptions(int argc, char* argv[]);
	void InitWindow(const std::filesystem::path& shaderDirectory);
	void InitScene();
	void Update();
	void UpdateCamera(float deltaTime);
	void Display();
	void BuildSphereInstances();
	void UpdateRecording();

	void DrawUI();
	void DrawProfilerNode(ProfileNode* node);

private:
	GLFWwindow* m_window = nullptr;
	Renderer* m_renderer = nullptr;
	World* m_world = nullptr;
	Camera* m_camera = nullptr;

	std::vector<SphereInstance> m_sphereInstances;

	bool m_gridCellColouring = false;
	bool m_showWalls = false;
	bool m_showQuads = false;
	bool m_vsync = true;

	int m_sphereCount = 10000;
	int m_seed = 1;

	int m_recordFrames = 0;
	int m_recordWarmupFrames = 120;
	std::string m_recordFile = "profiler-results.csv";
	int m_framesRendered = 0;

	static constexpr float fixedTimeStep = 1.0f / 60.0f;
	static constexpr int maxStepsPerFrame = 4;
	float m_timeAccumulator = 0.0f;
	int m_lastFrameStepCount = 0;
	std::chrono::steady_clock::time_point m_lastUpdateTime;

	// camera controls
	static constexpr float cameraSpeed = 30.0f;
	static constexpr float mouseSensitivity = 0.1f;
	bool m_mouseLook = false;
	glm::dvec2 m_lastCursorPosition = glm::dvec2(0.0);

#ifdef MEMORY_TRACKING
	std::vector<std::pair<std::string, size_t>> m_topAllocations;
#endif

	std::chrono::steady_clock::time_point m_applicationStartTime;
};
