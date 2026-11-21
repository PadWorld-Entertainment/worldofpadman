#version 450

layout(push_constant) uniform Transform {
	mat4 mvp;
};

layout(location = 0) in vec3 in_position;
#ifdef USE_ATEST
layout(location = 2) in vec2 in_tex_coord0;
layout(location = 0) out vec2 frag_tex_coord0;
#endif

out gl_PerVertex {
	vec4 gl_Position;
};

void main() {
	gl_Position = mvp * vec4(in_position, 1.0);
#ifdef USE_ATEST
	frag_tex_coord0 = in_tex_coord0;
#endif
}
