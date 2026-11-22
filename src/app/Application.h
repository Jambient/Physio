#pragma once
#include <chrono>
#include <string>
#include <utility>
#include <vector>
#include <glm/vec3.hpp>

class World;
class Camera;
class ProfileNode;

class Application
{
public:
	Application(int argc, char* argv[]);
	~Application();

	void Update();
	void Display();
	void Idle();

	void KeyboardDown(unsigned char key, int x, int y);
	void KeyboardUp(unsigned char key, int x, int y);
	void KeyboardSpecialDown(int key, int x, int y);
	void KeyboardSpecialUp(int key, int x, int y);

	void Mouse(int button, int state, int x, int y);
	void Motion(int x, int y);

private:
	void InitGL(int argc, char* argv[]);
	void ParseOptions(int argc, char* argv[]);
	void InitScene();
	void UpdateRecording();
	void SetVSync(bool enabled);

	void DrawUI();
	void DrawWalls();
	void DrawObjects();

	void DrawQuad(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3, const glm::vec3& v4);
	void DrawProfilerNode(ProfileNode* node);

private:
	World* m_world;
	Camera* m_camera;

	bool m_gridCellColouring = false;
	bool m_showWalls = false;
	bool m_vsync = true;

	int m_sphereCount = 10000;
	int m_seed = 1;

	// set from the command line to record a number of frames to a CSV and then close
	int m_recordFrames = 0;
	int m_recordWarmupFrames = 120;
	std::string m_recordFile = "profiler-results.csv";
	int m_framesRendered = 0;
	
	static constexpr float fixedTimeStep = 1.0f / 60.0f;
	static constexpr int maxStepsPerFrame = 4;
	float m_timeAccumulator = 0.0f;
	int m_lastFrameStepCount = 0;
	std::chrono::steady_clock::time_point m_lastUpdateTime;

#ifdef MEMORY_TRACKING
	std::vector<std::pair<std::string, size_t>> m_topAllocations;
#endif

	glm::ivec3 m_lockedMousePosition = glm::ivec3(0);
	std::chrono::high_resolution_clock::time_point m_applicationStartTime;
	unsigned int m_glutSphereList;
};

