#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

layout(location = 0) uniform mat4 view;
layout(location = 1) uniform mat4 projection;

out vec3 viewNormal;

void main()
{
	viewNormal = mat3(view) * normal;
	gl_Position = projection * view * vec4(position, 1.0);
}
