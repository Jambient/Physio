#pragma once
#include <numbers>
#include <math.h>
#define PI std::numbers::pi_v<float>

class Vec3 {
public:
    float x, y, z;

    Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
	Vec3(float s) : x(s), y(s), z(s) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

	float magnitude() const
	{
		return sqrtf(x * x + y * y + z * z);
	}

	float sqrMagnitude() const
	{
		return x * x + y * y + z * z;
	}

	void normalize()
	{
		*this = normalized();
	}

	Vec3 normalized() const
	{
		float mag = magnitude();
		return mag > 0.0f ? *this / mag : Vec3();
	}

	Vec3 operator*(float scalar) const
	{
		return Vec3(x * scalar, y * scalar, z * scalar);
	}

	Vec3 operator/(float scalar) const
	{
		return Vec3(x / scalar, y / scalar, z / scalar);
	}

	Vec3 operator+(const Vec3& other) const
	{
		return Vec3(x + other.x, y + other.y, z + other.z);
	}

	Vec3 operator-(const Vec3& other) const
	{
		return Vec3(x - other.x, y - other.y, z - other.z);
	}

	void operator+=(const Vec3& other)
	{
		x += other.x;
		y += other.y;
		z += other.z;
	}

	void operator-=(const Vec3& other)
	{
		x -= other.x;
		y -= other.y;
		z -= other.z;
	}

	Vec3 operator-() const
	{
		return Vec3(-x, -y, -z);
	}

	static float Dot(const Vec3& a, const Vec3& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	static Vec3 Cross(const Vec3& a, const Vec3& b)
	{
		return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
	}

	static Vec3 ToRadians(const Vec3& v)
	{
		return v * (PI / 180.0f);
	}
};

