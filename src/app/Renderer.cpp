#include "Renderer.h"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <glad/gl.h>
#include <glm/geometric.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shader.h"
#include "Profiler.h"

#include "TrackerMacros.h"

// shader uniform variable locations
static constexpr GLint kViewLocation = 0;
static constexpr GLint kProjectionLocation = 1;
static constexpr GLint kLightDirectionLocation = 2;
static constexpr GLint kRadiusLocation = 3; // sphere shader
static constexpr GLint kWallColourLocation = 3; // wall shader
static constexpr GLint kShowQuadsLocation = 4; // sphere shader

static const glm::vec3 lightDirection = glm::normalize(glm::vec3(0.4f, 1.0f, 0.3f));

Renderer::Renderer(const std::filesystem::path& shaderDirectory, size_t maxSpheres) : m_maxSpheres(maxSpheres)
{
	m_sphereProgram = LoadShaderProgram(shaderDirectory / "sphere.vert", shaderDirectory / "sphere.frag");
	m_wallProgram = LoadShaderProgram(shaderDirectory / "wall.vert", shaderDirectory / "wall.frag");

	// instanced rendering buffer for all spheres
	glCreateBuffers(1, &m_instanceBuffer);
	glNamedBufferStorage(m_instanceBuffer, maxSpheres * sizeof(SphereInstance), nullptr, GL_DYNAMIC_STORAGE_BIT);

	glCreateVertexArrays(1, &m_sphereVao);
	glVertexArrayVertexBuffer(m_sphereVao, 0, m_instanceBuffer, 0, sizeof(SphereInstance));
	glVertexArrayBindingDivisor(m_sphereVao, 0, 1);

	glEnableVertexArrayAttrib(m_sphereVao, 0);
	glVertexArrayAttribFormat(m_sphereVao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(SphereInstance, position));
	glVertexArrayAttribBinding(m_sphereVao, 0, 0);

	// convert colour bytes into floats
	glEnableVertexArrayAttrib(m_sphereVao, 1);
	glVertexArrayAttribFormat(m_sphereVao, 1, 4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof(SphereInstance, colour));
	glVertexArrayAttribBinding(m_sphereVao, 1, 0);

	// 4 walls of 2 triangles
	m_wallVertices.reserve(24);
	glCreateBuffers(1, &m_wallBuffer);
	glNamedBufferStorage(m_wallBuffer, 24 * sizeof(WallVertex), nullptr, GL_DYNAMIC_STORAGE_BIT);

	glCreateVertexArrays(1, &m_wallVao);
	glVertexArrayVertexBuffer(m_wallVao, 0, m_wallBuffer, 0, sizeof(WallVertex));

	glEnableVertexArrayAttrib(m_wallVao, 0);
	glVertexArrayAttribFormat(m_wallVao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(WallVertex, position));
	glVertexArrayAttribBinding(m_wallVao, 0, 0);

	glEnableVertexArrayAttrib(m_wallVao, 1);
	glVertexArrayAttribFormat(m_wallVao, 1, 3, GL_FLOAT, GL_FALSE, offsetof(WallVertex, normal));
	glVertexArrayAttribBinding(m_wallVao, 1, 0);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
}

Renderer::~Renderer()
{
	glDeleteVertexArrays(1, &m_sphereVao);
	glDeleteBuffers(1, &m_instanceBuffer);
	glDeleteProgram(m_sphereProgram);

	glDeleteVertexArrays(1, &m_wallVao);
	glDeleteBuffers(1, &m_wallBuffer);
	glDeleteProgram(m_wallProgram);
}

void Renderer::BeginFrame(int width, int height, const glm::mat4& view, const glm::mat4& projection)
{
	m_view = view;
	m_projection = projection;

	m_viewLightDirection = glm::vec3(view * glm::vec4(lightDirection, 0.0f));

	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::DrawSpheres(const std::vector<SphereInstance>& spheres, float radius, bool showQuads)
{
	const GLsizei count = static_cast<GLsizei>(std::min(spheres.size(), m_maxSpheres));
	if (count == 0) return;

	{
		PROFILE_SCOPE("Upload Instances");
		glNamedBufferSubData(m_instanceBuffer, 0, count * sizeof(SphereInstance), spheres.data());
	}

	// set up sphere shader
	glUseProgram(m_sphereProgram);
	glUniformMatrix4fv(kViewLocation, 1, GL_FALSE, glm::value_ptr(m_view));
	glUniformMatrix4fv(kProjectionLocation, 1, GL_FALSE, glm::value_ptr(m_projection));
	glUniform3fv(kLightDirectionLocation, 1, glm::value_ptr(m_viewLightDirection));
	glUniform1f(kRadiusLocation, radius);
	glUniform1i(kShowQuadsLocation, showQuads ? 1 : 0);

	// one quad per sphere
	glBindVertexArray(m_sphereVao);
	glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
}

void Renderer::DrawWalls(const glm::vec3& boundsMin, const glm::vec3& boundsMax, float height)
{
	const float x0 = boundsMin.x, x1 = boundsMax.x;
	const float z0 = boundsMin.z, z1 = boundsMax.z;

	// set up walls with normals pointing inwards
	m_wallVertices.clear();
	AddWall({ x0, 0, z0 }, { x0, height, z0 }, { x0, height, z1 }, { x0, 0, z1 }, { 1, 0, 0 });
	AddWall({ x1, 0, z0 }, { x1, height, z0 }, { x1, height, z1 }, { x1, 0, z1 }, { -1, 0, 0 });
	AddWall({ x0, 0, z0 }, { x0, height, z0 }, { x1, height, z0 }, { x1, 0, z0 }, { 0, 0, 1 });
	AddWall({ x0, 0, z1 }, { x0, height, z1 }, { x1, height, z1 }, { x1, 0, z1 }, { 0, 0, -1 });

	glNamedBufferSubData(m_wallBuffer, 0, m_wallVertices.size() * sizeof(WallVertex), m_wallVertices.data());

	glUseProgram(m_wallProgram);
	glUniformMatrix4fv(kViewLocation, 1, GL_FALSE, glm::value_ptr(m_view));
	glUniformMatrix4fv(kProjectionLocation, 1, GL_FALSE, glm::value_ptr(m_projection));
	glUniform3fv(kLightDirectionLocation, 1, glm::value_ptr(m_viewLightDirection));
	glUniform3f(kWallColourLocation, 0.5f, 0.5f, 0.5f);

	glBindVertexArray(m_wallVao);
	glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_wallVertices.size()));
}

void Renderer::AddWall(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, const glm::vec3& normal)
{
	// fix the corner order so the wall's front is on the normal's side
	if (glm::dot(glm::cross(b - a, c - a), normal) < 0.0f)
	{
		std::swap(b, d);
	}

	for (const glm::vec3& corner : { a, b, c, a, c, d })
	{
		m_wallVertices.push_back({ corner, normal });
	}
}
