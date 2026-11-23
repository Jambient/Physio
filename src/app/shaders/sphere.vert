#version 460 core

layout(location = 0) in vec3 instancePosition;
layout(location = 1) in vec4 instanceColour;

layout(location = 0) uniform mat4 view;
layout(location = 1) uniform mat4 projection;
layout(location = 3) uniform float radius;

out vec3 quadPosition;
out vec2 quadUV;
flat out vec3 sphereCentre;
flat out vec3 sphereColour;

// preset vertex positions so no vertex buffer needed
const vec2 corners[4] = vec2[](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(-1.0, 1.0), vec2(1.0, 1.0));

void main()
{
	vec3 centre = (view * vec4(instancePosition, 1.0)).xyz;
	float distanceToCentre = length(centre);

	// quad is centered facing the camera
	vec3 toCamera = -centre / distanceToCentre;
	vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), toCamera));
	vec3 up = cross(toCamera, right);

	float halfSize = radius * distanceToCentre / sqrt(max(distanceToCentre * distanceToCentre - radius * radius, 1e-6));

	vec2 corner = corners[gl_VertexID];
	quadPosition = centre + (corner.x * right + corner.y * up) * halfSize;
	quadUV = corner;
	sphereCentre = centre;
	sphereColour = instanceColour.rgb;

	gl_Position = projection * vec4(quadPosition, 1.0);
}
