#include "Callbacks.h"
#include "Physio.h"
#include "GL/freeglut.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include <iostream>

namespace Callbacks
{
	namespace
	{
		Physio* app = nullptr;
	}

	void Init(Physio* _app)
	{
		app = _app;
	}

	void Display()
	{
		if (app != nullptr) {
			app->Display();
		}
	}

	void Timer(int preferredRefresh)
	{
		/*int updateTime = glutGet(GLUT_ELAPSED_TIME);
		app->Update();
		updateTime = glutGet(GLUT_ELAPSED_TIME) - updateTime;
		std::cout << updateTime << "\n";
		glutTimerFunc(preferredRefresh - updateTime, Callbacks::Timer, preferredRefresh);*/
	}

	void KeyboardDown(unsigned char key, int x, int y)
	{
		ImGui_ImplGLUT_KeyboardFunc(key, x, y);

		ImGuiIO& io = ImGui::GetIO();
		if (!io.WantCaptureKeyboard)
		{
			app->KeyboardDown(key, x, y);
		}
	}

	void KeyboardUp(unsigned char key, int x, int y)
	{
		ImGui_ImplGLUT_KeyboardUpFunc(key, x, y);
		app->KeyboardUp(key, x, y);
	}

	void KeyboardSpecialDown(int key, int x, int y)
	{
		ImGui_ImplGLUT_SpecialFunc(key, x, y);

		ImGuiIO& io = ImGui::GetIO();
		if (!io.WantCaptureKeyboard)
		{
			app->KeyboardSpecialDown(key, x, y);
		}
	}

	void KeyboardSpecialUp(int key, int x, int y)
	{
		ImGui_ImplGLUT_SpecialUpFunc(key, x, y);
		app->KeyboardSpecialUp(key, x, y);
	}

	void Mouse(int button, int state, int x, int y)
	{
		ImGui_ImplGLUT_MouseFunc(button, state, x, y);

		ImGuiIO& io = ImGui::GetIO();
		if (!io.WantCaptureMouse)
		{
			app->Mouse(button, state, x, y);
		}
	}

	void Motion(int x, int y)
	{
		ImGui_ImplGLUT_MotionFunc(x, y);

		ImGuiIO& io = ImGui::GetIO();
		if (!io.WantCaptureMouse)
		{
			app->Motion(x, y);
		}
	}
}