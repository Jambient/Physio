#pragma once
#include <chrono>
#include "IVec3.h"

class World;
class Camera;
class Vec3;
class ProfileNode;

class Application
{
public:
	Application(int argc, char* argv[]);
	~Application();

	void Update();
	void Display();
	void Idle();

	void KeyboardDown(unsigned char key, int x, int y);
	void KeyboardUp(unsigned char key, int x, int y);
	void KeyboardSpecialDown(int key, int x, int y);
	void KeyboardSpecialUp(int key, int x, int y);

	void Mouse(int button, int state, int x, int y);
	void Motion(int x, int y);

private:
	void InitGL(int argc, char* argv[]);
	void InitScene(int boxCount, int sphereCount);

	void DrawUI();
	void DrawWalls();
	void DrawObjects();

	void DrawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4);
	void DrawProfilerNode(ProfileNode* node);

private:
	World* world;
	Camera* camera;

	IVec3 lockedMousePosition;
	std::chrono::high_resolution_clock::time_point applicationStartTime;
	unsigned int glutSphereList;
};

