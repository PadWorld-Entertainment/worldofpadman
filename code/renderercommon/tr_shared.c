/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#include "tr_shared.h"
#include "tr_common.h"

/*
==================
R_ScreenshotFilename
==================
*/
void R_ScreenshotFilename(int lastNumber, char *fileName, int size, const char *ext) {
	int a, b, c, d;

	if (lastNumber < 0 || lastNumber > 9999) {
		Com_sprintf(fileName, size, "screenshots/shot9999%s", ext);
		return;
	}

	a = lastNumber / 1000;
	lastNumber -= a * 1000;
	b = lastNumber / 100;
	lastNumber -= b * 100;
	c = lastNumber / 10;
	lastNumber -= c * 10;
	d = lastNumber;

	Com_sprintf(fileName, size, "screenshots/shot%i%i%i%i%s", a, b, c, d, ext);
}

qboolean R_ParseShaderSun(const char *keyword, const char **text, shaderSun_t *sun) {
	shaderSun_t parsed = {0};
	float values[8];
	int count = 0;
	qboolean valid = qtrue;
	vec3_t angles;

	if (!Q_stricmp(keyword, "q3map_sun")) {
		parsed.type = SHADER_SUN;
	} else if (!Q_stricmp(keyword, "q3map_sunExt")) {
		parsed.type = SHADER_SUN_EXT;
	} else if (!Q_stricmp(keyword, "q3gl2_sun")) {
		parsed.type = SHADER_SUN_GL2;
	} else {
		return qfalse;
	}

	while (1) {
		const char *next = *text;
		const char *token = COM_ParseExt(&next, qfalse);
		char *end;

		if (!strcmp(token, "{") || !strcmp(token, "}")) {
			break;
		}
		*text = next;
		if (!token[0]) {
			break;
		}
		if (count < ARRAY_LEN(values)) {
			float value = strtof(token, &end);

			if (*end || !isfinite(value)) {
				valid = valid && count >= 6;
				value = 0.0f;
			}
			values[count++] = value;
		}
	}

	if (valid && count >= 6 && parsed.type >= sun->type) {
		VectorSet(parsed.light, values[0], values[1], values[2]);
		VectorNormalize(parsed.light);
		VectorScale(parsed.light, values[3], parsed.light);
		VectorSet(angles, -values[5], values[4], 0);
		AngleVectors(angles, parsed.direction, NULL, NULL);

		if (parsed.type == SHADER_SUN_GL2 && count > 6) {
			// Older materials include mapLightScale before sunShadowScale.
			parsed.shadowScale = values[count - 1];
			parsed.hasShadowScale = qtrue;
		}
		*sun = parsed;
	}

	return qtrue;
}

void R_SetMapSunDirection(const shaderSun_t *sun) {
	// Use a local cvar so cgame can read the direction without changing the VM API.
	ri.Cvar_Get("r_mapSunDirection", "", CVAR_ROM | CVAR_PROTECTED);
	ri.Cvar_Set("r_mapSunDirection",
				sun ? va("%.9f %.9f %.9f", sun->direction[0], sun->direction[1], sun->direction[2]) : "");
}
