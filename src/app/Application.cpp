#include <GL/glut.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>

#include "Application.h"
#include "Callbacks.h"
#include "Definitions.h"
#include "World.h"
#include "InputManager.h"
#include "Camera.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include "Profiler.h"
#include "MemoryTracker.h"
#include "Scene.h"

#include "TrackerMacros.h"

using namespace std::chrono;

Application::Application(int argc, char* argv[])
{
	ParseOptions(argc, argv);
	InitGL(argc, argv);

	m_world = new World();
	InitScene();

	m_camera = new Camera(Vec3(10.0f, 10.0f, 50.0f), Vec3(0.0f, 180.0f, 0.0f));
	m_applicationStartTime = steady_clock::now();
	m_lastUpdateTime = m_applicationStartTime;
}

Application::~Application()
{
	delete m_world;
	delete m_camera;
}

void Application::Update()
{
	const steady_clock::time_point now = steady_clock::now();
	const duration<float> frameTime = now - m_lastUpdateTime;
	m_lastUpdateTime = now;

	// clamp so a slow frame can't queue up more steps than we allow, otherwise each
	// frame would take longer than the last trying to catch up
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

	// update camera position based on input
	Vec3 cameraForwardVector = m_camera->GetForwardVector();
	Vec3 cameraRightVector = m_camera->GetRightVector();
	Vec3 cameraUpVector = m_camera->GetUpVector();

	if (InputManager::IsKeyDown('w'))
		m_camera->OffsetPosition(cameraForwardVector);
	if (InputManager::IsKeyDown('s'))
		m_camera->OffsetPosition(-cameraForwardVector);
	if (InputManager::IsKeyDown('a'))
		m_camera->OffsetPosition(-cameraRightVector);
	if (InputManager::IsKeyDown('d'))
		m_camera->OffsetPosition(cameraRightVector);
	if (InputManager::IsKeyDown('e'))
		m_camera->OffsetPosition(cameraUpVector);
	if (InputManager::IsKeyDown('q'))
		m_camera->OffsetPosition(-cameraUpVector);
}

void Application::Display()
{
	{
		PROFILE_SCOPE("Draw UI");
		DrawUI();
	}

	{
		PROFILE_SCOPE("Render");

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glLoadIdentity();
		m_camera->Update();

		DrawWalls();
		DrawObjects();

		ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
		glFlush();
	}

	{
		// timed separately because it can wait for vsync and the GPU
		PROFILE_SCOPE("Swap Buffers");
		glutSwapBuffers();
	}

	Profiler::Get().EndFrame();

	UpdateRecording();
}

void Application::Idle()
{
	// a frame runs from here until the end of Display
	Profiler::Get().BeginFrame();

	{
		PROFILE_SCOPE("Update");
		Update();
	}

	glutPostRedisplay();
}

void Application::KeyboardDown(unsigned char key, int x, int y)
{
	InputManager::OnKeyboardDown(key);

	if (key == ' ')
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].y += 10.0f;
		}
	}
}

void Application::KeyboardUp(unsigned char key, int x, int y)
{
	InputManager::OnKeyboardUp(key);
}

void Application::KeyboardSpecialDown(int key, int x, int y)
{
	InputManager::OnKeyboardSpecialDown(key);
}

void Application::KeyboardSpecialUp(int key, int x, int y)
{
	InputManager::OnKeyboardSpecialUp(key);
}

void Application::Mouse(int button, int state, int x, int y)
{
	InputManager::OnMouseEvent(button, state);

	// if right button is down then hide the cursor and save its position
	if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN)
	{
		ShowCursor(FALSE);
		glutSetCursor(GLUT_CURSOR_NONE);
		m_lockedMousePosition.x = x + glutGet(GLUT_WINDOW_X);
		m_lockedMousePosition.y = y + glutGet(GLUT_WINDOW_Y);
	}
	// if the right button is up then show the cursor again
	else if (button == GLUT_RIGHT_BUTTON && state == GLUT_UP)
	{
		ShowCursor(TRUE);
		glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
	}
}

void Application::Motion(int x, int y)
{
	// when the right mouse button is down, rotate the camera based on mouse movement
	if (InputManager::IsMouseButtonDown(GLUT_RIGHT_BUTTON))
	{
		IVec3 currentMousePosition = IVec3(x + glutGet(GLUT_WINDOW_X), y + glutGet(GLUT_WINDOW_Y), 0);
		IVec3 mouseOffset = currentMousePosition - m_lockedMousePosition;

		m_camera->OffsetRotation(Vec3((float)mouseOffset.y, (float)(-mouseOffset.x), 0.0f) * 0.01f);

		// relock the cursor
		SetCursorPos(m_lockedMousePosition.x, m_lockedMousePosition.y);
	}
}

void Application::InitGL(int argc, char* argv[])
{
	Callbacks::Init(this);
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(1920, 1080);
	glutCreateWindow("Simple Physics Simulation");
	SetVSync(m_vsync);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	m_glutSphereList = glGenLists(1);
	glNewList(m_glutSphereList, GL_COMPILE);
	glutSolidSphere(0.5, 5, 5);
	glEndList();

	ImGui_ImplGLUT_Init();
	ImGui_ImplOpenGL2_Init();

	ImGui_ImplGLUT_InstallFuncs();

	glutDisplayFunc(Callbacks::Display);
	glutIdleFunc(Callbacks::Idle);
	glutKeyboardFunc(Callbacks::KeyboardDown);
	glutKeyboardUpFunc(Callbacks::KeyboardUp);
	glutSpecialFunc(Callbacks::KeyboardSpecialDown);
	glutSpecialUpFunc(Callbacks::KeyboardSpecialUp);
	glutMouseFunc(Callbacks::Mouse);
	glutMotionFunc(Callbacks::Motion);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	gluPerspective(45.0, 1920.0 / 1080.0, 0.1, 300.0);

	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
	glEnable(GL_LIGHT0);
	glEnable(GL_NORMALIZE);
	glEnable(GL_CULL_FACE);
}

void Application::ParseOptions(int argc, char* argv[])
{
	// anything not recognised is left for glutInit, which has its own options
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
			if (arg == "--spheres") m_sphereCount = std::clamp(std::stoi(value), 1, MAX_OBJECTS);
			else if (arg == "--seed") m_seed = std::stoi(value);
			else if (arg == "--record") m_recordFrames = std::max(std::stoi(value), 0);
			else if (arg == "--warmup") m_recordWarmupFrames = std::max(std::stoi(value), 1);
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
		profiler.SetRecording(false);
		profiler.WriteCSV(m_recordFile);
		std::cout << "Recorded " << m_recordFrames << " frames to " << m_recordFile << "\n";
		glutLeaveMainLoop();
	}
}

void Application::SetVSync(bool enabled)
{
	// wglSwapIntervalEXT is a WGL extension, so it has to be looked up at runtime once a context exists
	using SwapIntervalFunction = BOOL(WINAPI*)(int);
	static auto swapInterval = reinterpret_cast<SwapIntervalFunction>(wglGetProcAddress("wglSwapIntervalEXT"));

	if (swapInterval != nullptr)
	{
		swapInterval(enabled ? 1 : 0);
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

	ImGui_ImplOpenGL2_NewFrame();
	ImGui_ImplGLUT_NewFrame();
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
	ImGui::SliderFloat("Grid Size", &m_world->config.gridSize, 0.5f, 20.0f, "%.1f");
	ImGui::SliderInt("Velocity Iterations", &m_world->config.velocityIterations, 1, 20);
	ImGui::SliderInt("Position Iterations", &m_world->config.positionIterations, 0, 20);
	ImGui::SliderFloat("Position Correction Percentage", &m_world->config.positionCorrection, 0.0f, 1.0f, "%.2f");
	ImGui::SliderInt("Max Per Object Collisions", &m_world->config.maxPerObjectCollisions, 1, 100);
	ImGui::SliderInt("Build Collisions Thread Count", &m_world->config.buildCollisionsThreads, 1, 20);
	ImGui::SliderInt("Process Chunks Thread Count", &m_world->config.processChunksThreads, 1, 20);
	ImGui::SliderFloat("Gravity", &m_world->config.gravity, -50.0f, 0.0f, "%.2f");
	ImGui::End();

	ImGui::Begin("Rendering Settings");
	ImGui::Checkbox("Show Grid Cell Colours", &m_gridCellColouring);
	ImGui::Checkbox("Show Walls", &m_showWalls);
	if (ImGui::Checkbox("VSync", &m_vsync))
	{
		SetVSync(m_vsync);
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
		m_world->DeleteAllEntities();
		InitScene();
	}

	ImGui::Text("Push Objects");
	if (ImGui::Button("Push Left"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].x -= 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Right"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].x += 10.0f;
		}
	}
	if (ImGui::Button("Push Forward"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].z += 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Back"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].z -= 10.0f;
		}
	}
	if (ImGui::Button("Push Up"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].y += 10.0f;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Push Down"))
	{
		for (Entity entity : m_world->activeEntities)
		{
			m_world->velocities[entity].y -= 10.0f;
		}
	}
	ImGui::End();

	ImGui::Begin("Memory Tracker");
#ifdef MEMORY_TRACKING
	MemoryTracker& memoryTracker = MemoryTracker::Get();
	const auto& topAllocations = memoryTracker.GetTopAllocations();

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
		memoryTracker.CalculateTopAllocations();
	}
	if (topAllocations.size() > 0)
	{
		size_t displayCount = std::min<size_t>(10, topAllocations.size());

		if (ImGui::BeginTable("TopFiles", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("File");
			ImGui::TableSetupColumn("Total Bytes");
			ImGui::TableHeadersRow();

			for (size_t i = 0; i < displayCount; i++)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0); ImGui::Text("%s", topAllocations[i].first.c_str());
				ImGui::TableSetColumnIndex(1); ImGui::Text("%.2f KB", topAllocations[i].second / 1024.0f);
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

void Application::DrawWalls()
{
	if (m_showWalls)
	{
		glDisable(GL_LIGHTING);

		//Draw the side wall
		GLfloat diffuseMaterial[] = { 0.2f, 0.2f, 0.2f, 1.0f };
		glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
		glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color

		// Draw the left side wall
		Vec3 leftSideWallV1(m_world->config.boundsMin.x, 0.0f, m_world->config.boundsMin.z);
		Vec3 leftSideWallV2(m_world->config.boundsMin.x, 50.0f, m_world->config.boundsMin.z);
		Vec3 leftSideWallV3(m_world->config.boundsMin.x, 50.0f, m_world->config.boundsMax.z);
		Vec3 leftSideWallV4(m_world->config.boundsMin.x, 0.0f, m_world->config.boundsMax.z);
		DrawQuad(leftSideWallV1, leftSideWallV2, leftSideWallV3, leftSideWallV4);

		// Draw the right side wall
		Vec3 rightSideWallV1(m_world->config.boundsMax.x, 0.0f, m_world->config.boundsMax.z);
		Vec3 rightSideWallV2(m_world->config.boundsMax.x, 50.0f, m_world->config.boundsMax.z);
		Vec3 rightSideWallV3(m_world->config.boundsMax.x, 50.0f, m_world->config.boundsMin.z);
		Vec3 rightSideWallV4(m_world->config.boundsMax.x, 0.0f, m_world->config.boundsMin.z);
		DrawQuad(rightSideWallV1, rightSideWallV2, rightSideWallV3, rightSideWallV4);

		// Draw the back wall
		Vec3 backWallV1(m_world->config.boundsMax.x, 0.0f, m_world->config.boundsMin.z);
		Vec3 backWallV2(m_world->config.boundsMax.x, 50.0f, m_world->config.boundsMin.z);
		Vec3 backWallV3(m_world->config.boundsMin.x, 50.0f, m_world->config.boundsMin.z);
		Vec3 backWallV4(m_world->config.boundsMin.x, 0.0f, m_world->config.boundsMin.z);
		DrawQuad(backWallV1, backWallV2, backWallV3, backWallV4);

		// Draw the front wall
		Vec3 frontWallV1(m_world->config.boundsMin.x, 0.0f, m_world->config.boundsMax.z);
		Vec3 frontWallV2(m_world->config.boundsMin.x, 50.0f, m_world->config.boundsMax.z);
		Vec3 frontWallV3(m_world->config.boundsMax.x, 50.0f, m_world->config.boundsMax.z);
		Vec3 frontWallV4(m_world->config.boundsMax.x, 0.0f, m_world->config.boundsMax.z);
		DrawQuad(frontWallV1, frontWallV2, frontWallV3, frontWallV4);

		glEnable(GL_LIGHTING);
	}
}

void Application::DrawObjects()
{
	for (Entity object : m_world->activeEntities)
	{
		const Vec3& position = m_world->positions[object];
		const float diameter = m_world->radii[object] * 2.0f;
		const Vec3& color = m_world->colors[object];

		Vec3 finalColor;
		if (m_gridCellColouring)
		{
			size_t cellIndex = m_world->grid->CellToID(m_world->grid->WorldToCell(position));
			finalColor = m_world->grid->IndexToColor(cellIndex);
		}
		else
		{
			const Vec3& velocity = m_world->velocities[object];

			float t = velocity.sqrMagnitude() / 1600.0f;
			finalColor = color + (Vec3(1.0f) - color) * t;
		}

		glPushMatrix();
		glTranslatef(position.x, position.y, position.z);
		GLfloat diffuseMaterial[] = { finalColor.x, finalColor.y, finalColor.z, 1.0f };
		glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
		glScalef(diameter, diameter, diameter);
		glRotatef(-90, 1, 0, 0);
		glCallList(m_glutSphereList);
		glPopMatrix();
	}
}

void Application::DrawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4)
{
	glBegin(GL_QUADS);
	glVertex3f(v1.x, v1.y, v1.z);
	glVertex3f(v2.x, v2.y, v2.z);
	glVertex3f(v3.x, v3.y, v3.z);
	glVertex3f(v4.x, v4.y, v4.z);
	glEnd();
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
