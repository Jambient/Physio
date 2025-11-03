//#include <stdlib.h>
//#include <list>
//#include <iostream>
//#include <ctimed>
//
//#include "globals.h"
//#include "Vec3.h"
//#include "ColliderObject.h"
//#include "Box.h"
//#include "Sphere.h"
//#include "optick.h"
//#include "MemoryManager.h"
//#include "World.h"
//#include "Camera.h"
//
//using namespace std::chrono;
//
//// these is where the camera is, where it is looking and the bounds of the continaing box. You shouldn't need to alter these
//
//#define LOOKAT_X 10
//#define LOOKAT_Y 10
//#define LOOKAT_Z 50
//
//#define LOOKDIR_X 10
//#define LOOKDIR_Y 0
//#define LOOKDIR_Z 0
//
//World* world;
//Camera* camera;
//glm::ivec2 lockedMousePosition;
//
//void initScene(int boxCount, int sphereCount) {
//    for (int i = 0; i < boxCount + sphereCount; i++)
//    {
//        Vec3 position = Vec3(
//            RAND_RANGE(0.0f, 20.0f),
//            RAND_RANGE(10.0f, 11.0f),
//            RAND_RANGE(0.0f, 20.0f)
//        );
//        Vec3 size = Vec3(1.0f);
//        Vec3 velocity = Vec3(RAND_RANGE(-1.0f, 1.0f), 0.0f, 0.0f);
//        Vec3 color = Vec3(RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f), RAND_RANGE(0.0f, 1.0f));
//        GeometryType geometry = (i < boxCount) ? GeometryType::BOX : GeometryType::SPHERE;
//
//        world->CreateEntity(position, size, velocity, color, geometry);
//    }
//}
//
//// a ray which is used to tap (by default, remove) a box - see the 'mouse' function for how this is used.
//bool rayBoxIntersection(const Vec3& rayOrigin, const Vec3& rayDirection, const ColliderObject* box) {
//    float tMin = (box->position.x - box->size.x / 2.0f - rayOrigin.x) / rayDirection.x;
//    float tMax = (box->position.x + box->size.x / 2.0f - rayOrigin.x) / rayDirection.x;
//
//    if (tMin > tMax) std::swap(tMin, tMax);
//
//    float tyMin = (box->position.y - box->size.y / 2.0f - rayOrigin.y) / rayDirection.y;
//    float tyMax = (box->position.y + box->size.y / 2.0f - rayOrigin.y) / rayDirection.y;
//
//    if (tyMin > tyMax) std::swap(tyMin, tyMax);
//
//    if ((tMin > tyMax) || (tyMin > tMax))
//        return false;
//
//    if (tyMin > tMin)
//        tMin = tyMin;
//
//    if (tyMax < tMax)
//        tMax = tyMax;
//
//    float tzMin = (box->position.z - box->size.z / 2.0f - rayOrigin.z) / rayDirection.z;
//    float tzMax = (box->position.z + box->size.z / 2.0f - rayOrigin.z) / rayDirection.z;
//
//    if (tzMin > tzMax) std::swap(tzMin, tzMax);
//
//    if ((tMin > tzMax) || (tzMin > tMax))
//        return false;
//
//    return true;
//}
//
//// used in the 'mouse' tap function to convert a screen point to a point in the world
//Vec3 screenToWorld(int x, int y) {
//    GLint viewport[4];
//    GLdouble modelview[16];
//    GLdouble projection[16];
//    GLfloat winX, winY, winZ;
//    GLdouble posX, posY, posZ;
//
//    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
//    glGetDoublev(GL_PROJECTION_MATRIX, projection);
//    glGetIntegerv(GL_VIEWPORT, viewport);
//
//    winX = (float)x;
//    winY = (float)viewport[3] - (float)y;
//    glReadPixels(x, int(winY), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);
//
//    gluUnProject(winX, winY, winZ, modelview, projection, viewport, &posX, &posY, &posZ);
//
//    return Vec3((float)posX, (float)posY, (float)posZ);
//}
//
//
//
//
//// update the physics: gravity, collision test, collision resolution
//void updatePhysics(const float deltaTime) {
//    
//    // todo for the assessment - use a thread for each sub region
//    // for example, assuming we have two regions:
//    // from 'colliders' create two separate lists
//    // empty each list (from previous frame) and work out which collidable object is in which region, 
//    //  and add the pointer to that region's list.
//    // Then, run two threads with the code below (changing 'colliders' to be the region's list)
//
//    /*for (ColliderObject* box : colliders) { 
//        
//        box->update(&colliders, deltaTime);
//        
//    }*/
//
//    //world->Update(deltaTime);
//}
//
//// draw the sides of the containing area
//void drawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4) {
//    
//    glBegin(GL_QUADS);
//    glVertex3f(v1.x, v1.y, v1.z);
//    glVertex3f(v2.x, v2.y, v2.z);
//    glVertex3f(v3.x, v3.y, v3.z);
//    glVertex3f(v4.x, v4.y, v4.z);
//    glEnd();
//}
//
//// draw the entire scene
//void drawScene() {
//    OPTICK_FRAME("drawScene");
//
//    // Draw the side wall
//    GLfloat diffuseMaterial[] = {0.2f, 0.2f, 0.2f, 1.0f};
//    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
//
//    // Draw the left side wall
//    glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
//    Vec3 leftSideWallV1(minX, 0.0f, maxZ);
//    Vec3 leftSideWallV2(minX, 50.0f, maxZ);
//    Vec3 leftSideWallV3(minX, 50.0f, minZ);
//    Vec3 leftSideWallV4(minX, 0.0f, minZ);
//    drawQuad(leftSideWallV1, leftSideWallV2, leftSideWallV3, leftSideWallV4);
//
//    // Draw the right side wall
//    glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
//    Vec3 rightSideWallV1(maxX, 0.0f, maxZ);
//    Vec3 rightSideWallV2(maxX, 50.0f, maxZ);
//    Vec3 rightSideWallV3(maxX, 50.0f, minZ);
//    Vec3 rightSideWallV4(maxX, 0.0f, minZ);
//    drawQuad(rightSideWallV1, rightSideWallV2, rightSideWallV3, rightSideWallV4);
//
//
//    // Draw the back wall
//    glColor3f(0.5f, 0.5f, 0.5f); // Set the wall color
//    Vec3 backWallV1(minX, 0.0f, minZ);
//    Vec3 backWallV2(minX, 50.0f, minZ);
//    Vec3 backWallV3(maxX, 50.0f, minZ);
//    Vec3 backWallV4(maxX, 0.0f, minZ);
//    drawQuad(backWallV1, backWallV2, backWallV3, backWallV4);
//
//    Vec3 minPos = world->grid->m_min;
//    Vec3 maxPos = minPos + world->grid->m_worldSize;
//    float cellSize = world->grid->m_cellSize;
//
//    for (int posZ = minPos.z; posZ <= maxPos.z; posZ += cellSize)
//    {
//        for (int posY = minPos.y; posY <= maxPos.y; posY += cellSize)
//        {
//            for (int posX = minPos.x; posX <= maxPos.x; posX += cellSize)
//            {
//                glPushMatrix();
//                glTranslatef(posX + cellSize * 0.5f, posY + cellSize * 0.5f, posZ + cellSize * 0.5f);
//
//                size_t cellIndex = world->grid->CellToID(world->grid->WorldToCell(Vec3(posX, posY, posZ)));
//                Vec3 color = world->grid->IndexToColor(cellIndex);
//                GLfloat diffuseMaterial[] = { color.x, color.y, color.z, 1.0f };
//                glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
//
//                glScalef(cellSize, cellSize, cellSize);
//
//                glutWireCube(1.0);
//
//                glPopMatrix();
//            }
//        }
//    }
//
//    for (Entity object = 0; object < MAX_OBJECTS; object++) 
//    {
//        const Vec3& position = world->positions[object];
//        //const Vec3& color = world->colors[object];
//        const Vec3& size = world->sizes[object];
//        const GeometryType geometry = world->geometries[object];
//
//        size_t cellIndex = world->grid->CellToID(world->grid->WorldToCell(position));
//        Vec3 color = world->grid->IndexToColor(cellIndex);
//
//        glPushMatrix();
//        glTranslatef(position.x, position.y, position.z);
//        GLfloat diffuseMaterial[] = { color.x, color.y, color.z, 1.0f };
//        glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuseMaterial);
//        glScalef(size.x, size.y, size.z);
//        glRotatef(-90, 1, 0, 0);
//        
//        switch (geometry)
//        {
//        case GeometryType::BOX:
//            glutSolidCube(1.0);
//            break;
//        case GeometryType::SPHERE:
//            glutSolidSphere(0.5, 5, 5);
//            break;
//        default:
//            break;
//        }
//
//        glPopMatrix();
//    }
//}
//
//// called by GLUT - displays the scene
//void display() {
//    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
//    glLoadIdentity();
//
//    /*gluLookAt(LOOKAT_X, LOOKAT_Y, LOOKAT_Z, LOOKDIR_X, LOOKDIR_Y, LOOKDIR_Z, 0, 1, 0);*/
//
//    // get camera vectors
//    glm::vec3 cameraForwardVector = camera->GetForwardVector();
//    glm::vec3 cameraRightVector = camera->GetRightVector();
//    glm::vec3 cameraUpVector = camera->GetUpVector();
//
//    // update camera position based on input
//    if (GetKeyState('w') & 0x8000)
//        camera->OffsetPosition(cameraForwardVector);
//    if (GetKeyState('s') & 0x8000)
//        camera->OffsetPosition(-cameraForwardVector);
//    if (GetKeyState('a') & 0x8000)
//        camera->OffsetPosition(-cameraRightVector);
//    if (GetKeyState('d') & 0x8000)
//        camera->OffsetPosition(cameraRightVector);
//    if (GetKeyState('e') & 0x8000)
//        camera->OffsetPosition(cameraUpVector);
//    if (GetKeyState('q') & 0x8000)
//        camera->OffsetPosition(-cameraUpVector);
//
//    camera->Update();
//
//    drawScene();
//
//    glutSwapBuffers();
//}
//
//// called by GLUT when the cpu is idle - has a timer function you can use for FPS, and updates the physics
//// see https://www.opengl.org/resources/libraries/glut/spec3/node63.html#:~:text=glutIdleFunc
//// NOTE this may be capped at 60 fps as we are using glutPostRedisplay(). If you want it to go higher than this, maybe a thread will help here. 
//void idle() {
//    static auto last = steady_clock::now();
//    auto old = last;
//    last = steady_clock::now();
//    const duration<float> frameTime = last - old;
//    float deltaTime = frameTime.count();
//
//    updatePhysics(deltaTime);
//
//    // tell glut to draw - note this will cap this function at 60 fps
//    glutPostRedisplay();
//}
//
//// called the mouse button is tapped
//void mouse(int button, int state, int x, int y) {
//    //if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
//    //    // Get the camera position and direction
//    //    Vec3 cameraPosition(LOOKAT_X, LOOKAT_Y, LOOKAT_Z); // Replace with your actual camera position
//    //    Vec3 cameraDirection(LOOKDIR_X, LOOKDIR_Y, LOOKDIR_Z); // Replace with your actual camera direction
//
//    //    // Get the world coordinates of the clicked point
//    //    Vec3 clickedWorldPos = screenToWorld(x, y);
//
//    //    // Calculate the ray direction from the camera position to the clicked point
//    //    Vec3 rayDirection = (clickedWorldPos - cameraPosition).normalized();
//
//    //    // Perform a ray-box intersection test and remove the clicked box
//    //    bool clickedBoxOK = false;
//    //    float minIntersectionDistance = std::numeric_limits<float>::max();
//
//    //    //for (ColliderObject* box : colliders) {
//    //    //    if (rayBoxIntersection(cameraPosition, rayDirection, box)) {
//    //    //        // Calculate the distance between the camera and the intersected box
//    //    //        Vec3 diff = box->position - cameraPosition;
//    //    //        float distance = diff.magnitude();
//
//    //    //        // Update the clicked box index if this box is closer to the camera
//    //    //        if (distance < minIntersectionDistance) {
//    //    //            clickedBoxOK = true;
//    //    //            minIntersectionDistance = distance;
//    //    //        }
//    //    //    }
//    //    //}
//
//    //    // Remove the clicked box if any
//    //    if (clickedBoxOK != false) {
//    //        // TODO
//    //        //colliders.erase(colliders.begin() + clickedBoxIndex);
//    //    }
//    //}
//
//    if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN)
//    {
//        glm::ivec2 currentMousePosition = glm::vec2(x + glutGet(GLUT_WINDOW_X), y + glutGet(GLUT_WINDOW_Y));
//        glm::ivec2 mouseOffset = currentMousePosition - lockedMousePosition;
//
//        camera->OffsetRotation(glm::vec3(mouseOffset.y, -mouseOffset.x, 0.0f) * 0.01f);
//
//        // relock the cursor
//        SetCursorPos(lockedMousePosition.x, lockedMousePosition.y);
//    }
//}
//
//// called when the keyboard is used
//void keyboard(unsigned char key, int x, int y) {
//    const float impulseMagnitude = 20.0f; // Upward impulse magnitude
//
//    if (key == ' ') { // Spacebar key
//        /*for (ColliderObject* box : colliders) {
//            box->velocity.y += impulseMagnitude;
//        }*/
//    }
//    else if (key == '1') { // 1
//
//        std::cout << "Memory used" << std::endl;
//    }
//}

#include <cstdlib>
#include <chrono>
#include <GL/glut.h>
#include <GL/freeglut.h>
#include "Physio.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"

Physio* g_game;

// the main function. 
int main(int argc, char* argv[]) 
{
    srand((unsigned int)time(NULL));

    g_game = new Physio(argc, argv);

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutMainLoop();

    delete g_game;

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();

    return 0;
}
