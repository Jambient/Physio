#include <chrono>
#include <GL/glut.h>
#include <GL/freeglut.h>
#include "Physio.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include "MemoryManager.h"

//#include <memory_resource>
//
//class arena_allocator : public std::pmr::memory_resource
//{
//
//};
//
//arena_allocator myArena;
//std::pmr::vector<char> myVec = std::pmr::vector<char>{ &myArena };
//std::queue<int, std::pmr::deque<int>>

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
