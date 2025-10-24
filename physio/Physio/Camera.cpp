#include "Camera.h"
#include <iostream>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

Camera::Camera(glm::vec3 position, glm::vec3 rotation)
{
	m_position = position;
	m_rotation = rotation;
}

glm::vec3 Camera::GetRightVector()
{
	return glm::cross(RotateVector(glm::vec3(0.0f, 0.0f, 1.0f), m_rotation), RotateVector(glm::vec3(0.0f, 1.0f, 0.0f), m_rotation));
}

void Camera::Update()
{
	// calculate vectors based on rotation
	glm::vec3 lookVector = RotateVector(glm::vec3(0.0f, 0.0f, 1.0f), m_rotation);
	glm::vec3 upVector = RotateVector(glm::vec3(0.0f, 1.0f, 0.0f), m_rotation);
	
	glm::vec3 center = m_position + lookVector;
	gluLookAt(m_position.x, m_position.y, m_position.z, center.x, center.y, center.z, upVector.x, upVector.y, upVector.z);
	//viewMatrix = glm::lookAt(m_position, center, upVector);
}

glm::vec3 Camera::RotateVector(const glm::vec3& vector, const glm::vec3& rotation)
{
	glm::quat quatRotation = glm::quat(glm::radians(rotation));
	glm::vec3 rotatedVector = glm::rotate(quatRotation, vector);
	return rotatedVector;
}
