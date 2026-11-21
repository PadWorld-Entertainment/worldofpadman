#version 450

layout(push_constant) uniform ToneMapParms {
	vec4 toneLinear;   // x = exp2(min), y = exp2(avg), z = exp2(max), w = invWhite
	vec4 exposureInfo; // x = autoMin, y = autoMax, z = camExpScale, w = packedFlags
	vec4 cameraInfo;   // x = camExpLinear, y = ssaoStrength, z = sunRaysStrength, w = unused
};

layout(set = 0, binding = 0) uniform sampler2D sceneColor;
layout(set = 0, binding = 1) uniform sampler2D levelsMap;
layout(set = 0, binding = 2) uniform sampler2D ssaoMap;
layout(set = 0, binding = 3) uniform sampler2D sunraysMap;

layout(location = 0) in vec2 frag_tex_coord;
layout(location = 0) out vec4 out_color;

float FilmicTonemap(float x) {
	const float SS  = 0.22;
	const float LS  = 0.30;
	const float LA  = 0.10;
	const float TS  = 0.20;
	const float TAN = 0.01;
	const float TAD = 0.30;
	return ((x * (SS * x + LA * LS) + TS * TAN) / (x * (SS * x + LS) + TS * TAD)) - TAN / TAD;
}

void main() {
	int flags = int(exposureInfo.w + 0.5);
	bool toneMapOn     = (flags & 1) != 0;
	bool autoExposure  = (flags & 2) != 0;
	bool ssaoOn        = (flags & 4) != 0;
	bool sunRaysOn     = (flags & 8) != 0;
	bool pbrOn         = (flags & 16) != 0;

	vec4 color = texture(sceneColor, frag_tex_coord);

	if (ssaoOn) {
		float ssao = texture(ssaoMap, frag_tex_coord).r;
		color.rgb *= mix(1.0, ssao, cameraInfo.y);
	}

	if (sunRaysOn) {
		color.rgb += texture(sunraysMap, frag_tex_coord).rgb * cameraInfo.z;
	}

	if (toneMapOn) {
		color.rgb *= exposureInfo.z;
		if (pbrOn) {
			color.rgb *= color.rgb;
		}

		float invAvgLum;
		if (autoExposure) {
			vec3 minAvgMax = texture(levelsMap, vec2(0.5)).rgb;
			vec3 logLum = clamp(minAvgMax * 20.0 - 10.0, -exposureInfo.y, -exposureInfo.x);
			invAvgLum = toneLinear.y * exp2(-logLum.y);
		} else {
			invAvgLum = toneLinear.y;
		}

		color.rgb = max(vec3(0.0), color.rgb * invAvgLum - toneLinear.xxx);
		color.r = FilmicTonemap(color.r);
		color.g = FilmicTonemap(color.g);
		color.b = FilmicTonemap(color.b);
		color.rgb = clamp(color.rgb * toneLinear.w, 0.0, 1.0);

		if (pbrOn) {
			color.rgb = sqrt(color.rgb);
		}
	} else {
		color.rgb *= cameraInfo.x;
	}

	out_color = color;
}
