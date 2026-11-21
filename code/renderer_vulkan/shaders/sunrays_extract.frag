#version 450

layout(push_constant) uniform SunRaysExtractParms {
	vec4 sunInfo;  // x, y = sun screen UV, z = aspect (width/height), w = strength
	vec4 sunColor; // rgb = tint, a = sky depth threshold
};

layout(set = 0, binding = 0) uniform sampler2D sceneColor;
layout(set = 0, binding = 1) uniform sampler2D sceneDepth;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

void main() {
	float depth = texture(sceneDepth, frag_tex_coord).r;
	// Reversed depth: 0.0 = far/sky
	if (depth > sunColor.a) {
		out_color = vec4(0.0, 0.0, 0.0, 1.0);
		return;
	}

	vec2 delta = frag_tex_coord - sunInfo.xy;
	delta.x *= sunInfo.z;
	float dist = length(delta);

	float disc = smoothstep(0.32, 0.02, dist);
	float corona = exp(-dist * 5.0) * 0.45;
	float mask = (disc + corona) * sunInfo.w;

	vec3 col = texture(sceneColor, frag_tex_coord).rgb * sunColor.rgb * mask;
	out_color = vec4(col, 1.0);
}
