#version 330 core
out vec4 FragColor;

uniform vec2 uCamPosition;

void main() {
	vec2 uv = gl_FragCoord.xy / vec2(800, 600);
	FragColor = vec4(uv * 2 - 1 + uCamPosition, 0, 1);
}
