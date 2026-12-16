#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ps4_shaderbin.h"
#include "ps4_shader_map.h"

static const char *PS4_ResolveShaderFile(const char *name, int variant, GLenum shaderType)
{
	qboolean isVp = (shaderType == GL_VERTEX_SHADER);
	if (!strcmp(name, "generic")) {
		int idx = ((variant & 1) ? 1 : 0) | ((variant & 2) ? 2 : 0) | ((variant & 8) ? 4 : 0) | ((variant & 16) ? 8 : 0);
		return isVp ? ps4_map_generic_vp[idx] : ps4_map_generic_fp[idx];
	}
	if (!strcmp(name, "fogpass")) {
		int idx = (variant & 1) ? 1 : 0;
		return isVp ? ps4_map_fogpass_vp[idx] : ps4_map_fogpass_fp[idx];
	}
	if (!strcmp(name, "dlight")) {
		int idx = (variant & 1) ? 1 : 0;
		return isVp ? ps4_map_dlight_vp[idx] : ps4_map_dlight_fp[idx];
	}
	if (!strcmp(name, "lightall")) {
		int idx = ((variant & 1) ? 1 : 0) | ((variant & 2) ? 2 : 0) | ((variant & 8) ? 4 : 0) | ((variant & 16) ? 8 : 0) | ((variant & 32) ? 16 : 0);
		return isVp ? ps4_map_lightall_vp[idx] : ps4_map_lightall_fp[idx];
	}
	if (!strcmp(name, "shadowfill")) return isVp ? ps4_map_sf_vp : ps4_map_sf_fp;
	if (!strcmp(name, "pshadow"))    return isVp ? ps4_map_ps_vp : ps4_map_ps_fp;
	if (!strcmp(name, "down4x"))     return isVp ? ps4_map_d4_vp : ps4_map_d4_fp;
	if (!strcmp(name, "bokeh"))      return isVp ? ps4_map_bk_vp : ps4_map_bk_fp;
	if (!strcmp(name, "tonemap"))    return isVp ? ps4_map_tm_vp : ps4_map_tm_fp;
	if (!strcmp(name, "calclevels4x")) {
		if (variant == 0) return isVp ? ps4_map_cl0_vp : ps4_map_cl0_fp;
		return isVp ? ps4_map_cl1_vp : ps4_map_cl1_fp;
	}
	return isVp ? ps4_map_tc_vp : ps4_map_tc_fp;
}

qboolean PS4_LoadShaderBinaryNamed(GLuint shader, const char *name, int variant, GLenum shaderType)
{
	const char *fname = PS4_ResolveShaderFile(name, variant, shaderType);
	char path[256];
	FILE *f;
	long fsize;
	GLenum format = 0;
	unsigned char *blob;
	GLint compiled = 0;

	if (!fname || !fname[0]) return qfalse;
	snprintf(path, sizeof(path), "/app0/fixes/shaderbin/%s", fname);
	f = fopen(path, "rb");
	if (!f) {
		printf("[PS4_ShaderBin] fopen failed: %s\n", path);
		return qfalse;
	}
	fseek(f, 0, SEEK_END);
	fsize = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (fsize <= 4) { fclose(f); return qfalse; }
	fread(&format, 4, 1, f);
	size_t blobSize = (size_t)(fsize - 4);
	blob = (unsigned char *)malloc(blobSize);
	if (!blob) { fclose(f); return qfalse; }
	if (fread(blob, 1, blobSize, f) != blobSize) { free(blob); fclose(f); return qfalse; }
	fclose(f);

	qglShaderBinary(1, &shader, format, blob, (GLint)blobSize);
	free(blob);
	qglGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
	return compiled ? qtrue : qfalse;
}

void PS4_ShaderBin_Init(void) {}
void PS4_ShaderBin_Dump(GLuint shader, const char *src, int srcLen, GLenum shaderType) { (void)shader; (void)src; (void)srcLen; (void)shaderType; }
