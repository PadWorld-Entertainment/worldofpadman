#version 450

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
	vec4 normalScale;   // xy = normal strength, z = 1, w = parallax depth
	vec4 specularScale; // rgb = specular tint, a = gloss/smoothness
	vec4 directedLight; // xyz = entity directed light, w = deluxeSpecular
	vec4 ambientLight;  // xyz = entity ambient light, w = parallaxMapOffset
	vec4 lightDir;      // xyz = entity light direction, w = glossType + parallaxShadows*8
	vec4 sunDir;        // xyz = sun direction (object space), w = sunlightMode
	vec4 sunColor;      // rgb = sun color, a = sunShadowScale
	vec4 screenInfo;    // xy = 1/renderWidth, 1/renderHeight, z = sunShadowsActive, w = r_pbr
	vec4 cubeMapInfo;   // xyz = (cubemapOrigin - viewOrigin)/parallaxRadius, w = 1/parallaxRadius
};

layout(set = 1, binding = 0) uniform sampler2D diffuseMap;
layout(set = 1, binding = 1) uniform sampler2D lightMap;
layout(set = 1, binding = 2) uniform sampler2D normalMap;
layout(set = 1, binding = 3) uniform sampler2D deluxeMap;
layout(set = 1, binding = 4) uniform sampler2D specularMap;
layout(set = 1, binding = 5) uniform sampler2D fogMap;
layout(set = 1, binding = 6) uniform sampler2D shadowMap;
layout(set = 1, binding = 7) uniform samplerCube cubeMap;

layout(location = 0) in vec4 frag_color;
layout(location = 1) centroid in vec2 frag_tex_coord0;
layout(location = 2) centroid in vec2 frag_tex_coord1;
layout(location = 3) in vec3 frag_normal;
layout(location = 4) in vec4 frag_tangent;
layout(location = 5) in vec3 frag_view;
layout(location = 6) in vec3 frag_lightdir;
#ifdef USE_FOG
layout(location = 7) in vec2 frag_fog_coord;
#endif

layout(location = 0) out vec4 out_color;

layout(constant_id = 0) const int alpha_test_func = 0;
layout(constant_id = 1) const float alpha_test_value = 0.0;
layout(constant_id = 3) const int alpha_to_coverage = 0;
layout(constant_id = 7) const int discard_mode = 0;
#ifdef USE_FOG
layout(constant_id = 10) const int acff = 0;
#endif
layout(constant_id = 11) const int lightall_flags = 0;

const int FLAG_LIGHTMAP    = 1;
const int FLAG_LIGHTVECTOR = 2;
const int FLAG_LIGHTVERTEX = 4;
const int FLAG_NORMALMAP   = 8;
const int FLAG_PARALLAXMAP = 16;
const int FLAG_DELUXEMAP   = 32;
const int FLAG_SPECULARMAP = 64;
const int FLAG_SHADOWMAP   = 128;
const int FLAG_CUBEMAP     = 256;

vec3 EnvironmentBRDF(float roughness, float NV, vec3 specular) {
	float v = 1.0 - max(roughness, NV);
	v *= v * v;
	return vec3(v) + specular;
}

vec2 ParallaxRayMarch(vec2 uv, vec3 viewTS, float depthScale, float heightBias) {
	const int linearSteps = 8;
	const int binarySteps = 4;

	float z = max(abs(viewTS.z), 0.15);
	vec2 deltaUV = (-viewTS.xy / z) * depthScale / float(linearSteps);
	float layerStep = 1.0 / float(linearSteps);

	vec2 curUV = uv + (-deltaUV * float(linearSteps)) * heightBias;
	float curDepth = 0.0;
	float mapDepth = 1.0 - texture(normalMap, curUV).a;

	for (int i = 0; i < linearSteps; i++) {
		if (curDepth >= mapDepth) {
			break;
		}
		curUV += deltaUV;
		curDepth += layerStep;
		mapDepth = 1.0 - texture(normalMap, curUV).a;
	}

	vec2 stepUV = deltaUV * 0.5;
	float stepDepth = layerStep * 0.5;
	curUV -= stepUV;
	curDepth -= stepDepth;

	for (int i = 0; i < binarySteps; i++) {
		mapDepth = 1.0 - texture(normalMap, curUV).a;
		stepUV *= 0.5;
		stepDepth *= 0.5;
		if (curDepth < mapDepth) {
			curUV += stepUV;
			curDepth += stepDepth;
		} else {
			curUV -= stepUV;
			curDepth -= stepDepth;
		}
	}

	return curUV;
}

float ParallaxShadowFactor(vec2 uv, vec3 lightTS, float depthScale) {
	if (lightTS.z <= 0.05) {
		return 0.25;
	}
	const int steps = 5;
	vec2 deltaUV = (lightTS.xy / max(lightTS.z, 0.2)) * depthScale / float(steps);
	float height0 = texture(normalMap, uv).a;
	float hStep = (1.0 - height0) / float(steps);
	float shadow = 0.0;

	for (int i = 1; i <= steps; i++) {
		float sampleH = texture(normalMap, uv + deltaUV * float(i)).a;
		float rayH = height0 + hStep * float(i);
		if (sampleH > rayH) {
			shadow = max(shadow, (sampleH - rayH) * (1.0 - float(i) / float(steps + 1)));
		}
	}
	return clamp(1.0 - shadow * 4.0, 0.2, 1.0);
}

void main() {
	vec3 N = length(frag_normal) > 1e-5 ? normalize(frag_normal) : vec3(0.0, 0.0, 1.0);
	vec3 T = length(frag_tangent.xyz) > 1e-5 ? normalize(frag_tangent.xyz) : vec3(1.0, 0.0, 0.0);
	T = length(T - N * dot(N, T)) > 1e-5 ? normalize(T - N * dot(N, T)) : T;
	vec3 B = cross(N, T) * (frag_tangent.w < 0.0 ? -1.0 : 1.0);
	mat3 TBN = mat3(T, B, N);

	vec3 V = length(frag_view) > 1e-5 ? normalize(frag_view) : N;
	vec2 tc = frag_tex_coord0;

	int packedParms = int(lightDir.w + 0.5);
	int glossType = packedParms & 7;
	bool parallaxShadows = ((packedParms >> 3) & 1) != 0;

	if ((lightall_flags & FLAG_PARALLAXMAP) != 0 && normalScale.w > 0.0) {
		vec3 viewTS = transpose(TBN) * V;
		tc = ParallaxRayMarch(tc, viewTS, normalScale.w, ambientLight.w);
	}

	vec4 diffuse = texture(diffuseMap, tc);

	if (alpha_to_coverage == 0) {
		if (alpha_test_func == 1) {
			if (diffuse.a == alpha_test_value)
				discard;
		} else if (alpha_test_func == 2) {
			if (diffuse.a >= alpha_test_value)
				discard;
		} else if (alpha_test_func == 3) {
			if (diffuse.a < alpha_test_value)
				discard;
		}
	}

	vec3 worldN = N;
	if ((lightall_flags & FLAG_NORMALMAP) != 0) {
		vec3 nTS = texture(normalMap, tc).xyz * 2.0 - 1.0;
		nTS.xy *= normalScale.xy;
		nTS.z = sqrt(max(1.0 - clamp(dot(nTS.xy, nTS.xy), 0.0, 0.9999), 0.0));
		worldN = normalize(TBN * nTS);
	}

	vec3 L = N;
	vec3 ambient = vec3(0.0);
	vec3 directed = vec3(0.0);

	if ((lightall_flags & FLAG_LIGHTMAP) != 0) {
		vec3 lm = texture(lightMap, frag_tex_coord1).rgb;
		if ((lightall_flags & FLAG_DELUXEMAP) != 0) {
			vec3 rawDeluxe = texture(deluxeMap, frag_tex_coord1).rgb * 2.0 - 1.0;
			L = length(rawDeluxe) > 1e-4 ? normalize(rawDeluxe) : N;
			float geomNL = max(dot(N, L), 0.2);
			ambient = lm * 0.25;
			directed = (lm * 0.75) / geomNL;
		} else {
			ambient = lm;
		}
		if ((lightall_flags & FLAG_LIGHTVECTOR) == 0 && (lightall_flags & FLAG_LIGHTVERTEX) == 0) {
			// Lightmap already encodes surface lighting; frag_color only carries vertex alpha / modulation if any
			ambient *= frag_color.rgb;
			directed *= frag_color.rgb;
		}
	} else if ((lightall_flags & FLAG_LIGHTVECTOR) != 0) {
		L = length(lightDir.xyz) > 1e-4 ? normalize(lightDir.xyz) : vec3(0.0, 0.0, 1.0);
		directed = directedLight.rgb;
		ambient = ambientLight.rgb;
	} else if ((lightall_flags & FLAG_LIGHTVERTEX) != 0) {
		L = length(frag_lightdir) > 1e-4 ? normalize(frag_lightdir) : N;
		if ((lightall_flags & FLAG_DELUXEMAP) != 0) {
			vec3 rawDeluxe = texture(deluxeMap, frag_tex_coord1).rgb * 2.0 - 1.0;
			L = length(rawDeluxe) > 1e-4 ? normalize(rawDeluxe) : L;
		}
		float geomNL = max(dot(N, L), 0.25);
		ambient = frag_color.rgb * 0.25;
		directed = (frag_color.rgb * 0.75) / geomNL;
	}

	float NL = max(dot(worldN, L), 0.0);
	float pShadow = 1.0;
	if (parallaxShadows && (lightall_flags & FLAG_PARALLAXMAP) != 0 && normalScale.w > 0.0) {
		vec3 lightTS = transpose(TBN) * L;
		pShadow = ParallaxShadowFactor(tc, lightTS, normalScale.w);
	}

	vec3 specContrib = vec3(0.0);
	float envRoughness = 0.75;
	vec3 envSpecular = vec3(0.04);
	float NV = max(dot(worldN, V), 0.05);
	bool hasDeluxeSpec = ((lightall_flags & FLAG_DELUXEMAP) != 0 && directedLight.w > 0.0);
	if (((lightall_flags & FLAG_SPECULARMAP) != 0 || hasDeluxeSpec) &&
		((lightall_flags & (FLAG_DELUXEMAP | FLAG_LIGHTVECTOR | FLAG_LIGHTVERTEX)) != 0)) {
		vec4 specSample = ((lightall_flags & FLAG_SPECULARMAP) != 0)
							  ? texture(specularMap, tc) * specularScale
							  : vec4(vec3(directedLight.w * 0.25), 0.35);

		float smoothness;
		if (glossType == 1) {
			smoothness = clamp(specSample.a, 0.05, 0.99);
		} else {
			smoothness = clamp(specSample.a, 0.05, 0.99);
		}
		float roughness = clamp(1.0 - smoothness, 0.04, 1.0);
		float a = roughness * roughness;
		float a2 = a * a;

		vec3 H = length(L + V) > 1e-5 ? normalize(L + V) : worldN;
		float NH = max(dot(worldN, H), 0.0);
		float LH = max(dot(L, H), 0.0);

		float denom = NH * NH * (a2 - 1.0) + 1.0;
		float D = a2 / (3.14159265 * denom * denom + 1e-5);
		vec3 F = specSample.rgb + (1.0 - specSample.rgb) * pow(1.0 - LH, 5.0);
		float k = (roughness + 1.0);
		k = (k * k) * 0.125;
		float G = 1.0 / ((NL * (1.0 - k) + k) * (NV * (1.0 - k) + k) + 1e-4);

		specContrib = min(F * (D * G * 0.25), vec3(4.0)) * NL * directed * pShadow;
		envRoughness = roughness;
		envSpecular = specSample.rgb;
	}

	vec4 base;
	if ((lightall_flags & FLAG_LIGHTMAP) != 0 && (lightall_flags & FLAG_DELUXEMAP) == 0) {
		// Lightmap without deluxemap: retain normal-map detail softly around ambient
		float ndv = (lightall_flags & FLAG_NORMALMAP) != 0 ? mix(0.75, 1.15, max(dot(worldN, V), 0.0)) : 1.0;
		base = vec4(diffuse.rgb * ambient * ndv, diffuse.a * frag_color.a);
	} else {
		base = vec4(diffuse.rgb * (ambient + directed * NL * pShadow) + specContrib, diffuse.a * frag_color.a);
	}

	if ((lightall_flags & FLAG_CUBEMAP) != 0 && cubeMapInfo.w > 0.0) {
		vec3 R = reflect(-V, worldN);
		vec3 parallax = cubeMapInfo.xyz + cubeMapInfo.w * (-V);
		vec3 envColor = textureLod(cubeMap, R + parallax * 0.1, envRoughness * 6.0).rgb;
		vec3 envBrdf = EnvironmentBRDF(envRoughness, NV, envSpecular);
		base.rgb += envColor * envBrdf * 0.35;
	}

	// Keep shadowMap referenced so layout binding remains active across Phase 2/3 transitions
	if ((lightall_flags & FLAG_SHADOWMAP) != 0 && screenInfo.z > 0.5) {
		float shadowVal = texture(shadowMap, gl_FragCoord.xy * screenInfo.xy).r;
		vec3 Lsun = length(sunDir.xyz) > 1e-4 ? normalize(sunDir.xyz) : vec3(0.0, 0.0, 1.0);
		float sunNL = max(dot(worldN, Lsun), 0.0);
		int sunMode = int(sunDir.w + 0.5);

		if (sunMode == 1) {
			float sunFacing = smoothstep(0.0, 0.15, max(dot(N, Lsun), 0.0));
			float litFactor = mix(1.0 - clamp(sunColor.a, 0.0, 0.9), 1.0, shadowVal * sunFacing);
			base.rgb *= litFactor;
		} else if (sunMode >= 2) {
			float shadowFloor = mix(1.0 - clamp(sunColor.a * 0.65, 0.0, 0.75), 1.0, shadowVal);
			vec3 sunSpec = vec3(0.0);
			if ((lightall_flags & FLAG_SPECULARMAP) != 0 && sunNL > 0.0) {
				vec4 specSample = texture(specularMap, tc) * specularScale;
				float roughness = clamp(1.0 - clamp(specSample.a, 0.05, 0.99), 0.04, 1.0);
				float a = roughness * roughness;
				float a2 = a * a;
				vec3 Hsun = length(Lsun + V) > 1e-5 ? normalize(Lsun + V) : worldN;
				float NHsun = max(dot(worldN, Hsun), 0.0);
				float LHsun = max(dot(Lsun, Hsun), 0.0);
				float denomS = NHsun * NHsun * (a2 - 1.0) + 1.0;
				float Dsun = a2 / (3.14159265 * denomS * denomS + 1e-5);
				vec3 Fsun = specSample.rgb + (1.0 - specSample.rgb) * pow(1.0 - LHsun, 5.0);
				sunSpec = min(Fsun * (Dsun * 0.25), vec3(2.0));
			}
			base.rgb = base.rgb * shadowFloor + (diffuse.rgb + sunSpec) * sunColor.rgb * (sunNL * shadowVal * 0.5);
		}
	}

#ifdef USE_FOG
	vec4 fog = texture(fogMap, frag_fog_coord);
	if (acff == 1) {
		base.rgb = base.rgb * (1.0 - fog.w);
	} else if (acff == 2) {
		base = base * (1.0 - fog.w);
	} else if (acff == 3) {
		base.a = base.a * (1.0 - fog.w);
	} else {
		base = mix(base, fog * fogColor, fog.a);
	}
#endif

	if (discard_mode == 1) {
		if (base.a == 0.0) {
			discard;
		}
	} else if (discard_mode == 2) {
		if (dot(base.rgb, base.rgb) == 0.0) {
			discard;
		}
	}

	out_color = base;
}
