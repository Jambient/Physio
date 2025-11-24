#include <GL/glut.h>
#include <GL/freeglut.h>
#include <chrono>
#include <iostream>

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
#include "GlobalValues.h"
#include "MemoryTracker.h"

#include "TrackerMacros.h"

using namespace std::chrono;
GLuint sphereList = 0;

Application::Application(int argc, char* argv[])
{
	InitGL(argc, argv);

	world = new World();
	InitScene(MAX_OBJECTS / 2, MAX_OBJECTS / 2);

    camera = new Camera(Vec3(10.0f, 10.0f, 50.0f), Vec3(0.0f, 180.0f, 0.0f));
    applicationStartTime = steady_clock::now();
}

Application::~Application()
{
    //Profiler::Get()->WriteState("everything-20000.csv");

    delete world;
    delete camera;
}

void Application::Update()
{
    //Profiler::Get().SaveState();
    Profiler::Get().Reset();

    PROFILE_START("Physics");

    ImGuiIO& io = ImGui::GetIO();

    world->Update(io.DeltaTime);

    PROFILE_END(); // Physics

    Vec3 cameraForwardVector = camera->GetForwardVector();
    Vec3 cameraRightVector = camera->GetRightVector();
    Vec3 cameraUpVector = camera->GetUpVector();

    // update camera position based on input
    if (InputManager::IsKeyDown('w'))
        camera->OffsetPosition(cameraForwardVector);
    if (InputManager::IsKeyDown('s'))
        camera->OffsetPosition(-cameraForwardVector);
    if (InputManager::IsKeyDown('a'))
        camera->OffsetPosition(-cameraRightVector);
    if (InputManager::IsKeyDown('d'))
        camera->OffsetPosition(cameraRightVector);
    if (InputManager::IsKeyDown('e'))
        camera->OffsetPosition(cameraUpVector);
    if (InputManager::IsKeyDown('q'))
        camera->OffsetPosition(-cameraUpVector);

    //glutPostRedisplay();
}

void DrawProfileNode(ProfileNode* node) 
{
    if (!node) return;

    bool hasChildren = !node->children.empty();

    if (hasChildren)
    {
        if (ImGui::TreeNode((void*)node, "%s: %.2f ms", node->GetName().c_str(), node->GetTotalTime()))
        {
            for (auto& pair : node->children)
            {
                DrawProfileNode(pair.second.get());
            }

            ImGui::TreePop();
        }
    }
    else
    {
        ImGui::TreeNodeEx((void*)node,
            ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen,
            "%s: %.2f ms",
            node->GetName().c_str(), node->GetTotalTime());
    }
}

void Application::Display()
{
    PROFILE_START("Display");

    static auto frameStart = std::chrono::high_resolution_clock::now();
    auto frameStartNow = std::chrono::high_resolution_clock::now();

    auto now = steady_clock::now();
    const duration<float> runningTime = now - applicationStartTime;

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();
    ImGuiIO& io = ImGui::GetIO();

    ImGui::Begin("Application Stats");
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
    ImGui::Text("Total running time: %.3f s", runningTime.count());
    ImGui::End();

    ImGui::Begin("Profiler Stats");

    ProfileNode* root = Profiler::Get().GetRoot();
    if (root != nullptr)
    {
        DrawProfileNode(root);
    }

    ImGui::End();

    ImGui::Begin("Physics Settings");
    ImGui::SliderFloat("Grid Size", &GlobalValues::Physics::GridSize, 0.5f, 20.0f, "%.1f");
    ImGui::SliderInt("Velocity Iterations", &GlobalValues::Physics::VelocityIterations, 1, 20);
    ImGui::SliderInt("Position Iterations", &GlobalValues::Physics::PositionIterations, 0, 20);
    ImGui::SliderFloat("Position Correction Percentage", &GlobalValues::Physics::PositionCorrection, 0.0f, 1.0f, "%.2f");
    ImGui::SliderInt("Max Per Object Collisions", &GlobalValues::Physics::MaxPerObjectCollisions, 1, 100);
    ImGui::SliderInt("Build Collisions Thread Count", &GlobalValues::Physics::BuildCollisionsThreads, 1, 20);
    ImGui::SliderInt("Process Chunks Thread Count", &GlobalValues::Physics::ProcessChunksThreads, 1, 20);
    ImGui::SliderFloat("Gravity", &GlobalValues::Physics::Gravity, -50.0f, 0.0f, "%.2f");
    ImGui::End();

    ImGui::Begin("Rendering Settings");
    ImGui::Checkbox("Show Grid Cell Colours", &GlobalValues::Rendering::GridCellColouring);
    ImGui::Checkbox("Show Walls", &GlobalValues::Rendering::ShowWalls);
    ImGui::End();

    ImGui::Begin("Debug Values");
    ImGui::Text("Collision Count: %d", GlobalValues::Debug::CollisionCount);
    ImGui::Text("Duplicate Count: %d", GlobalValues::Debug::DuplicateCount);
    ImGui::End();

    ImGui::Begin("Scene");
    ImGui::SliderFloat("Minimum X", &GlobalValues::SceneBounds::Min.x, -100.0f, GlobalValues::SceneBounds::Max.x - 5.0f);
    ImGui::SliderFloat("Minimum Z", &GlobalValues::SceneBounds::Min.z, -100.0f, GlobalValues::SceneBounds::Max.z - 5.0f);
    ImGui::SliderFloat("Maximum X", &GlobalValues::SceneBounds::Max.x, GlobalValues::SceneBounds::Min.x + 5.0f, 100.0f);
    ImGui::SliderFloat("Maximum Z", &GlobalValues::SceneBounds::Max.z, GlobalValues::SceneBounds::Min.z + 5.0f, 100.0f);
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
        memoryTracker.CalculateTopAllocations();
    }
    if (GlobalValues::MemoryTracking::SortedAllocationTotals.size() > 0)
    {
        size_t displayCount = std::min<size_t>(10, GlobalValues::MemoryTracking::SortedAllocationTotals.size());

        if (ImGui::BeginTable("TopFiles", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            ImGui::TableSetupColumn("File");
            ImGui::TableSetupColumn("Total Bytes");
            ImGui::TableHeadersRow();

            for (size_t i = 0; i < displayCount; i++)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%s", GlobalValues::MemoryTracking::SortedAllocationTotals[i].first.c_str());
                ImGui::TableSetColumnIndex(1); ImGui::Text("%.2f KB", GlobalValues::MemoryTracking::SortedAllocationTotals[i].second / 1024.0f);
            }

            ImGui::EndTable();
        }

    }
#else
    ImGui::Text("Memory tracking is disabled in release builds");
#endif

    ImGui::End();

    ImGui::Render();

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glLoadIdentity();

	//gluLookAt(10, 10, 50, 10, 0, 0, 0, 1, 0);
    camera->Update();

    if (GlobalValues::Rendering::ShowWalls)
    {
        glDisable(GL_LIGHTING);

        //Draw the side wall
        GLfloat diffuseMaterial[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
        glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color

        // Draw the left side wall
        Vec3 leftSideWallV1(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 leftSideWallV2(GlobalValues::SceneBounds::Min.x, 50.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 leftSideWallV3(GlobalValues::SceneBounds::Min.x, 50.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 leftSideWallV4(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Max.z);
        drawQuad(leftSideWallV1, leftSideWallV2, leftSideWallV3, leftSideWallV4);

        // Draw the right side wall
        Vec3 rightSideWallV1(GlobalValues::SceneBounds::Max.x, 0.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 rightSideWallV2(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 rightSideWallV3(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 rightSideWallV4(GlobalValues::SceneBounds::Max.x, 0.0f, GlobalValues::SceneBounds::Min.z);
        drawQuad(rightSideWallV1, rightSideWallV2, rightSideWallV3, rightSideWallV4);

        // Draw the back wall
        Vec3 backWallV1(GlobalValues::SceneBounds::Max.x, 0.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 backWallV2(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 backWallV3(GlobalValues::SceneBounds::Min.x, 50.0f, GlobalValues::SceneBounds::Min.z);
        Vec3 backWallV4(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Min.z);
        drawQuad(backWallV1, backWallV2, backWallV3, backWallV4);

        // Draw the front wall
        Vec3 frontWallV1(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 frontWallV2(GlobalValues::SceneBounds::Min.x, 50.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 frontWallV3(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Max.z);
        Vec3 frontWallV4(GlobalValues::SceneBounds::Max.x, 0.0f, GlobalValues::SceneBounds::Max.z);
        drawQuad(frontWallV1, frontWallV2, frontWallV3, frontWallV4);

        glEnable(GL_LIGHTING);
    }

    for (Entity object : world->activeEntities)
    {
        world->colors[object] = Vec3(0.1f, 0.1f, 1.0f);
    }

    for (uint64_t pair : GlobalValues::Debug::Duplicates)
    {
        Entity a = pair >> 32;
        Entity b = pair & 0xFFFFFFFFull;
        if (a == b)
        {
            throw std::runtime_error("");
        }

        world->colors[a] = Vec3(1.0f, 1.0f, 1.0f);
        world->colors[b] = Vec3(1.0f, 1.0f, 1.0f);
    }

    for (Entity object : world->activeEntities)
    {
        const Vec3& position = world->positions[object];
        //const Vec3& color = world->colors[object];
        const Vec3& size = world->sizes[object];
        const GeometryType geometry = world->geometries[object];

        //if (color.x == 1.0f) continue;

        Vec3 color;
        if (GlobalValues::Rendering::GridCellColouring)
        {
            size_t cellIndex = world->grid->CellToID(world->grid->WorldToCell(position));
            color = world->grid->IndexToColor(cellIndex);
        }
        else
        {
            const Vec3& velocity = world->velocities[object];

            float t = velocity.magnitude() / 40.0f;
            color = Vec3(0.1f + 0.9f * t, 0.1f + 0.9f * t, 1.0f);
        }

        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        GLfloat diffuseMaterial[] = { color.x, color.y, color.z, 1.0f };
        glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
        glScalef(size.x, size.y, size.z);
        glRotatef(-90, 1, 0, 0);
        
        glCallList(sphereList);

        /*switch (geometry)
        {
        case GeometryType::BOX:
            glutSolidCube(1.0);
            break;
        case GeometryType::SPHERE:
            glutSolidSphere(size.x * 0.5f, 5, 5);
            break;
        default:
            break;
        }*/

        glPopMatrix();
    }

    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

	glFlush();
	glutSwapBuffers();

    PROFILE_END(); // Display

    auto frameEnd = std::chrono::high_resolution_clock::now();
    double frameMS = std::chrono::duration<double, std::milli>(frameEnd - frameStartNow).count();
    //std::cout << "Rendering: " << frameMS << " ms\n";
}

void Application::Idle()
{
    PROFILE_START("Update");
    Update();
    PROFILE_END(); // Update

    glutPostRedisplay();
}

void Application::KeyboardDown(unsigned char key, int x, int y)
{
    InputManager::OnKeyboardDown(key);

    if (key == ' ')
    {
        for (Entity entity : world->activeEntities)
        {
            world->velocities[entity].y += 10.0f;
        }
    }
    
    if (key == 'y')
    {
        for (Entity entity : world->activeEntities)
        {
            world->velocities[entity].z += 10.0f;
        }
    }

    if (key == 'u')
    {
        for (Entity entity : world->activeEntities)
        {
            world->velocities[entity].x -= 10.0f;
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
        lockedMousePosition.x = x + glutGet(GLUT_WINDOW_X);
        lockedMousePosition.y = y + glutGet(GLUT_WINDOW_Y);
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
        IVec3 mouseOffset = currentMousePosition - lockedMousePosition;

        camera->OffsetRotation(Vec3((float)mouseOffset.y, (float)(-mouseOffset.x), 0.0f) * 0.01f);

        // relock the cursor
        SetCursorPos(lockedMousePosition.x, lockedMousePosition.y);
    }
}

void Application::InitGL(int argc, char* argv[])
{
	Callbacks::Init(this);
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(1920, 1080);
	glutCreateWindow("Simple Physics Simulation");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    sphereList = glGenLists(1);
    glNewList(sphereList, GL_COMPILE);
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

void Application::InitScene(int boxCount, int sphereCount)
{
	for (int i = 0; i < boxCount + sphereCount; i++)
    {
        Vec3 position = Vec3(
            RAND_RANGE(-5.0f, 25.0f),
            RAND_RANGE(5.0f, 15.0f),
            RAND_RANGE(-5.0f, 25.0f)
        );
        //Vec3 size = Vec3(RAND_RANGE(1.0f, 3.0f));
        Vec3 size = Vec3(1.0f);
        Vec3 velocity = Vec3(RAND_RANGE(-1.0f, 1.0f), 0.0f, 0.0f);
        //Vec3 color = Vec3(RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f));
        Vec3 color = Vec3(0.1f, 0.1f, 1.0f);
        //GeometryType geometry = (i < boxCount) ? GeometryType::BOX : GeometryType::SPHERE;
        GeometryType geometry = GeometryType::SPHERE;

        world->CreateEntity(position, size, velocity, color, geometry);
    }
}

void Application::drawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4)
{
    glBegin(GL_QUADS);
    glVertex3f(v1.x, v1.y, v1.z);
    glVertex3f(v2.x, v2.y, v2.z);
    glVertex3f(v3.x, v3.y, v3.z);
    glVertex3f(v4.x, v4.y, v4.z);
    glEnd();
}
