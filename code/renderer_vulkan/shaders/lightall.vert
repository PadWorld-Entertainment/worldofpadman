#version 450

// 64 bytes push constant matching vk_update_mvp
layout(push_constant) uniform Transform {
	mat4 mvp;
};

// Must stay byte-for-byte identical to vkUniform_t (272 bytes)
layout(set = 0, binding = 0) uniform UBO {
	vec4 eyePos;
	vec4 lightPos;
	vec4 lightColor;
	vec4 lightVector;
	vec4 fogDistanceVector;
	vec4 fogDepthVector;
	vec4 fogEyeT;
	vec4 fogColor;
	vec4 normalScale;
	vec4 specularScale;
	vec4 directedLight;
	vec4 ambientLight;
	vec4 lightDir;
	vec4 sunDir;
	vec4 sunColor;
	vec4 screenInfo;
	vec4 cubeMapInfo;
};

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec4 in_color;
layout(location = 2) in vec2 in_tex_coord0;
layout(location = 3) in vec2 in_tex_coord1;
layout(location = 5) in vec3 in_normal;
layout(location = 8) in vec4 in_tangent;
layout(location = 9) in vec3 in_lightdir;

layout(location = 0) out vec4 frag_color;
layout(location = 1) out vec2 frag_tex_coord0;
layout(location = 2) out vec2 frag_tex_coord1;
layout(location = 3) out vec3 frag_normal;
layout(location = 4) out vec4 frag_tangent;
layout(location = 5) out vec3 frag_view;
layout(location = 6) out vec3 frag_lightdir;

#ifdef USE_FOG
layout(location = 7) out vec2 frag_fog_coord;
#endif

out gl_PerVertex {
	vec4 gl_Position;
};

void main() {
	gl_Position = mvp * vec4(in_position, 1.0);

	frag_color = in_color;
	frag_tex_coord0 = in_tex_coord0;
	frag_tex_coord1 = in_tex_coord1;
	frag_normal = in_normal;
	frag_tangent = in_tangent;
	frag_view = eyePos.xyz - in_position;
	frag_lightdir = in_lightdir;

#ifdef USE_FOG
	float s = dot(in_position, fogDistanceVector.xyz) + fogDistanceVector.w;
	float t = dot(in_position, fogDepthVector.xyz) + fogDepthVector.w;

	if (fogEyeT.y == 1.0) {
		if (t < 0.0) {
			t = 1.0 / 32.0;
		} else {
			t = 31.0 / 32.0;
		}
	} else {
		if (t < 1.0) {
			t = 1.0 / 32.0;
		} else {
			t = 1.0 / 32.0 + (30.0 / 32.0 * t) / (t - fogEyeT.x);
		}
	}

	frag_fog_coord = vec2(s, t);
#endif
}
