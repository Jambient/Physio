#pragma once
#include <math.h>

class IVec3 {
public:
	int x, y, z;

	IVec3() : x(0), y(0), z(0) {}
	IVec3(int s) : x(s), y(s), z(s) {}
	IVec3(int x, int y, int z) : x(x), y(y), z(z) {}

	float magnitude() const
	{
		return sqrtf(static_cast<float>(x * x + y * y + z * z));
	}

	int sqrMagnitude() const
	{
		return x * x + y * y + z * z;
	}

	void normalize()
	{
		*this = normalized();
	}

	IVec3 normalized() const
	{
		float mag = magnitude();
		return mag > 0.0f ? *this / mag : IVec3();
	}

	IVec3 operator*(int scalar) const
	{
		return IVec3(x * scalar, y * scalar, z * scalar);
	}

	IVec3 operator/(int scalar) const
	{
		return IVec3(x / scalar, y / scalar, z / scalar);
	}

	IVec3 operator/(float scalar) const
	{
		return IVec3((int)(x / scalar), (int)(y / scalar), (int)(z / scalar));
	}

	IVec3 operator+(const IVec3& other) const
	{
		return IVec3(x + other.x, y + other.y, z + other.z);
	}

	IVec3 operator-(const IVec3& other) const
	{
		return IVec3(x - other.x, y - other.y, z - other.z);
	}

	void operator+=(const IVec3& other)
	{
		x += other.x;
		y += other.y;
		z += other.z;
	}

	void operator-=(const IVec3& other)
	{
		x -= other.x;
		y -= other.y;
		z -= other.z;
	}
};

