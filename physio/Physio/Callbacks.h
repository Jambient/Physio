#pragma once
#ifndef _CALLBACKS_H
#define _CALLBACKS_H

class Physio;

namespace Callbacks
{
	void Init(Physio* _app);

	void Display();
	void Timer(int preferredRefresh);
	void KeyboardDown(unsigned char key, int x, int y);
	void KeyboardUp(unsigned char key, int x, int y);
	void KeyboardSpecialDown(int key, int x, int y);
	void KeyboardSpecialUp(int key, int x, int y);
	void Mouse(int button, int state, int x, int y);
	void Motion(int x, int y);
}
#endif //_CALLBACKS_H