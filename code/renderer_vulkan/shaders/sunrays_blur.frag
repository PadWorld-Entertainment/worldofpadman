#version 450

layout(push_constant) uniform SunRaysBlurParms {
	vec4 blurInfo; // xy = sun screen UV, z = stepScale, w = decay
};

layout(set = 0, binding = 0) uniform sampler2D rayTex;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

#define NUM_TAPS 8

void main() {
	vec2 delta = (blurInfo.xy - frag_tex_coord) * (blurInfo.z / float(NUM_TAPS));
	vec2 uv = frag_tex_coord;
	vec3 accum = vec3(0.0);
	float weight = 1.0;
	float totalWeight = 0.0;

	for (int i = 0; i < NUM_TAPS; i++) {
		accum += texture(rayTex, clamp(uv, vec2(0.001), vec2(0.999))).rgb * weight;
		totalWeight += weight;
		weight *= blurInfo.w;
		uv += delta;
	}

	out_color = vec4(accum / max(totalWeight, 1e-5), 1.0);
}
