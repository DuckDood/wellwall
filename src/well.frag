#version 330 core
out vec4 FragColor;

uniform vec2 uCamPosition;
uniform vec4 uColor;

in vec2 localPos;

void main() {
	//float aspect = 800./600.;
	//vec2 aspectVec = vec2(aspect, 1.);
	//vec2 uv = gl_FragCoord.xy / vec2(800, 600);
	//FragColor = vec4(fract(abs((uv * 2 - 1) * aspectVec + uCamPosition*aspectVec)), 0, 1);
	if(length(localPos) > 1) {
		discard;
	}
	FragColor = uColor;
}
