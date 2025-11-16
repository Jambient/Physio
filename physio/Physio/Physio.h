#pragma once
class World;
class Camera;
class Vec3;

#include <glm/glm.hpp>
#include <chrono>

class Physio
{
public:
	Physio(int argc, char* argv[]);
	~Physio();

	void Update();
	void Display();
	void Idle();

	void KeyboardDown(unsigned char key, int x, int y);
	void KeyboardUp(unsigned char key, int x, int y);
	void KeyboardSpecialDown(int key, int x, int y);
	void KeyboardSpecialUp(int key, int x, int y);

	void Mouse(int button, int state, int x, int y);
	void Motion(int x, int y);

	void InitGL(int argc, char* argv[]);

	void InitScene(int boxCount, int sphereCount);

private:
	void drawQuad(const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& v4);

private:
	World* world;
	Camera* camera;

	glm::ivec2 lockedMousePosition;
	std::chrono::high_resolution_clock::time_point applicationStartTime;
};

