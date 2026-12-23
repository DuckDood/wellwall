#version 330 core
layout (location = 0) in vec2 aPos;

uniform vec2 uPos;
uniform vec2 uScale;

out vec2 localPos;

void main() {
	float aspect = 800./600.;
	vec2 aspectVec = vec2(aspect, 1.);
	gl_Position = vec4(aPos / aspectVec * uScale + uPos, 0, 1);
	localPos = aPos;
}
