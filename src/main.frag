#version 300 es
precision mediump float;

out vec4 FragColor;

uniform vec2 uCamPosition;
uniform vec2 uResolution;

uniform float uZoom;

struct well {
	vec2 position;
	float radius;
	float mass;
	vec3 color;
	bool enabled;
};

layout (std140) uniform uWellData {
	int uWellCount;
	well uWells[32];
};

uniform int uMode;
uniform vec3 uColor;

void main() {
	float aspect = uResolution.x/uResolution.y;
	vec2 aspectVec = vec2(aspect, 1.);
	vec2 uv = gl_FragCoord.xy / uResolution;
	vec2 position = (uv * 2. - 1.)*uZoom*aspectVec + uCamPosition*aspectVec;

	switch(uMode) {
		case 0:
		vec2 velocity = vec2(0.);

		int wellIndex = -1;
		FragColor = vec4(0., 0., 0., 1.);
		int inCount = 0;
		for(int i = 0; i < 3000; i++) {
			bool finish = false;
			float smallest = 1000.;
			float dtMult = 1.;
			for(int i = 0; i < uWellCount; i++) {
				if(!uWells[i].enabled) continue;
				vec2 relativePosition = uWells[i].position - position;



				float dist = length(relativePosition);
				bool inThisFrame = false;
				if((dist < uWells[i].radius) && dist < smallest) {
					inThisFrame = true;
					/*wellIndex = i;
					finish = true;
					smallest = dist;*/
					if(inCount > 5) {
						wellIndex = i;
						finish = true;
						smallest = dist;
					}
					inCount++;
				}
				if(dist > 3.) dtMult = 10.;
				velocity += relativePosition / dist / dist * 0.003 * dtMult;
			}

			if(finish) break;
			position += velocity * 0.003 * dtMult;
			velocity *= 0.999;
		}

		/*if(wellIndex == -1) {
		  float closestDist = 100000;
		  for(int i = 0; i < uWellCount; ++i) {
		  float dist = distance(uWells[i].position, position);
		  if(dist < closestDist) {
		  closestDist = dist;
		  wellIndex = i;
		  }
		  }
		  FragColor = vec4(position, 0, 1);
		  }*/

		if(wellIndex != -1) {
			FragColor = vec4(uWells[wellIndex].color, 1.);
		}
		break;
		case 1:
		bool inside = true;
		//vec2 c = position;
		vec2 c = position;
		//vec2 c = vec2(-0.7);

		vec2 z = vec2(0);

		float escape_radius = 2.;

		int count = 0;
		for(int i = 0; i < 1000; i++) {
			count++;
			// (x + yi)^2
			// x(x + yi) + yi(x+yi)
			// x^2 + 2xyi - y^2
			// x: x^2 - y^2, y: 2xyi
			vec2 tempZ = z;
			z.x = tempZ.x * tempZ.x - tempZ.y * tempZ.y;
			z.y = 2. * tempZ.x * tempZ.y;
			z += c;
			tempZ = z;
			for(int i = 0; i < uWellCount; i++) {
				if(!uWells[i].enabled) continue;
				float distToWell = distance(tempZ, uWells[i].position);
				z += uWells[i].position * 1./distToWell * 0.1;
			}
			/*
			if(length(z) < 0.25/2) {
				inside = true;
				break;
			}*/
			if(dot(z,z) > escape_radius * escape_radius) {
				inside = false;
				break;
			}
		}
		if(inside) {
			FragColor = vec4(0.,0.,0., 1.);
		} else {
			FragColor = vec4((float(count) - log(log(dot(z,z))/log(escape_radius)))*uColor/100., 1.);
		}
		break;
	}
}
