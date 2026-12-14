#version 450

layout(set = 0, binding = 0) uniform PShadowUBO {
	vec4 lightForward;
	vec4 lightUp;
	vec4 lightRight;
	vec4 lightOrigin; // w = lightRadius
};

layout(set = 1, binding = 0) uniform sampler2D shadowMap;

layout(location = 0) in vec3 frag_pos;
layout(location = 1) in vec3 frag_normal;
layout(location = 0) out vec4 out_color;

void main() {
	vec3 lightToPos = frag_pos - lightOrigin.xyz;
	vec2 st = vec2(-dot(lightRight.xyz, lightToPos), dot(lightUp.xyz, lightToPos));

	float fade = length(st);
	if (fade >= 1.0) {
		discard;
	}
	fade = clamp(8.0 - fade * 8.0, 0.0, 1.0);

	// Flip Y into Vulkan [0..1] top-to-bottom shadow texture UV
	st = vec2(st.x * 0.5 + 0.5, 0.5 - st.y * 0.5);

	float lightRadius = max(lightOrigin.w, 1.0);
	float intensity = clamp((1.0 - dot(lightToPos, lightToPos) / (lightRadius * lightRadius)) * 2.0, 0.0, 1.0);

	if (dot(lightForward.xyz, lightToPos) <= 0.0) {
		discard;
	}
	if (dot(frag_normal, lightToPos) > 0.0) {
		discard;
	}

	intensity *= fade;

	const float texel = 1.0 / 256.0;
	float part = 0.0;
	part += float(texture(shadowMap, st + vec2(-texel, -texel)).r < 0.9999);
	part += float(texture(shadowMap, st + vec2( texel, -texel)).r < 0.9999);
	part += float(texture(shadowMap, st + vec2(-texel,  texel)).r < 0.9999);
	part += float(texture(shadowMap, st + vec2( texel,  texel)).r < 0.9999);

	if (part <= 0.0) {
		discard;
	}

	intensity *= part * 0.25;
	out_color = vec4(0.0, 0.0, 0.0, clamp(intensity, 0.0, 0.75));
}
