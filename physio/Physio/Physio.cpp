#include "Physio.h"
#include "Callbacks.h"
#include "globals.h"
#include "World.h"
#include "InputManager.h"
#include "Camera.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include "Profiler.h"
#include "GlobalSettings.h"

#include <GL/glut.h>
#include <GL/freeglut.h>
#include <chrono>
#include <iostream>

using namespace std::chrono;
GLuint sphereList = 0;

Physio::Physio(int argc, char* argv[])
{
	InitGL(argc, argv);

	world = new World();
	InitScene(MAX_OBJECTS / 2, MAX_OBJECTS / 2);

    camera = new Camera(glm::vec3(10.0f, 10.0f, 50.0f), glm::vec3(0.0f, 180.0f, 0.0f));
}

Physio::~Physio()
{
    //Profiler::Get()->WriteState();

    delete world;
    delete camera;
}

void Physio::Update()
{
    Profiler::Get()->SaveState();
    Profiler::Get()->Reset();

    PROFILE_START("Physics");

    ImGuiIO& io = ImGui::GetIO();

    world->Update(io.DeltaTime);

    PROFILE_END(); // Physics

    glm::vec3 cameraForwardVector = camera->GetForwardVector();
    glm::vec3 cameraRightVector = camera->GetRightVector();
    glm::vec3 cameraUpVector = camera->GetUpVector();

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

void ShowMemoryGrid(const std::vector<bool>& blockUsed, int blocksPerRow = 32) {
    ImGui::Begin("Memory Grid");

    const float cellSize = 12.0f;  // pixel size of each block
    const int totalBlocks = static_cast<int>(blockUsed.size());
    const int rows = (totalBlocks + blocksPerRow - 1) / blocksPerRow;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 origin = ImGui::GetCursorScreenPos();

    // Draw each block
    for (int i = 0; i < totalBlocks; i++) {
        int row = i / blocksPerRow;
        int col = i % blocksPerRow;
        ImVec2 min = ImVec2(origin.x + col * cellSize, origin.y + row * cellSize);
        ImVec2 max = ImVec2(min.x + cellSize, min.y + cellSize);

        // Color logic
        ImU32 color = blockUsed[i] ? IM_COL32(240, 100, 100, 255)   // allocated = red
            : IM_COL32(60, 160, 80, 255);    // free = green

        draw_list->AddRectFilled(min, max, color);
    }

    // Make sure ImGui layout accounts for grid size
    ImGui::Dummy(ImVec2(blocksPerRow * cellSize, rows * cellSize));

    // Optional: Legend
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.94f, 0.39f, 0.39f, 1.0f), "■ Allocated");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.24f, 0.63f, 0.31f, 1.0f), "■ Free");

    ImGui::End();
}

void Physio::Display()
{
    PROFILE_START("Display");

    static auto frameStart = std::chrono::high_resolution_clock::now();
    auto frameStartNow = std::chrono::high_resolution_clock::now();

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();
    ImGuiIO& io = ImGui::GetIO();

    ImGui::Begin("Application Stats");
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
    ImGui::End();

    ImGui::Begin("Profiler Stats");

    ProfileNode* root = Profiler::Get()->GetRoot();
    if (root != nullptr)
    {
        DrawProfileNode(root);
    }

    ImGui::End();

    ImGui::Begin("Physics Settings");
    ImGui::SliderFloat("Grid Size", &GlobalSettings::PhysicsGridSize, 0.5f, 20.0f, "%.1f");
    ImGui::SliderScalar("Velocity Iterations", 
        ImGuiDataType_U8, &GlobalSettings::PhysicsVelocityIterations, 
        &GlobalSettings::PhysicsVelocityIterationsMinimum, &GlobalSettings::PhysicsVelocityIterationsMaximum);
    ImGui::SliderScalar("Position Iterations",
        ImGuiDataType_U8, &GlobalSettings::PhysicsPositionIterations,
        &GlobalSettings::PhysicsPositionIterationsMinimum, &GlobalSettings::PhysicsPositionIterationsMaximum);
    ImGui::SliderFloat("Position Correction Percentage", &GlobalSettings::PhysicsPositionCorrection, 0.0f, 1.0f, "%.2f");
    ImGui::SliderInt("Max Per Object Collisions", &GlobalSettings::PhysicsMaxCollisionCount, 1, 100);
    ImGui::SliderInt("Build Collisions Thread Count", &GlobalSettings::BuildCollisionsThreadCount, 1, 20);
    ImGui::SliderInt("Process Chunks Thread Count", &GlobalSettings::ProcessChunksThreadCount, 1, 20);
    ImGui::SliderFloat("Gravity", &GlobalSettings::PhysicsGravity, -50.0f, 0.0f, "%.2f");
    ImGui::End();

    ImGui::Begin("Rendering Settings");
    ImGui::Checkbox("Show Cell Colours", &GlobalSettings::CellIndexColouring);
    ImGui::Checkbox("Render Walls", &GlobalSettings::RenderWalls);
    ImGui::End();

    //std::vector<bool> memoryBlocks(1024);
    //for (int i = 0; i < memoryBlocks.size(); i++)
    //    memoryBlocks[i] = (rand() % 5 == 0); // Randomly mark 20% as used
    //ShowMemoryGrid(memoryBlocks, 32);

    ImGui::Render();

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glLoadIdentity();

	//gluLookAt(10, 10, 50, 10, 0, 0, 0, 1, 0);
    camera->Update();

    if (GlobalSettings::RenderWalls)
    {
        glDisable(GL_LIGHTING);

        //Draw the side wall
        GLfloat diffuseMaterial[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);

        // Draw the left side wall
        glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
        Vec3 leftSideWallV1(minX, 0.0f, minZ);
        Vec3 leftSideWallV2(minX, 50.0f, minZ);
        Vec3 leftSideWallV3(minX, 50.0f, maxZ);
        Vec3 leftSideWallV4(minX, 0.0f, maxZ);
        drawQuad(leftSideWallV1, leftSideWallV2, leftSideWallV3, leftSideWallV4);

        // Draw the right side wall
        glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
        Vec3 rightSideWallV1(maxX, 0.0f, maxZ);
        Vec3 rightSideWallV2(maxX, 50.0f, maxZ);
        Vec3 rightSideWallV3(maxX, 50.0f, minZ);
        Vec3 rightSideWallV4(maxX, 0.0f, minZ);
        drawQuad(rightSideWallV1, rightSideWallV2, rightSideWallV3, rightSideWallV4);


        // Draw the back wall
        glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
        Vec3 backWallV1(maxX, 0.0f, minZ);
        Vec3 backWallV2(maxX, 50.0f, minZ);
        Vec3 backWallV3(minX, 50.0f, minZ);
        Vec3 backWallV4(minX, 0.0f, minZ);
        drawQuad(backWallV1, backWallV2, backWallV3, backWallV4);

        glEnable(GL_LIGHTING);
    }

    Vec3 minPos = world->grid->m_min;
    Vec3 maxPos = minPos + world->grid->m_worldSize;
    float cellSize = world->grid->m_cellSize;

    /*glDisable(GL_LIGHTING);

    for (int posZ = minPos.z; posZ <= maxPos.z; posZ += cellSize)
    {
        for (int posY = minPos.y; posY <= maxPos.y; posY += cellSize)
        {
            for (int posX = minPos.x; posX <= maxPos.x; posX += cellSize)
            {
                glPushMatrix();
                glTranslatef(posX + cellSize * 0.5f, posY + cellSize * 0.5f, posZ + cellSize * 0.5f);

                size_t cellIndex = world->grid->CellToID(world->grid->WorldToCell(Vec3(posX, posY, posZ)));
                Vec3 color = world->grid->IndexToColor(cellIndex);
                GLfloat diffuseMaterial[] = { 1.0f, 1.0f, 1.0f, 1.0f };
                glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);

                glColor3f(1.0f, 1.0f, 1.0f);

                glScalef(cellSize, cellSize, cellSize);

                glutWireCube(1.0);

                glPopMatrix();
            }
        }
    }

    glEnable(GL_LIGHTING);*/

    for (Entity object = 0; object < MAX_OBJECTS; object++) 
    {
        const Vec3& position = world->positions[object];
        //const Vec3& color = world->colors[object];
        const Vec3& size = world->sizes[object];
        const GeometryType geometry = world->geometries[object];

        Vec3 color;
        if (GlobalSettings::CellIndexColouring)
        {
            /*size_t cellIndex = world->grid->CellToID(world->grid->WorldToCell(position));
            color = world->grid->IndexToColor(cellIndex);*/;
            const Vec3& halfSize = size * 0.5f;

            const IVec3 minCell = world->grid->WorldToCell(position - halfSize);
            const IVec3 maxCell = world->grid->WorldToCell(position + halfSize);

            Vec3 totalColor;
            float count = 0;

            for (int x = minCell.x; x <= maxCell.x; ++x)
            {
                for (int y = minCell.y; y <= maxCell.y; ++y)
                {
                    for (int z = minCell.z; z <= maxCell.z; ++z)
                    {
                        IVec3 cellPos(x, y, z);
                        if (!world->grid->InBounds(cellPos))
                            continue;

                        size_t cellID = world->grid->CellToID(cellPos);
                        totalColor += world->grid->IndexToColor(cellID);
                        count++;
                    }
                }
            }

            color = totalColor / count;
        }
        else
        {
            /*const Vec3& velocity = world->velocities[object];

            float t = velocity.magnitude() / 40.0f;
            color = Vec3(0.1f + 0.9 * t, 0.1f + 0.9f * t, 1.0f);*/

            float t = world->heats[object] / 20.0f;
            color = Vec3(0.1f + 0.9 * t, 0.1f + 0.2f * t, 0.1f);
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

void Physio::Idle()
{
    PROFILE_START("Update");
    Update();
    PROFILE_END(); // Update

    glutPostRedisplay();
}

void Physio::KeyboardDown(unsigned char key, int x, int y)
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

void Physio::KeyboardUp(unsigned char key, int x, int y)
{
    InputManager::OnKeyboardUp(key);
}

void Physio::KeyboardSpecialDown(int key, int x, int y)
{
    InputManager::OnKeyboardSpecialDown(key);
}

void Physio::KeyboardSpecialUp(int key, int x, int y)
{
    InputManager::OnKeyboardSpecialUp(key);
}

void Physio::Mouse(int button, int state, int x, int y)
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

void Physio::Motion(int x, int y)
{
    // when the right mouse button is down, rotate the camera based on mouse movement
    if (InputManager::IsMouseButtonDown(GLUT_RIGHT_BUTTON))
    {
        glm::ivec2 currentMousePosition = glm::vec2(x + glutGet(GLUT_WINDOW_X), y + glutGet(GLUT_WINDOW_Y));
        glm::ivec2 mouseOffset = currentMousePosition - lockedMousePosition;

        camera->OffsetRotation(glm::vec3(mouseOffset.y, -mouseOffset.x, 0.0f) * 0.01f);

        // relock the cursor
        SetCursorPos(lockedMousePosition.x, lockedMousePosition.y);
    }
}

void Physio::InitGL(int argc, char* argv[])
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

void Physio::InitScene(int boxCount, int sphereCount)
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
        Vec3 color = Vec3(RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f));
        //GeometryType geometry = (i < boxCount) ? GeometryType::BOX : GeometryType::SPHERE;
        GeometryType geometry = GeometryType::SPHERE;

        world->CreateEntity(position, size, velocity, color, geometry);
    }
}

void Physio::drawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4)
{
    glBegin(GL_QUADS);
    glVertex3f(v1.x, v1.y, v1.z);
    glVertex3f(v2.x, v2.y, v2.z);
    glVertex3f(v3.x, v3.y, v3.z);
    glVertex3f(v4.x, v4.y, v4.z);
    glEnd();
}
