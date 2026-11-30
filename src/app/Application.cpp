#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/matrix.hpp>
#include <glm/packing.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "Application.h"
#include "Callbacks.h"
#include "Definitions.h"
#include "World.h"
#include "Camera.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "Profiler.h"
#include "Scene.h"

#include "TrackerMacros.h"

using namespace std::chrono;

namespace
{
	// physics
	constexpr float kFixedTimeStep = 1.0f / 60.0f;
	constexpr int kMaxStepsPerFrame = 4;

	// camera
	constexpr float kSlowCameraScale = 0.25f;
	constexpr float kMouseSensitivity = 0.1f;

	// solver slab colours
	constexpr glm::vec3 kEvenSlabColour = glm::vec3(0.20f, 0.45f, 0.90f);
	constexpr glm::vec3 kOddSlabColour = glm::vec3(0.15f, 0.75f, 0.55f);
	constexpr glm::vec3 kCrossingSlabColour = glm::vec3(1.0f, 0.45f, 0.10f);

	// how often the average step time is updated
	constexpr steady_clock::duration kStatsInterval = milliseconds(500);

	// error handling for glfw and opengl
	void PrintGlfwError(int code, const char* description)
	{
		std::cerr << "GLFW error " << code << ": " << description << "\n";
	}

#ifndef NDEBUG
	void GLAD_API_PTR PrintGLMessage(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
	{
		std::cerr << "OpenGL: " << message << "\n";
	}
#endif
}

Application::Application(int argc, char* argv[])
{
	m_options = ParseOptions(argc, argv);
	m_sphereCount = m_options.sphereCount;
	m_seed = m_options.seed;
	m_vsync = m_options.vsync;

	InitWindow(std::filesystem::absolute(argv[0]).parent_path() / "shaders");

	m_world = new World();
	InitScene();

	m_camera = new Camera(glm::vec3(10.0f, 10.0f, 50.0f), glm::vec3(0.0f, 180.0f, 0.0f));
	m_lastUpdateTime = steady_clock::now();
	m_stepIntervalStart = m_lastUpdateTime;
}

Application::~Application()
{
	delete m_world;
	delete m_camera;
	delete m_renderer;

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(m_window);
	glfwTerminate();
}

void Application::Run()
{
	while (!glfwWindowShouldClose(m_window))
	{
		glfwPollEvents();
		Profiler::Get().BeginFrame();

		{
			PROFILE_SCOPE("Update");
			Update();
		}

		Display();
	}
}

void Application::Update()
{
	const steady_clock::time_point now = steady_clock::now();
	const duration<float> frameTime = now - m_lastUpdateTime;
	m_lastUpdateTime = now;

	if (m_paused)
	{
		m_timeAccumulator = 0.0f;
	}
	else
	{
		// scaling the time changes how often steps run
		const float scaledTime = frameTime.count() * m_timeScale;
		m_timeAccumulator += std::min(scaledTime, kFixedTimeStep * kMaxStepsPerFrame);
	}

	{
		PROFILE_SCOPE("Physics");
		const steady_clock::time_point physicsStart = steady_clock::now();

		int steps = 0;
		while (m_timeAccumulator >= kFixedTimeStep)
		{
			StepWorld();
			m_timeAccumulator -= kFixedTimeStep;
			steps++;
		}

		// single pending steps set when the application is paused
		while (m_pendingSteps > 0)
		{
			StepWorld();
			steps++;
			m_pendingSteps--;
		}

		m_totalSteps += steps;
		m_intervalSteps += steps;
		m_intervalStepTime += duration<double, std::milli>(steady_clock::now() - physicsStart).count();
	}

	// average time per physics step
	if (now - m_stepIntervalStart >= kStatsInterval)
	{
		if (m_intervalSteps > 0)
		{
			m_averageStepTime = m_intervalStepTime / m_intervalSteps;
		}
		m_intervalSteps = 0;
		m_intervalStepTime = 0.0;
		m_stepIntervalStart = now;
	}

	UpdateCamera(frameTime.count());
}

void Application::StepWorld()
{
	// save physics state before updating
	if (m_smoothMotion)
	{
		PROFILE_SCOPE("Store Previous Positions");
		StorePreviousPositions();
	}

	m_world->Update(kFixedTimeStep);
}

void Application::StorePreviousPositions()
{
	// stored by id since the world re-sorts the spheres every step
	const std::vector<uint32_t>& ids = m_world->Ids();
	m_previousPositions.resize(ids.size());
	for (size_t i = 0; i < ids.size(); i++)
	{
		m_previousPositions[ids[i]] = m_world->positions[i];
	}
}

void Application::SetPaused(bool paused)
{
	m_paused = paused;

	if (!m_paused && m_smoothMotion)
	{
		StorePreviousPositions();
	}
}

void Application::UpdateCamera(float deltaTime)
{
	if (ImGui::GetIO().WantCaptureKeyboard) return;

	const bool slow = glfwGetKey(m_window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(m_window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
	const float distance = m_cameraSpeed * (slow ? kSlowCameraScale : 1.0f) * deltaTime;
	const glm::vec3 forward = m_camera->GetForwardVector() * distance;
	const glm::vec3 right = m_camera->GetRightVector() * distance;
	const glm::vec3 up = m_camera->GetUpVector() * distance;

	if (glfwGetKey(m_window, GLFW_KEY_W) == GLFW_PRESS) m_camera->OffsetPosition(forward);
	if (glfwGetKey(m_window, GLFW_KEY_S) == GLFW_PRESS) m_camera->OffsetPosition(-forward);
	if (glfwGetKey(m_window, GLFW_KEY_A) == GLFW_PRESS) m_camera->OffsetPosition(-right);
	if (glfwGetKey(m_window, GLFW_KEY_D) == GLFW_PRESS) m_camera->OffsetPosition(right);
	if (glfwGetKey(m_window, GLFW_KEY_E) == GLFW_PRESS) m_camera->OffsetPosition(up);
	if (glfwGetKey(m_window, GLFW_KEY_Q) == GLFW_PRESS) m_camera->OffsetPosition(-up);
}

void Application::Display()
{
	int width = 0, height = 0;
	glfwGetFramebufferSize(m_window, &width, &height);

	// a minimised window has a size of 0
	const bool visible = width > 0 && height > 0;
	const float aspect = visible ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
	const glm::mat4 view = m_camera->GetViewMatrix();
	const glm::mat4 projection = glm::perspective(glm::radians(m_fieldOfView), aspect, 0.1f, 300.0f);

	{
		PROFILE_SCOPE("Draw UI");
		DrawUI(projection * view);
	}

	{
		PROFILE_SCOPE("Render");

		if (visible)
		{
			m_renderer->BeginFrame(width, height, view, projection);

			BuildSphereInstances();
			m_renderer->DrawSpheres(m_sphereInstances, m_world->config.sphereRadius, m_showQuads);

			if (m_showWalls)
			{
				m_renderer->DrawWalls(m_world->config.boundsMin, m_world->config.boundsMax, 50.0f);
			}
		}

		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}

	{
		// timed separately because it can wait for vsync and the GPU
		PROFILE_SCOPE("Swap Buffers");
		glfwSwapBuffers(m_window);
	}

	Profiler::Get().EndFrame();

	UpdateRecording();
}

void Application::BuildSphereInstances()
{
	PROFILE_SCOPE("Build Instances");

	const size_t sphereCount = m_world->SphereCount();
	m_sphereInstances.resize(sphereCount);

	const bool interpolate = m_smoothMotion && !m_paused && m_previousPositions.size() == sphereCount;
	const float alpha = m_timeAccumulator / kFixedTimeStep;
	const std::vector<uint32_t>& ids = m_world->Ids();

	for (size_t i = 0; i < sphereCount; i++)
	{
		const glm::vec3& position = m_world->positions[i];

		// drawn between the previous and current step
		glm::vec3 drawPosition = position;
		if (interpolate)
		{
			drawPosition = glm::mix(m_previousPositions[ids[i]], position, alpha);
		}

		glm::vec3 colour = glm::vec3(1.0f);
		if (m_sphereColouring == SphereColouring::GridCell)
		{
			size_t cellIndex = m_world->grid->CellToID(m_world->grid->WorldToCell(position));
			colour = m_world->grid->IndexToColor(cellIndex);
		}
		else if (m_sphereColouring == SphereColouring::Speed)
		{
			// fade to white as the sphere speeds up
			const glm::vec3& velocity = m_world->velocities[i];
			float t = glm::dot(velocity, velocity) / 1600.0f;
			colour = glm::mix(m_world->colors[i], glm::vec3(1.0f), t);
		}

		m_sphereInstances[i] = { drawPosition, glm::packUnorm4x8(glm::vec4(colour, 1.0f)) };
	}

	if (m_sphereColouring == SphereColouring::SolverSlab)
	{
		ColourSolverSlabs();
	}
}

void Application::ColourSolverSlabs()
{
	const std::vector<Slab>& slabs = m_world->Slabs();
	if (slabs.empty()) return;

	const uint32_t sphereCount = static_cast<uint32_t>(m_sphereInstances.size());

	const uint32_t evenColour = glm::packUnorm4x8(glm::vec4(kEvenSlabColour, 1.0f));
	const uint32_t oddColour = glm::packUnorm4x8(glm::vec4(kOddSlabColour, 1.0f));
	const uint32_t crossingColour = glm::packUnorm4x8(glm::vec4(kCrossingSlabColour, 1.0f));

	// colour the contained slab spheres
	for (size_t slab = 0; slab < slabs.size(); slab++)
	{
		const uint32_t colour = slab % 2 == 0 ? evenColour : oddColour;
		for (uint32_t i = slabs[slab].sphereStart; i < std::min(slabs[slab].sphereEnd, sphereCount); i++)
		{
			m_sphereInstances[i].colour = colour;
		}
	}

	// colour the spheres on the borders of the slabs (last slab doesnt have a border after it so skip it)
	for (size_t slab = 0; slab < slabs.size() - 1; slab++)
	{
		for (uint32_t i = slabs[slab].lastLayerStart; i < std::min(slabs[slab].nextSlabFirstLayerEnd, sphereCount); i++)
		{
			m_sphereInstances[i].colour = crossingColour;
		}
	}
}

void Application::OnKey(int key, int action)
{
	if (action != GLFW_PRESS || ImGui::GetIO().WantCaptureKeyboard) return;

	if (key == GLFW_KEY_SPACE)
	{
		SetPaused(!m_paused);
	}
	else if (key == GLFW_KEY_H)
	{
		m_hideUI = !m_hideUI;
		m_boundsHandles.Release();
	}
	else if (key == GLFW_KEY_N && m_paused)
	{
		m_pendingSteps++;
	}
}

void Application::OnMouseButton(int button, int action)
{
	if (button != GLFW_MOUSE_BUTTON_RIGHT) return;

	ImGuiIO& io = ImGui::GetIO();

	if (action == GLFW_PRESS)
	{
		// CURSOR_DISABLED hides and locks the cursor
		glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
		glfwGetCursorPos(m_window, &m_lastCursorPosition.x, &m_lastCursorPosition.y);
		io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
		m_mouseLook = true;
	}
	else if (action == GLFW_RELEASE)
	{
		glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
		io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
		m_mouseLook = false;
	}
}

void Application::OnCursorMove(double x, double y)
{
	if (!m_mouseLook) return;

	const glm::dvec2 position(x, y);
	const glm::vec2 offset = glm::vec2(position - m_lastCursorPosition);
	m_lastCursorPosition = position;

	m_camera->OffsetRotation(glm::vec3(offset.y, -offset.x, 0.0f) * kMouseSensitivity);
}

void Application::InitWindow(const std::filesystem::path& shaderDirectory)
{
	// initialise glfw
	glfwSetErrorCallback(PrintGlfwError);
	if (!glfwInit())
	{
		throw std::runtime_error("Failed to initialise GLFW");
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifndef NDEBUG
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

	// create glfw window
	m_window = glfwCreateWindow(1920, 1080, "Sphere Physics Simulation", nullptr, nullptr);
	if (m_window == nullptr)
	{
		glfwTerminate();
		throw std::runtime_error("Failed to create an OpenGL 4.6 window");
	}

	glfwMakeContextCurrent(m_window);
	glfwSwapInterval(m_vsync ? 1 : 0);

	// load opengl functions from glad
	if (gladLoadGL(glfwGetProcAddress) == 0)
	{
		throw std::runtime_error("Failed to load OpenGL functions");
	}

#ifndef NDEBUG
	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback(PrintGLMessage, nullptr);
	glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
#endif

	if (glfwRawMouseMotionSupported())
	{
		glfwSetInputMode(m_window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}

	// initialise before imgui
	Callbacks::Init(m_window, this);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.IniFilename = nullptr;

	ImGui_ImplGlfw_InitForOpenGL(m_window, true);
	ImGui_ImplOpenGL3_Init("#version 460 core");

	m_renderer = new Renderer(shaderDirectory, MAX_OBJECTS);
}

void Application::UpdateRecording()
{
	if (m_options.recordFrames <= 0) return;

	Profiler& profiler = Profiler::Get();
	m_framesRendered++;

	if (m_framesRendered == m_options.recordWarmupFrames)
	{
		profiler.SetRecording(true);
	}
	else if (profiler.IsRecording() && profiler.GetRecordedFrames().size() >= static_cast<size_t>(m_options.recordFrames))
	{
		// once recording is finished the window should be closed
		profiler.SetRecording(false);
		profiler.WriteCSV(m_options.recordFile);
		std::cout << "Recorded " << m_options.recordFrames << " frames to " << m_options.recordFile << "\n";
		glfwSetWindowShouldClose(m_window, GLFW_TRUE);
	}
}

void Application::InitScene()
{
	SpawnSpheres(*m_world, m_sphereCount, static_cast<uint32_t>(m_seed));
	StorePreviousPositions();
}
