#version 460 core

in vec3 quadPosition;
in vec2 quadUV;
flat in vec3 sphereCentre;
flat in vec3 sphereColour;

layout(location = 1) uniform mat4 projection;
layout(location = 2) uniform vec3 lightDirection;
layout(location = 3) uniform float radius;
layout(location = 4) uniform bool showQuads;

out vec4 fragColour;

void main()
{
	// draw an outline around the quad
	if (showQuads)
	{
		float edgeDistance = 1.0 - max(abs(quadUV.x), abs(quadUV.y));
		if (edgeDistance < fwidth(edgeDistance) * 1.5)
		{
			fragColour = vec4(1.0, 0.8, 0.2, 1.0);
			gl_FragDepth = gl_FragCoord.z;
			return;
		}
	}


	// test ray intersection with sphere
	vec3 rayDirection = normalize(quadPosition);
	float b = dot(rayDirection, sphereCentre);
	float c = dot(sphereCentre, sphereCentre) - radius * radius;
	float discriminant = b * b - c;

	// check if the ray missed
	if (discriminant < 0.0)
	{
		if (!showQuads)
		{
			discard;
		}

		// fill the quads background
		fragColour = vec4(sphereColour * 0.25, 1.0);
		gl_FragDepth = gl_FragCoord.z;
		return;
	}

	// the nearest of the two hits is the front of the sphere
	float t = b - sqrt(discriminant);
	vec3 hit = rayDirection * t;
	vec3 normal = (hit - sphereCentre) / radius;

	float diffuse = max(dot(normal, lightDirection), 0.0);
	fragColour = vec4(sphereColour * (0.3 + 0.7 * diffuse), 1.0);

	// write the depth of the real surface so spheres overlap correctly
	vec4 clipPosition = projection * vec4(hit, 1.0);
	gl_FragDepth = clipPosition.z / clipPosition.w * 0.5 + 0.5;
}
