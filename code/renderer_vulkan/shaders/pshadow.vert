#version 450

layout(push_constant) uniform Transform {
	mat4 mvp;
};

layout(location = 0) in vec3 in_position;
layout(location = 5) in vec3 in_normal;

layout(location = 0) out vec3 frag_pos;
layout(location = 1) out vec3 frag_normal;

out gl_PerVertex {
	vec4 gl_Position;
};

void main() {
	gl_Position = mvp * vec4(in_position, 1.0);
	frag_pos = in_position;
	frag_normal = in_normal;
}
