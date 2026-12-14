#version 450

layout(push_constant) uniform CopyParms {
	vec4 copyColor;
};

layout(set = 0, binding = 0) uniform sampler2D srcTex;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

void main() {
	out_color = texture(srcTex, frag_tex_coord) * copyColor;
}
