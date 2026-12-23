#version 330 core
out vec4 FragColor;

uniform vec2 uCamPosition;

in vec2 localPos;

void main() {
	float aspect = 800./600.;
	if(length(localPos) > 1) {
		discard;
	}
	FragColor = vec4(1, 1, 1, 1);
}
