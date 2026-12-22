#version 330 core
out vec4 FragColor;

void main() {
	vec2 uv = gl_FragCoord.xy / vec2(800, 600);
	FragColor = vec4(abs(uv * 2 - 1), 0, 1);
}
