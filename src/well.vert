#version 330 core
layout (location = 0) in vec2 aPos;

uniform vec2 uPos;
uniform vec2 uCamPos;
uniform vec2 uScale;

uniform vec2 uResolution;

out vec2 localPos;

void main() {
	float aspect = uResolution.x / uResolution.y;
	vec2 aspectVec = vec2(aspect, 1.);
	gl_Position = vec4(aPos / aspectVec * uScale + uPos/aspectVec - uCamPos, 0, 1);
	localPos = aPos;
}
