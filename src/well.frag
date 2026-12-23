#version 330 core
out vec4 FragColor;

uniform vec2 uCamPosition;
uniform vec4 uColor;

in vec2 localPos;

void main() {
	if(length(localPos) > 1) {
		discard;
	}
	FragColor = uColor;
}
