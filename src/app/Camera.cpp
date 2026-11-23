#include "Camera.h"
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

Camera::Camera(const glm::vec3& position, const glm::vec3& rotation)
{
	m_position = position;
	m_rotation = rotation;
}

glm::vec3 Camera::GetRightVector() const
{
	return glm::cross(GetForwardVector(), GetUpVector());
}

glm::mat4 Camera::GetViewMatrix() const
{
	return glm::lookAt(m_position, m_position + GetForwardVector(), GetUpVector());
}

glm::vec3 Camera::RotateVector(const glm::vec3& vector, const glm::vec3& rotation)
{
	glm::quat quatRotation = glm::quat(glm::radians(rotation));
	return quatRotation * vector;
}
