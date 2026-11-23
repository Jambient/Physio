#pragma once
#include <algorithm>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

/**
 * @class Camera
 * @brief A first person camera with a position and a rotation in degrees.
 */
class Camera
{
public:
	/**
	 * @brief Constructs a Camera object
	 * @param position The intial position of the camera. Default is [0, 0, 0]
	 * @param rotation The intial rotation of the camera. Default is [0, 0, 0]
	 */
	Camera(const glm::vec3& position = glm::vec3(0.0f, 0.0f, 0.0f), const glm::vec3& rotation = glm::vec3(0.0f, 0.0f, 0.0f));

	/**
	 * @brief Gets the position of the camera.
	 * @return The current position of the camera.
	 */
	glm::vec3 GetPosition() const { return m_position; }

	/**
	 * @brief Gets the forward vector of the camera. Also referred to as the look vector.
	 * @return The current forward vector of the camera.
	 */
	glm::vec3 GetForwardVector() const { return RotateVector(glm::vec3(0.0f, 0.0f, 1.0f), m_rotation); }

	/**
	 * @brief Gets the up vector of the camera.
	 * @return The current up vector of the camera.
	 */
	glm::vec3 GetUpVector() const { return RotateVector(glm::vec3(0.0f, 1.0f, 0.0f), m_rotation); }

	/**
	 * @brief Gets the right vector of the camera.
	 * @return The current right vector of the camera.
	 */
	glm::vec3 GetRightVector() const;

	/**
	 * @brief Sets the position of the camera.
	 * @param position The new position.
	 */
	void SetPosition(const glm::vec3& position) { m_position = position; }

	/**
	 * @brief Offsets the position of the camera.
	 * @param offset The position offset to apply.
	 */
	void OffsetPosition(const glm::vec3& offset) { m_position += offset; }

	/**
	 * @brief Sets the rotation of the camera.
	 * @param rotation The new rotation.
	 */
	void SetRotation(const glm::vec3& rotation) { m_rotation = rotation; }

	/**
	 * @brief Offsets the rotation of the camera.
	 * @param offset The rotation offset to apply.
	 */
	void OffsetRotation(const glm::vec3& offset) { m_rotation += offset; m_rotation.x = std::min(std::max(m_rotation.x, -89.0f), 89.0f); }

	/**
	 * @brief Builds the view matrix, which moves the world so the camera is at the origin looking down -z.
	 * @return The view matrix for the current position and rotation.
	 */
	glm::mat4 GetViewMatrix() const;

	/**
	 * @brief Rotates a vector by a specified rotation.
	 * @param vector The vector to rotate.
	 * @param rotation The rotation to apply in degrees.
	 * @return The vector with the rotation applied.
	 */
	static glm::vec3 RotateVector(const glm::vec3& vector, const glm::vec3& rotation);

private:
	glm::vec3 m_position; /* The current camera position. */
	glm::vec3 m_rotation; /* The current camera rotation. */
};
