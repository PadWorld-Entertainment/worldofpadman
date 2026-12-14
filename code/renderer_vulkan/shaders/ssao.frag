#version 450

layout(push_constant) uniform SSAOParms {
	vec4 viewInfo; // x = zFar / zNear, y = zFar, zw = offsetScale
};

layout(set = 0, binding = 0) uniform sampler2D depthMap;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

#define NUM_SAMPLES 6

float randomAngle(const vec2 p) {
	return fract(sin(dot(p * 1024.0, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
}

float getLinearDepth(const vec2 tex, const float zFarDivZNear) {
	// Vulkan reversed depth: 1.0 = near, 0.0 = far
	float d = texture(depthMap, tex).r;
	return 1.0 / mix(1.0, zFarDivZNear, d);
}

void main() {
	float rawDepth = texture(depthMap, frag_tex_coord).r;
	if (rawDepth <= 0.0001) {
		out_color = vec4(1.0);
		return;
	}

	const vec2 poissonDisc[NUM_SAMPLES] = vec2[NUM_SAMPLES](
		vec2(-0.7055767,  0.1965150),
		vec2( 0.3524343, -0.7791386),
		vec2( 0.2391056,  0.9189604),
		vec2(-0.0758038, -0.0922442),
		vec2( 0.5784913, -0.0025289),
		vec2(-0.6335801, -0.5247476)
	);

	float zFarDivZNear = viewInfo.x;
	float zFar = viewInfo.y;
	float sampleZ = getLinearDepth(frag_tex_coord, zFarDivZNear);
	float scaleZ = zFarDivZNear * sampleZ;

	vec2 texDerivs = max(abs(vec2(dFdx(frag_tex_coord.x), dFdy(frag_tex_coord.y))), vec2(1e-6));
	vec2 slope = vec2(dFdx(sampleZ), dFdy(sampleZ)) / texDerivs;
	if (length(slope) * zFar > 5000.0) {
		out_color = vec4(1.0);
		return;
	}

	vec2 offsetScale = viewInfo.zw * (1024.0 / max(scaleZ, 0.0001));
	float r = randomAngle(frag_tex_coord);
	float sr = sin(r);
	float cr = cos(r);
	mat2 rmat = mat2(cr, sr, -sr, cr);

	float invZFar = 1.0 / max(zFar, 1.0);
	float zLimit = 20.0 * invZFar;
	float result = 0.0;

	for (int i = 0; i < NUM_SAMPLES; i++) {
		vec2 offset = rmat * poissonDisc[i] * offsetScale;
		float sampleDiff = getLinearDepth(frag_tex_coord + offset, zFarDivZNear) - sampleZ;
		bool s1 = abs(sampleDiff) > zLimit;
		bool s2 = (sampleDiff + invZFar) > dot(slope, offset);
		result += float(s1 || s2);
	}

	result *= (1.0 / float(NUM_SAMPLES));
	out_color = vec4(vec3(clamp(result, 0.2, 1.0)), 1.0);
}
