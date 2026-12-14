#version 450

layout(set = 0, binding = 0) uniform sampler2DMS depthTex;

layout(location = 0) out float out_depth;

void main() {
	out_depth = texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).r;
}
