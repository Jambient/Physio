#include "Callbacks.h"
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "Application.h"

#include "TrackerMacros.h"

namespace Callbacks
{
	namespace
	{
		Application* GetApp(GLFWwindow* window)
		{
			return static_cast<Application*>(glfwGetWindowUserPointer(window));
		}
	}

	void Init(GLFWwindow* window, Application* app)
	{
		glfwSetWindowUserPointer(window, app);
		glfwSetKeyCallback(window, Key);
		glfwSetMouseButtonCallback(window, MouseButton);
		glfwSetCursorPosCallback(window, CursorPosition);
	}

	void Key(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		if (!ImGui::GetIO().WantCaptureKeyboard)
		{
			GetApp(window)->OnKey(key, action);
		}
	}

	void MouseButton(GLFWwindow* window, int button, int action, int mods)
	{
		if (action == GLFW_RELEASE || !ImGui::GetIO().WantCaptureMouse)
		{
			GetApp(window)->OnMouseButton(button, action);
		}
	}

	void CursorPosition(GLFWwindow* window, double x, double y)
	{
		GetApp(window)->OnCursorMove(x, y);
	}
}
