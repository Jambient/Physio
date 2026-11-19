#include "Camera.h"
#include <iostream>

Camera::Camera(const Vec3& position, const Vec3& rotation)
{
	m_position = position;
	m_rotation = rotation;
}

Vec3 Camera::GetRightVector()
{
	return Vec3::Cross(RotateVector(Vec3(0.0f, 0.0f, 1.0f), m_rotation), RotateVector(Vec3(0.0f, 1.0f, 0.0f), m_rotation));
}

void Camera::Update()
{
	// calculate vectors based on rotation
	Vec3 lookVector = RotateVector(Vec3(0.0f, 0.0f, 1.0f), m_rotation);
	Vec3 upVector = RotateVector(Vec3(0.0f, 1.0f, 0.0f), m_rotation);
	
	Vec3 center = m_position + lookVector;
	gluLookAt(m_position.x, m_position.y, m_position.z, center.x, center.y, center.z, upVector.x, upVector.y, upVector.z);
}

Vec3 Camera::RotateVector(const Vec3& vector, const Vec3& rotation)
{
	Quaternion quatRotation = Quaternion::FromEulerAngles(Vec3::ToRadians(rotation));
	Vec3 rotatedVector = quatRotation * vector;
	return rotatedVector;
}
