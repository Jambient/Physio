#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// instance data for each drawn sphere
struct SphereInstance
{
	glm::vec3 position;
	uint32_t colour;
};

class Renderer
{
public:
	Renderer(const std::filesystem::path& shaderDirectory, size_t maxSpheres);
	~Renderer();

	void BeginFrame(int width, int height, const glm::mat4& view, const glm::mat4& projection);

	// showQuads outlines the flat quad each sphere is drawn on
	void DrawSpheres(const std::vector<SphereInstance>& spheres, float radius, bool showQuads);
	void DrawWalls(const glm::vec3& boundsMin, const glm::vec3& boundsMax, float height);

private:
	struct WallVertex
	{
		glm::vec3 position;
		glm::vec3 normal;
	};

	void AddWall(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, const glm::vec3& normal);

	glm::mat4 m_view = glm::mat4(1.0f);
	glm::mat4 m_projection = glm::mat4(1.0f);
	glm::vec3 m_viewLightDirection = glm::vec3(0.0f, 1.0f, 0.0f);

	size_t m_maxSpheres;
	uint32_t m_sphereProgram = 0;
	uint32_t m_sphereVao = 0;
	uint32_t m_instanceBuffer = 0;

	std::vector<WallVertex> m_wallVertices;
	uint32_t m_wallProgram = 0;
	uint32_t m_wallVao = 0;
	uint32_t m_wallBuffer = 0;
};
