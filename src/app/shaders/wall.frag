#version 460 core

in vec3 viewNormal;

layout(location = 2) uniform vec3 lightDirection;
layout(location = 3) uniform vec3 colour;

out vec4 fragColour;

void main()
{
	float diffuse = max(dot(normalize(viewNormal), lightDirection), 0.0);
	fragColour = vec4(colour * (0.4 + 0.6 * diffuse), 1.0);
}
