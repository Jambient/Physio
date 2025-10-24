#include "Callbacks.h"
#include "Physio.h"
#include "GL/freeglut.h"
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
		app->KeyboardDown(key, x, y);
	}

	void KeyboardUp(unsigned char key, int x, int y)
	{
		app->KeyboardUp(key, x, y);
	}

	void KeyboardSpecialDown(int key, int x, int y)
	{
		app->KeyboardSpecialDown(key, x, y);
	}

	void KeyboardSpecialUp(int key, int x, int y)
	{
		app->KeyboardSpecialUp(key, x, y);
	}

	void Mouse(int button, int state, int x, int y)
	{
		app->Mouse(button, state, x, y);
	}

	void Motion(int x, int y)
	{
		app->Motion(x, y);
	}
}