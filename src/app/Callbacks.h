#pragma once

struct GLFWwindow;
class Application;

// callback functions for glfw to hook onto
namespace Callbacks
{
	void Init(GLFWwindow* window, Application* app);

	void Key(GLFWwindow* window, int key, int scancode, int action, int mods);
	void MouseButton(GLFWwindow* window, int button, int action, int mods);
	void CursorPosition(GLFWwindow* window, double x, double y);
}
