#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/packing.hpp>
#include <glm/vec3.hpp>

#include "Application.h"
#include "Callbacks.h"
#include "Definitions.h"
#include "World.h"
#include "Camera.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "Profiler.h"
#include "MemoryTracker.h"
#include "Scene.h"

#include "TrackerMacros.h"

using namespace std::chrono;

namespace
{
	// physics
	constexpr float fixedTimeStep = 1.0f / 60.0f;
	constexpr int maxStepsPerFrame = 4;

	// camera
	constexpr float cameraSpeed = 30.0f;
	constexpr float mouseSensitivity = 0.1f;

	// solver slab colours
	constexpr glm::vec3 evenSlabColour = glm::vec3(0.20f, 0.45f, 0.90f);
	constexpr glm::vec3 oddSlabColour = glm::vec3(0.15f, 0.75f, 0.55f);
	constexpr glm::vec3 crossingSlabColour = glm::vec3(1.0f, 0.45f, 0.10f);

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
	ParseOptions(argc, argv);

	InitWindow(std::filesystem::absolute(argv[0]).parent_path() / "shaders");

	m_world = new World();
	InitScene();

	m_camera = new Camera(glm::vec3(10.0f, 10.0f, 50.0f), glm::vec3(0.0f, 180.0f, 0.0f));
	m_applicationStartTime = steady_clock::now();
	m_lastUpdateTime = m_applicationStartTime;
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
	m_timeAccumulator += std::min(frameTime.count(), fixedTimeStep * maxStepsPerFrame);

	{
		PROFILE_SCOPE("Physics");

		m_lastFrameStepCount = 0;
		while (m_timeAccumulator >= fixedTimeStep)
		{
			m_world->Update(fixedTimeStep);
			m_timeAccumulator -= fixedTimeStep;
			m_lastFrameStepCount++;
		}
	}

	UpdateCamera(frameTime.count());
}

void Application::UpdateCamera(float deltaTime)
{
	if (ImGui::GetIO().WantCaptureKeyboard) return;

	const float distance = cameraSpeed * deltaTime;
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
	{
		PROFILE_SCOPE("Draw UI");
		DrawUI();
	}

	{
		PROFILE_SCOPE("Render");

		int width = 0, height = 0;
		glfwGetFramebufferSize(m_window, &width, &height);

		// make sure the window isnt minimised
		if (width > 0 && height > 0)
		{
			const float aspect = static_cast<float>(width) / static_cast<float>(height);
			const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 300.0f);

			m_renderer->BeginFrame(width, height, m_camera->GetViewMatrix(), projection);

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

	for (size_t i = 0; i < sphereCount; i++)
	{
		const glm::vec3& position = m_world->positions[i];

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

		m_sphereInstances[i] = { position, glm::packUnorm4x8(glm::vec4(colour, 1.0f)) };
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

	const uint32_t evenColour = glm::packUnorm4x8(glm::vec4(evenSlabColour, 1.0f));
	const uint32_t oddColour = glm::packUnorm4x8(glm::vec4(oddSlabColour, 1.0f));
	const uint32_t crossingColour = glm::packUnorm4x8(glm::vec4(crossingSlabColour, 1.0f));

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
	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.y += 10.0f;
		}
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

	m_camera->OffsetRotation(glm::vec3(offset.y, -offset.x, 0.0f) * mouseSensitivity);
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

	// installed before imgui so it calls ours after its own
	Callbacks::Init(m_window, this);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	ImGui_ImplGlfw_InitForOpenGL(m_window, true);
	ImGui_ImplOpenGL3_Init("#version 460 core");

	m_renderer = new Renderer(shaderDirectory, MAX_OBJECTS);
}

void Application::ParseOptions(int argc, char* argv[])
{
	// anything not recognised is ignored
	for (int i = 1; i < argc; i++)
	{
		const std::string arg = argv[i];

		if (arg == "--no-vsync")
		{
			m_vsync = false;
			continue;
		}

		if (i + 1 >= argc) break;
		const std::string value = argv[i + 1];

		try
		{
			// initial starting sphere count
			if (arg == "--spheres") m_sphereCount = std::clamp(std::stoi(value), 1, MAX_OBJECTS);
			// seed used for randomised spawning
			else if (arg == "--seed") m_seed = std::stoi(value);
			// the number of frames to record the application for
			else if (arg == "--record") m_recordFrames = std::max(std::stoi(value), 0);
			// the amount of frames the application should run for, before recording is started
			else if (arg == "--warmup") m_recordWarmupFrames = std::max(std::stoi(value), 1);
			// the file path where the csv data should be written
			else if (arg == "--out") m_recordFile = value;
			else continue;
		}
		catch (const std::exception&)
		{
			std::cerr << "Invalid value for " << arg << ": " << value << "\n";
		}

		i++;
	}
}

void Application::UpdateRecording()
{
	if (m_recordFrames <= 0) return;

	Profiler& profiler = Profiler::Get();
	m_framesRendered++;

	if (m_framesRendered == m_recordWarmupFrames)
	{
		profiler.SetRecording(true);
	}
	else if (profiler.IsRecording() && profiler.GetRecordedFrames().size() >= static_cast<size_t>(m_recordFrames))
	{
		// once recording is finished the window should be closed
		profiler.SetRecording(false);
		profiler.WriteCSV(m_recordFile);
		std::cout << "Recorded " << m_recordFrames << " frames to " << m_recordFile << "\n";
		glfwSetWindowShouldClose(m_window, GLFW_TRUE);
	}
}

void Application::InitScene()
{
	SpawnSpheres(*m_world, m_sphereCount, static_cast<uint32_t>(m_seed));
}

void Application::DrawUI()
{
	auto now = steady_clock::now();
	const duration<float> runningTime = now - m_applicationStartTime;

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	ImGuiIO& io = ImGui::GetIO();

	ImGui::Begin("Application Stats");
	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
	ImGui::Text("Total running time: %.3f s", runningTime.count());
	ImGui::Text("Physics steps this frame: %d", m_lastFrameStepCount);
	ImGui::End();

	ImGui::Begin("Profiler Stats");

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
		DrawProfilerNode(root);
	}

	ImGui::End();

	ImGui::Begin("Physics Settings");
	ImGui::SliderInt("Velocity Iterations", &m_world->config.velocityIterations, 1, 20);
	ImGui::SliderInt("Position Iterations", &m_world->config.positionIterations, 0, 20);
	ImGui::SliderFloat("Position Correction Percentage", &m_world->config.positionCorrection, 0.0f, 1.0f, "%.2f");
	ImGui::SliderFloat("Gravity", &m_world->config.gravity, -50.0f, 0.0f, "%.2f");
	ImGui::SliderInt("Solver Slabs", &m_world->config.solverSlabCount, 1, 64);
	ImGui::End();

	ImGui::Begin("Rendering Settings");
	const char* colouringNames[] = { "Speed", "Grid Cells", "Solver Slabs" };
	int colouring = static_cast<int>(m_sphereColouring);
	if (ImGui::Combo("Sphere Colours", &colouring, colouringNames, IM_ARRAYSIZE(colouringNames)))
	{
		m_sphereColouring = static_cast<SphereColouring>(colouring);
	}
	ImGui::Checkbox("Show Walls", &m_showWalls);
	ImGui::Checkbox("Show Impostor Quads", &m_showQuads);
	if (ImGui::Checkbox("VSync", &m_vsync))
	{
		glfwSwapInterval(m_vsync ? 1 : 0);
	}
	ImGui::End();

	ImGui::Begin("Debug Values");
	ImGui::Text("Collision Count: %zu", m_world->lastCollisionCount);
	ImGui::End();

	ImGui::Begin("Scene");
	ImGui::SliderFloat("Minimum X", &m_world->config.boundsMin.x, -100.0f, m_world->config.boundsMax.x - 5.0f, "%.1f");
	ImGui::SliderFloat("Minimum Z", &m_world->config.boundsMin.z, -100.0f, m_world->config.boundsMax.z - 5.0f, "%.1f");
	ImGui::SliderFloat("Maximum X", &m_world->config.boundsMax.x, m_world->config.boundsMin.x + 5.0f, 100.0f, "%.1f");
	ImGui::SliderFloat("Maximum Z", &m_world->config.boundsMax.z, m_world->config.boundsMin.z + 5.0f, 100.0f, "%.1f");

	ImGui::SliderInt("Sphere Count", &m_sphereCount, 1, MAX_OBJECTS);
	ImGui::InputInt("Seed", &m_seed);
	if (ImGui::Button("Reset"))
	{
		m_world->Clear();
		InitScene();
	}

	ImGui::Text("Push Objects");
	if (ImGui::Button("Push Left"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.x -= 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Right"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.x += 10.0f;
		}
	}
	if (ImGui::Button("Push Forward"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.z += 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Back"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.z -= 10.0f;
		}
	}
	if (ImGui::Button("Push Up"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.y += 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Down"))
	{
		for (glm::vec3& velocity : m_world->velocities)
		{
			velocity.y -= 10.0f;
		}
	}
	ImGui::End();

	ImGui::Begin("Memory Tracker");
#ifdef MEMORY_TRACKING
	MemoryTracker& memoryTracker = MemoryTracker::Get();

	ImGui::Text("Allocations: %d", memoryTracker.GetAllocationCount());
	ImGui::Text("Total Size: %.2f KB", memoryTracker.GetAllocationSize() / 1024.0f);
	if (ImGui::Button("Walk the Heap"))
	{
		memoryTracker.WalkTheHeap();
	}

	if (ImGui::Button("Corrupt Heap"))
	{
		char* buf = new char[16];
		const char* msg = "Hello World Overflow";

		memcpy(buf, msg, strlen(msg));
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
#else
	ImGui::Text("Memory tracking is disabled in release builds");
#endif

	ImGui::End();

	ImGui::Render();
}

void Application::DrawProfilerNode(ProfileNode* node)
{
	if (!node) return;

	bool hasChildren = !node->children.empty();

	if (hasChildren)
	{
		if (ImGui::TreeNode((void*)node, "%s: %.2f ms", node->GetName().c_str(), node->GetTime()))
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
			node->GetName().c_str(), node->GetTime());
	}
}
