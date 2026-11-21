#version 450

layout(set = 0, binding = 0) uniform ShadowUBO {
	mat4 invViewProj;
	mat4 shadowMvp[4];
	vec4 eyePos;
	vec4 viewInfo; // x = zFar/zNear, y = zFar, z = 1.0/shadowMapSize, w = unused
};

layout(set = 1, binding = 0) uniform sampler2D sceneDepth;
layout(set = 1, binding = 1) uniform sampler2DShadow shadowMap0;
layout(set = 1, binding = 2) uniform sampler2DShadow shadowMap1;
layout(set = 1, binding = 3) uniform sampler2DShadow shadowMap2;
layout(set = 1, binding = 4) uniform sampler2DShadow shadowMap3;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

layout(constant_id = 0) const int shadow_filter = 1;

float randomJitter(const vec2 p) {
	return fract(sin(dot(p * 1024.0, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
}

float PCF(sampler2DShadow sm, vec2 st, float refDepth) {
	if (shadow_filter <= 0) {
		return texture(sm, vec3(st, refDepth));
	}

	float scale = 2.0 * viewInfo.z;
	float r = randomJitter(frag_tex_coord);
	float sinr = sin(r) * scale;
	float cosr = cos(r) * scale;
	mat2 rmat = mat2(cosr, sinr, -sinr, cosr);

	float mult = 0.0;
	mult += texture(sm, vec3(st + rmat * vec2(-0.7055767,  0.1965150), refDepth));
	mult += texture(sm, vec3(st + rmat * vec2( 0.3524343, -0.7791386), refDepth));
	mult += texture(sm, vec3(st + rmat * vec2( 0.2391056,  0.9189604), refDepth));

	if (shadow_filter >= 2) {
		mult += texture(sm, vec3(st + rmat * vec2(-0.0758038, -0.0922442), refDepth));
		mult += texture(sm, vec3(st + rmat * vec2( 0.5784913, -0.0025289), refDepth));
		mult += texture(sm, vec3(st + rmat * vec2( 0.1928880,  0.4064181), refDepth));
		mult += texture(sm, vec3(st + rmat * vec2(-0.6335801, -0.5247476), refDepth));
		mult += texture(sm, vec3(st + rmat * vec2(-0.5579782,  0.7491854), refDepth));
		mult += texture(sm, vec3(st + rmat * vec2( 0.7320465,  0.6317794), refDepth));
		return mult * (1.0 / 9.0);
	}

	return mult * (1.0 / 3.0);
}

bool inCascadeBounds(vec3 sp) {
	return abs(sp.x) < 0.99 && abs(sp.y) < 0.99 && sp.z > 0.0 && sp.z < 1.0;
}

void main() {
	float depth = texture(sceneDepth, frag_tex_coord).r;
	// Vulkan uses reversed depth: 0.0 = far/sky, 1.0 = near
	if (depth <= 0.0001) {
		out_color = vec4(1.0);
		return;
	}

	vec4 clip = vec4(frag_tex_coord * 2.0 - 1.0, depth, 1.0);
	vec4 wh = invViewProj * clip;
	vec3 worldPos = wh.xyz / wh.w;

	vec3 viewVec = eyePos.xyz - worldPos;
	float viewDist = length(viewVec);
	vec3 toEye = viewDist > 1e-4 ? (viewVec / viewDist) : vec3(0.0, 0.0, 1.0);
	vec4 biasPos = vec4(worldPos + toEye * max(0.5, viewDist * 0.002), 1.0);

	float result = 1.0;
	vec4 sp = shadowMvp[0] * biasPos;
	vec3 ndc = sp.xyz / sp.w;

	if (inCascadeBounds(ndc)) {
		result = PCF(shadowMap0, ndc.xy * 0.5 + 0.5, ndc.z);
	} else {
		sp = shadowMvp[1] * biasPos;
		ndc = sp.xyz / sp.w;
		if (inCascadeBounds(ndc)) {
			result = PCF(shadowMap1, ndc.xy * 0.5 + 0.5, ndc.z);
		} else {
			sp = shadowMvp[2] * biasPos;
			ndc = sp.xyz / sp.w;
			if (inCascadeBounds(ndc)) {
				result = PCF(shadowMap2, ndc.xy * 0.5 + 0.5, ndc.z);
			} else {
				sp = shadowMvp[3] * biasPos;
				ndc = sp.xyz / sp.w;
				if (inCascadeBounds(ndc)) {
					result = PCF(shadowMap3, ndc.xy * 0.5 + 0.5, ndc.z);
				}
			}
		}
	}

	out_color = vec4(result, result, result, 1.0);
}
