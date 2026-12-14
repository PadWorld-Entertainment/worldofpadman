#version 450

#ifdef USE_ATEST
layout(set = 1, binding = 0) uniform sampler2D diffuseMap;
layout(location = 0) in vec2 frag_tex_coord0;

layout(constant_id = 0) const int alpha_test_func = 0;
layout(constant_id = 1) const float alpha_test_value = 0.0;
#endif

void main() {
#ifdef USE_ATEST
	float a = texture(diffuseMap, frag_tex_coord0).a;
	if (alpha_test_func == 1) {
		if (a == alpha_test_value)
			discard;
	} else if (alpha_test_func == 2) {
		if (a >= alpha_test_value)
			discard;
	} else if (alpha_test_func == 3) {
		if (a < alpha_test_value)
			discard;
	}
#endif
}
