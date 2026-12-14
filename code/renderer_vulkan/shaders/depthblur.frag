#version 450

layout(push_constant) uniform BlurParms {
	vec4 viewInfo; // x = zFar/zNear, y = zFar, z = 1/width, w = 1/height
};

layout(set = 0, binding = 0) uniform sampler2D imageMap;
layout(set = 0, binding = 1) uniform sampler2D depthMap;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

#define BLUR_SIZE 4

float getLinearDepth(const vec2 tex, const float zFarDivZNear) {
	// Reversed depth: 1.0 = near, 0.0 = far
	float sampleZDivW = texture(depthMap, tex).r;
	return 1.0 / mix(1.0, zFarDivZNear, sampleZDivW);
}

void main() {
	float zFarDivZNear = viewInfo.x;
	float zFar = viewInfo.y;
	vec2 scale = viewInfo.zw;

	float depthCenter = getLinearDepth(frag_tex_coord, zFarDivZNear);
	vec2 slope = vec2(dFdx(depthCenter), dFdy(depthCenter)) / max(abs(vec2(dFdx(frag_tex_coord.x), dFdy(frag_tex_coord.y))), vec2(1e-6));
	scale /= clamp(zFarDivZNear * depthCenter / 32.0, 1.0, 2.0);

#ifdef USE_HORIZONTAL_BLUR
	vec2 direction = vec2(scale.x * 2.0, 0.0);
	vec2 nudge = vec2(0.0, scale.y * 0.5);
#else
	vec2 direction = vec2(0.0, scale.y * 2.0);
	vec2 nudge = vec2(-scale.x * 0.5, 0.0);
#endif

	vec4 result = texture(imageMap, frag_tex_coord);
	float total = 1.0;
	float zLimit = 5.0 / max(zFar, 1.0);

	for (int i = 0; i < 2; i++) {
		for (int j = 1; j < BLUR_SIZE; j++) {
			vec2 offset = direction * (float(j) - 0.25) + nudge;
			float depthSample = getLinearDepth(frag_tex_coord + offset, zFarDivZNear);
			float depthExpected = depthCenter + dot(slope, offset);
			float useSample = float(abs(depthSample - depthExpected) < zLimit);
			result += texture(imageMap, frag_tex_coord + offset) * useSample;
			total += useSample;
			nudge = -nudge;
		}
		direction = -direction;
		nudge = -nudge;
	}

	out_color = result / total;
}
