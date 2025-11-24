#include <chrono>
#include <GL/glut.h>
#include <GL/freeglut.h>
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"

#include "Application.h"
#include "TrackerMacros.h"

Application* g_app;

// the main function. 
int main(int argc, char* argv[]) 
{
    srand((unsigned int)time(NULL));

    g_app = new Application(argc, argv);

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutMainLoop();

    delete g_app;

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();

    return 0;
}
