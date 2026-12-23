#version 330 core
out vec4 FragColor;

uniform vec2 uCamPosition;

uniform float uZoom;

struct well {
	vec2 position;
	vec3 color;
	float radius;
	float mass;
};

uniform well uWells[32];
uniform int uWellCount;

void main() {
	float aspect = 800./600.;
	vec2 aspectVec = vec2(aspect, 1.);
	vec2 uv = gl_FragCoord.xy / vec2(800, 600);
	vec2 position = (uv * 2 - 1)*uZoom * aspectVec + uCamPosition*aspectVec;
	vec2 velocity = vec2(0.);

	for(int i = 0; i < uWellCount; i++) {
		if(distance(uWells[i].position * aspectVec, position) < uWells[i].radius) {
			FragColor = vec4(uWells[i].color, 1);
			break;
		} else {
			FragColor = vec4(fract(abs(position)), 0, 1);
		}
	}
}
