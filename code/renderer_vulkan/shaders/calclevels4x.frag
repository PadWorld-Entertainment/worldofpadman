#version 450

layout(push_constant) uniform CalcLevelsParms {
	vec4 calcInfo; // xy = invSrcRes, z = isPbr, w = unused
};

layout(set = 0, binding = 0) uniform sampler2D textureMap;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

const vec3 LUMINANCE_VECTOR = vec3(0.2125, 0.7154, 0.0721);

vec3 sampleLevel(vec2 offset, vec3 current) {
	vec2 tc = clamp(frag_tex_coord + calcInfo.xy * offset, vec2(0.001), vec2(0.999));
	vec3 val = texture(textureMap, tc).rgb;

#ifdef FIRST_PASS
	if (calcInfo.z > 0.5) {
		val *= val;
	}
	float luma = max(dot(LUMINANCE_VECTOR, val), 0.000001);
	float logLuma = clamp(log2(luma), -10.0, 10.0);
	val = vec3(logLuma * 0.05 + 0.5);
#endif

	return vec3(min(current.x, val.x), current.y + val.y, max(current.z, val.z));
}

void main() {
	vec3 current = vec3(1.0, 0.0, 0.0);

#ifdef FIRST_PASS
	current = sampleLevel(vec2(0.0, 0.0), current);
#else
	current = sampleLevel(vec2(-1.5, -1.5), current);
	current = sampleLevel(vec2(-0.5, -1.5), current);
	current = sampleLevel(vec2( 0.5, -1.5), current);
	current = sampleLevel(vec2( 1.5, -1.5), current);

	current = sampleLevel(vec2(-1.5, -0.5), current);
	current = sampleLevel(vec2(-0.5, -0.5), current);
	current = sampleLevel(vec2( 0.5, -0.5), current);
	current = sampleLevel(vec2( 1.5, -0.5), current);

	current = sampleLevel(vec2(-1.5,  0.5), current);
	current = sampleLevel(vec2(-0.5,  0.5), current);
	current = sampleLevel(vec2( 0.5,  0.5), current);
	current = sampleLevel(vec2( 1.5,  0.5), current);

	current = sampleLevel(vec2(-1.5,  1.5), current);
	current = sampleLevel(vec2(-0.5,  1.5), current);
	current = sampleLevel(vec2( 0.5,  1.5), current);
	current = sampleLevel(vec2( 1.5,  1.5), current);

	current.y *= 0.0625;
#endif

	out_color = vec4(current, 1.0);
}
