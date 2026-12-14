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
#include "tr_local.h"

backEndData_t *backEndData;
backEndState_t backEnd;


/*
** GL_Bind
*/
void GL_Bind(image_t *image) {
	if (!image) {
		ri.Printf(PRINT_WARNING, "GL_Bind: NULL image\n");
		image = tr.defaultImage;
	}

	if (r_nobind->integer && tr.dlightImage) { // performance evaluation option
		image = tr.dlightImage;
	}

	// if ( glState.currenttextures[glState.currenttmu] != texnum ) {
	image->frameUsed = tr.frameCount;
	vk_update_descriptor(glState.currenttmu + VK_DESC_TEXTURE_BASE, image->descriptor);

	//}
}

/*
** GL_SelectTexture
*/
void GL_SelectTexture(int unit) {

	if (unit >= glConfig.numTextureUnits) {
		ri.Error(ERR_DROP, "GL_SelectTexture: unit = %i", unit);
	}
	glState.currenttmu = unit;
}

/*
** GL_SelectClientTexture
*/

/*
** GL_Cull
*/
void GL_Cull(cullType_t cullType) {
	if (glState.faceCulling == cullType) {
		return;
	}

	glState.faceCulling = cullType;
}

/*
** GL_TexEnv
*/
void GL_TexEnv(GLint env) {
}

/*
** GL_State
**
** This routine is responsible for setting the most commonly changed state
** in Q3.
*/
void GL_State(unsigned stateBits) {
}


static void RB_SetGL2D(void);

/*
================
RB_Hyperspace

A player has predicted a teleport, but hasn't arrived yet
================
*/
static void RB_Hyperspace(void) {
	vkColor_t c;

	if (!backEnd.isHyperspace) {
		// do initialization shit
	}

	if (tess.shader != tr.whiteShader) {
		RB_EndSurface();
		RB_SetGL2D();
		RB_BeginSurface(tr.whiteShader, 0, 0);
	}

#ifdef USE_VBO
	VBO_UnBind();
#endif

	RB_SetGL2D();

	if (r_teleporterFlash->integer == 0) {
		c.rgba[0] = c.rgba[1] = c.rgba[2] = 0; // fade to black
	} else {
		c.rgba[0] = c.rgba[1] = c.rgba[2] = (backEnd.refdef.time & 255); // fade to white
	}
	c.rgba[3] = 255;

	RB_AddQuadStamp2(backEnd.refdef.x, backEnd.refdef.y, backEnd.refdef.width, backEnd.refdef.height, 0.0, 0.0, 0.0,
					 0.0, c);

	RB_EndSurface();

	tess.numIndexes = 0;
	tess.numVertexes = 0;

	backEnd.isHyperspace = qtrue;
}

static void SetViewportAndScissor(void) {
	// Com_Memcpy( vk_world.modelview_transform, backEnd.or.modelMatrix, 64 );
	// vk_update_mvp();
	//  force depth range and viewport/scissor updates
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}

/*
=================
RB_BeginDrawingView

Any mirrored or portaled views have already been drawn, so prepare
to actually render the visible surfaces for this view
=================
*/
static void RB_BeginDrawingView(qboolean clearDepth) {

	// sync with gl if needed
	if (r_finish->integer == 1 && !glState.finishCalled) {
		vk_queue_wait_idle();
		glState.finishCalled = qtrue;
	} else if (r_finish->integer == 0) {
		glState.finishCalled = qtrue;
	}

	// we will need to change the projection matrix before drawing
	// 2D images again
	backEnd.projection2D = qfalse;

	//
	// set the modelview matrix for the viewer
	//
	SetViewportAndScissor();

	if (clearDepth) {
		vk_clear_depth(qtrue);
	}

	if (backEnd.refdef.rdflags & RDF_HYPERSPACE) {
		RB_Hyperspace();
		backEnd.projection2D = qfalse;
		SetViewportAndScissor();
	} else {
		backEnd.isHyperspace = qfalse;
	}

	glState.faceCulling = -1; // force face culling to set next time

	// we will only draw a sun if there was sky rendered in this view
	backEnd.skyRenderedThisView = qfalse;
}

#ifdef USE_PMLIGHT
static void RB_LightingPass(void);
#endif

/*
==================
RB_RenderDrawSurfList
==================
*/
static void RB_RenderDrawSurfList(drawSurf_t *drawSurfs, int numDrawSurfs) {
	shader_t *shader, *oldShader;
	int fogNum;
	int entityNum, oldEntityNum;
	int dlighted;
	qboolean depthRange, isCrosshair;
	int i;
	drawSurf_t *drawSurf;
	unsigned int oldSort;
	int oldCubemapIndex;
#ifdef USE_PMLIGHT
	float oldShaderSort;
#endif
	double originalTime; // -EC-

	// save original time for entity shader offsets
	originalTime = backEnd.refdef.floatTime;

	// draw everything
	oldEntityNum = -1;
	backEnd.currentEntity = &tr.worldEntity;
	oldShader = NULL;
	oldSort = UINT_MAX;
	oldCubemapIndex = -1;
#ifdef USE_PMLIGHT
	oldShaderSort = -1;
#endif
	depthRange = qfalse;

	backEnd.pc.c_surfaces += numDrawSurfs;

	for (i = 0, drawSurf = drawSurfs; i < numDrawSurfs; i++, drawSurf++) {
		if (drawSurf->sort == oldSort && drawSurf->cubemapIndex == oldCubemapIndex) {
			// fast path, same as previous sort
			rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
			continue;
		}

		R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &fogNum, &dlighted);
		if (vk.renderPassIndex == RENDER_PASS_SCREENMAP && entityNum != REFENTITYNUM_WORLD &&
			backEnd.refdef.entities[entityNum].e.renderfx & RF_DEPTHHACK) {
			continue;
		}
		//
		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from separate
		// entities merged into a single batch, like smoke and blood puff sprites
		if (((oldSort ^ drawSurf->sort) & ~QSORT_REFENTITYNUM_MASK) || drawSurf->cubemapIndex != oldCubemapIndex ||
			!shader->entityMergable) {
			// if ( oldShader != NULL ) {
			RB_EndSurface();
			//}
#ifdef USE_PMLIGHT
#define INSERT_POINT SS_FOG
			if (backEnd.refdef.numLitSurfs && oldShaderSort < INSERT_POINT && shader->sort >= INSERT_POINT) {
				// RB_BeginDrawingLitSurfs(); // no need, already setup in RB_BeginDrawingView()
				RB_LightingPass();
				oldEntityNum = -1; // force matrix setup
			}
			oldShaderSort = shader->sort;
#endif
			RB_BeginSurface(shader, fogNum, drawSurf->cubemapIndex);
			oldShader = shader;
		}

		oldSort = drawSurf->sort;
		oldCubemapIndex = drawSurf->cubemapIndex;

		//
		// change the modelview matrix if needed
		//
		if (entityNum != oldEntityNum) {
			depthRange = isCrosshair = qfalse;

			if (entityNum != REFENTITYNUM_WORLD) {
				backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
				backEnd.refdef.floatTime = originalTime - backEnd.currentEntity->e.shaderTime;

				// set up the transformation matrix
				R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.or);
				// set up the dynamic lighting if needed
#ifdef USE_LEGACY_DLIGHTS
#ifdef USE_PMLIGHT
				if (!r_dlightMode->integer)
#endif
					if (backEnd.currentEntity->needDlights) {
						R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.or);
					}
#endif // USE_LEGACY_DLIGHTS
				if (backEnd.currentEntity->e.renderfx & RF_DEPTHHACK) {
					// hack the depth range to prevent view model from poking into walls
					depthRange = qtrue;

					if (backEnd.currentEntity->e.renderfx & RF_CROSSHAIR)
						isCrosshair = qtrue;
				}
			} else {
				backEnd.currentEntity = &tr.worldEntity;
				backEnd.refdef.floatTime = originalTime;
				backEnd.or = backEnd.viewParms.world;
#ifdef USE_LEGACY_DLIGHTS
#ifdef USE_PMLIGHT
				if (!r_dlightMode->integer)
#endif
					R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.or);
#endif // USE_LEGACY_DLIGHTS
			}

			// we have to reset the shaderTime as well otherwise image animations on
			// the world (like water) continue with the wrong frame
			tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;

			Com_Memcpy(vk_world.modelview_transform, backEnd.or.modelMatrix, 64);
			tess.depthRange = depthRange ? DEPTH_RANGE_WEAPON : DEPTH_RANGE_NORMAL;
			vk_update_mvp(NULL);

			//
			// change depthrange. Also change projection matrix so first person weapon does not look like coming
			// out of the screen.
			//

			oldEntityNum = entityNum;
		}

		// add the triangles for this surface
		rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
	}

	// draw the contents of the last shader batch
	if (oldShader != NULL) {
		RB_EndSurface();
	}

	backEnd.refdef.floatTime = originalTime;

	// go back to the world modelview matrix
	Com_Memcpy(vk_world.modelview_transform, backEnd.viewParms.world.modelMatrix, 64);
	tess.depthRange = DEPTH_RANGE_NORMAL;
	// vk_update_mvp();
}

#ifdef USE_PMLIGHT
/*
=================
RB_BeginDrawingLitView
=================
*/
static void RB_BeginDrawingLitSurfs(void) {
	// we will need to change the projection matrix before drawing
	// 2D images again
	backEnd.projection2D = qfalse;

	// we will only draw a sun if there was sky rendered in this view
	backEnd.skyRenderedThisView = qfalse;

	//
	// set the modelview matrix for the viewer
	//
	SetViewportAndScissor();

	glState.faceCulling = -1; // force face culling to set next time
}

/*
==================
RB_RenderLitSurfList
==================
*/
static void RB_RenderLitSurfList(dlight_t *dl) {
	shader_t *shader, *oldShader;
	int fogNum;
	int entityNum, oldEntityNum;
	qboolean depthRange, isCrosshair;
	const litSurf_t *litSurf;
	unsigned int oldSort;
	int oldCubemapIndex;
	double originalTime; // -EC-

	// save original time for entity shader offsets
	originalTime = backEnd.refdef.floatTime;

	// draw everything
	oldEntityNum = -1;
	backEnd.currentEntity = &tr.worldEntity;
	oldShader = NULL;
	oldSort = UINT_MAX;
	oldCubemapIndex = -1;
	depthRange = qfalse;

	tess.dlightUpdateParams = qtrue;

	for (litSurf = dl->head; litSurf; litSurf = litSurf->next) {
		// if ( litSurf->sort == sort ) {
		if (litSurf->sort == oldSort) {
			// fast path, same as previous sort
			rb_surfaceTable[*litSurf->surface](litSurf->surface);
			continue;
		}

		R_DecomposeLitSort(litSurf->sort, &entityNum, &shader, &fogNum);
		if (vk.renderPassIndex == RENDER_PASS_SCREENMAP && entityNum != REFENTITYNUM_WORLD &&
			backEnd.refdef.entities[entityNum].e.renderfx & RF_DEPTHHACK) {
			continue;
		}
		// anything BEFORE opaque is sky/portal, anything AFTER it should never have been added
		// assert( shader->sort == SS_OPAQUE );
		// !!! but MIRRORS can trip that assert, so just do this for now
		// if ( shader->sort < SS_OPAQUE )
		//	continue;

		//
		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from separate
		// entities merged into a single batch, like smoke and blood puff sprites
		if (((oldSort ^ litSurf->sort) & ~QSORT_REFENTITYNUM_MASK) || !shader->entityMergable) {
			if (oldShader != NULL) {
				RB_EndSurface();
			}
			RB_BeginSurface(shader, fogNum, 0);
			oldShader = shader;
		}

		oldSort = litSurf->sort;

		//
		// change the modelview matrix if needed
		//
		if (entityNum != oldEntityNum) {
			depthRange = isCrosshair = qfalse;

			if (entityNum != REFENTITYNUM_WORLD) {
				backEnd.currentEntity = &backEnd.refdef.entities[entityNum];

				backEnd.refdef.floatTime = originalTime - backEnd.currentEntity->e.shaderTime;

				// set up the transformation matrix
				R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.or);

				if (backEnd.currentEntity->e.renderfx & RF_DEPTHHACK) {
					// hack the depth range to prevent view model from poking into walls
					depthRange = qtrue;

					if (backEnd.currentEntity->e.renderfx & RF_CROSSHAIR)
						isCrosshair = qtrue;
				}
			} else {
				backEnd.currentEntity = &tr.worldEntity;
				backEnd.refdef.floatTime = originalTime;
				backEnd.or = backEnd.viewParms.world;
			}

			// we have to reset the shaderTime as well otherwise image animations on
			// the world (like water) continue with the wrong frame
			tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;

			// set up the dynamic lighting
			R_TransformDlights(1, dl, &backEnd.or);
			tess.dlightUpdateParams = qtrue;

			tess.depthRange = depthRange ? DEPTH_RANGE_WEAPON : DEPTH_RANGE_NORMAL;
			Com_Memcpy(vk_world.modelview_transform, backEnd.or.modelMatrix, 64);
			vk_update_mvp(NULL);

			oldEntityNum = entityNum;
		}

		// add the triangles for this surface
		rb_surfaceTable[*litSurf->surface](litSurf->surface);
	}

	// draw the contents of the last shader batch
	if (oldShader != NULL) {
		RB_EndSurface();
	}

	backEnd.refdef.floatTime = originalTime;

	// go back to the world modelview matrix
	Com_Memcpy(vk_world.modelview_transform, backEnd.viewParms.world.modelMatrix, 64);
	tess.depthRange = DEPTH_RANGE_NORMAL;
	// vk_update_mvp();
}
#endif // USE_PMLIGHT

/*
============================================================================

RENDER BACK END FUNCTIONS

============================================================================
*/

/*
================
RB_SetGL2D
================
*/
static void RB_SetGL2D(void) {

	if (backEnd.projection2D) {
		return;
	}

	backEnd.projection2D = qtrue;

	vk_update_mvp(NULL);

	// force depth range and viewport/scissor updates
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;

	// set time for 2D shaders
	backEnd.refdef.time = ri.Milliseconds();
	backEnd.refdef.floatTime = (double)backEnd.refdef.time * 0.001; // -EC-: cast to double
}

/*
=============
RE_StretchRaw

FIXME: not exactly backend
Stretches a raw 32 bit power of 2 bitmap image over the given screen rectangle.
Used for cinematics.
=============
*/
void RE_StretchRaw(int x, int y, int w, int h, int cols, int rows, const byte *data, int client, qboolean dirty) {
	int i, j;
	int start, end;

	if (!tr.registered) {
		return;
	}

	start = 0;
	if (r_speeds->integer) {
		start = ri.Milliseconds();
	}

	// make sure rows and cols are powers of 2
	for (i = 0; (1 << i) < cols; i++) {
	}
	for (j = 0; (1 << j) < rows; j++) {
	}

	if ((1 << i) != cols || (1 << j) != rows) {
		ri.Error(ERR_DROP, "%s(): size not a power of 2: %i by %i", __func__, cols, rows);
	}

	RE_UploadCinematic(w, h, cols, rows, data, client, dirty);

	if (r_speeds->integer) {
		end = ri.Milliseconds();
		ri.Printf(PRINT_ALL, "RE_UploadCinematic( %i, %i ): %i msec\n", cols, rows, end - start);
	}

	tr.cinematicShader->stages[0]->bundle[0].image[0] = tr.scratchImage[client];
	RE_StretchPic(x, y, w, h, 0.5f / cols, 0.5f / rows, 1.0f - 0.5f / cols, 1.0f - 0.5 / rows,
				  tr.cinematicShader->index);
}

void RE_UploadCinematic(int w, int h, int cols, int rows, const byte *data, int client, qboolean dirty) {

	image_t *image;

	if (!tr.scratchImage[client]) {
		tr.scratchImage[client] = R_CreateImage2(va("*scratch%i", client), NULL, data, cols, rows,
												 IMGFLAG_CLAMPTOEDGE | IMGFLAG_RGB | IMGFLAG_NOSCALE);
		return;
	}

	image = tr.scratchImage[client];

	GL_Bind(image);

	// if the scratchImage isn't in the format we want, specify it as a new texture
	if (cols != image->width || rows != image->height) {
		image->width = image->uploadWidth = cols;
		image->height = image->uploadHeight = rows;
		vk_create_image(image, cols, rows, 1);
		vk_upload_image_data(image, 0, 0, cols, rows, 1, data, cols * rows * 4, qfalse);
	} else if (dirty) {
		// otherwise, just subimage upload it so that drivers can tell we are going to be changing
		// it and don't try and do a texture compression
		vk_upload_image_data(image, 0, 0, cols, rows, 1, data, cols * rows * 4, qtrue);
	}
}

/*
=============
RB_SetColor
=============
*/
static const void *RB_SetColor(const void *data) {
	const setColorCommand_t *cmd;

	cmd = (const setColorCommand_t *)data;

	backEnd.color2D.rgba[0] = cmd->color[0] * 255;
	backEnd.color2D.rgba[1] = cmd->color[1] * 255;
	backEnd.color2D.rgba[2] = cmd->color[2] * 255;
	backEnd.color2D.rgba[3] = cmd->color[3] * 255;

	return (const void *)(cmd + 1);
}

/*
=============
RB_StretchPic
=============
*/
static const void *RB_StretchPic(const void *data) {
	const stretchPicCommand_t *cmd;
	shader_t *shader;

	cmd = (const stretchPicCommand_t *)data;

	shader = cmd->shader;
	if (shader != tess.shader) {
		RB_EndSurface();
		backEnd.currentEntity = &backEnd.entity2D;
		RB_SetGL2D(); // set correct shader time before RB_BeginSurface() on 3D->2D transition
		RB_BeginSurface(shader, 0, 0);
	}

#ifdef USE_VBO
	VBO_UnBind();
#endif

	RB_SetGL2D();

	vk_post_process();

	if (r_bloom->integer) {
		vk_bloom();
	}

	RB_AddQuadStamp2(cmd->x, cmd->y, cmd->w, cmd->h, cmd->s1, cmd->t1, cmd->s2, cmd->t2, backEnd.color2D);
	return (const void *)(cmd + 1);
}

#ifdef USE_PMLIGHT
static void RB_LightingPass(void) {
	dlight_t *dl;
	int i;

#ifdef USE_VBO
	// VBO_Flush();
	// tess.allowVBO = qfalse; // for now
#endif

	tess.dlightPass = qtrue;

	for (i = 0; i < backEnd.viewParms.num_dlights; i++) {
		dl = &backEnd.viewParms.dlights[i];
		if (dl->head) {
			tess.light = dl;
			RB_RenderLitSurfList(dl);
		}
	}

	tess.dlightPass = qfalse;

	backEnd.viewParms.num_dlights = 0;
}
#endif

static void transform_to_eye_space(const vec3_t v, vec3_t v_eye) {
	const float *m = backEnd.viewParms.world.modelMatrix;
	v_eye[0] = m[0] * v[0] + m[4] * v[1] + m[8] * v[2] + m[12];
	v_eye[1] = m[1] * v[0] + m[5] * v[1] + m[9] * v[2] + m[13];
	v_eye[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2] + m[14];
};

/*
================
RB_DebugPolygon
================
*/
static void RB_DebugPolygon(int color, int numPoints, float *points) {
	vec3_t pa;
	vec3_t pb;
	vec3_t p;
	vec3_t q;
	vec3_t n;
	int i;

	if (numPoints < 3) {
		return;
	}

	transform_to_eye_space(&points[0], pa);
	transform_to_eye_space(&points[3], pb);
	VectorSubtract(pb, pa, p);

	for (i = 2; i < numPoints; i++) {
		transform_to_eye_space(&points[3 * i], pb);
		VectorSubtract(pb, pa, q);
		CrossProduct(q, p, n);
		if (VectorLength(n) > 1e-5) {
			break;
		}
	}

	if (DotProduct(n, pa) >= 0) {
		return; // discard backfacing polygon
	}

	// Solid shade.
	for (i = 0; i < numPoints; i++) {
		VectorCopy(&points[3 * i], tess.xyz[i]);

		tess.svars.colors[0][i].rgba[0] = (color & 1) ? 255 : 0;
		tess.svars.colors[0][i].rgba[1] = (color & 2) ? 255 : 0;
		tess.svars.colors[0][i].rgba[2] = (color & 4) ? 255 : 0;
		tess.svars.colors[0][i].rgba[3] = 255;
	}
	tess.numVertexes = numPoints;

	tess.numIndexes = 0;
	for (i = 1; i < numPoints - 1; i++) {
		tess.indexes[tess.numIndexes + 0] = 0;
		tess.indexes[tess.numIndexes + 1] = i;
		tess.indexes[tess.numIndexes + 2] = i + 1;
		tess.numIndexes += 3;
	}

	vk_bind_index();
	vk_bind_pipeline(vk.surface_debug_pipeline_solid);
	vk_bind_geometry(TESS_XYZ | TESS_RGBA0 | TESS_ST0);
	vk_draw_geometry(DEPTH_RANGE_NORMAL, qtrue);

	// Outline.
	Com_Memset(tess.svars.colors[0], tr.identityLightByte, numPoints * 2 * sizeof(vkColor_t));

	for (i = 0; i < numPoints; i++) {
		VectorCopy(&points[3 * i], tess.xyz[2 * i]);
		VectorCopy(&points[3 * ((i + 1) % numPoints)], tess.xyz[2 * i + 1]);
	}
	tess.numVertexes = numPoints * 2;
	tess.numIndexes = 0;

	vk_bind_pipeline(vk.surface_debug_pipeline_outline);
	vk_bind_geometry(TESS_XYZ | TESS_RGBA0);
	vk_draw_geometry(DEPTH_RANGE_ZERO, qfalse);
	tess.numVertexes = 0;
}

/*
====================
RB_DebugGraphics

Visualization aid for movement clipping debugging
====================
*/
static void RB_DebugGraphics(void) {

	if (!r_debugSurface->integer) {
		return;
	}

	GL_Bind(tr.whiteImage);
	vk_update_mvp(NULL);
	ri.CM_DrawDebugSurface(RB_DebugPolygon);
}

static qboolean rb_depthIsSunShadow = qfalse;
static qboolean rb_depthIsPshadow = qfalse;
static int rb_activePshadowIdx = 0;
static const pshadow_t *rb_activePshadow = NULL;

static qboolean R_InvertMatrix4(const float m[16], float invOut[16]) {
	float inv[16];
	float det;
	int i;

	inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] +
			 m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
	inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] -
			 m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
	inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] +
			 m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
	inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] -
			  m[12] * m[5] * m[10] + m[12] * m[6] * m[9];

	inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] -
			 m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
	inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] +
			 m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
	inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] -
			 m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
	inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] +
			  m[12] * m[1] * m[10] - m[12] * m[2] * m[9];

	inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] +
			 m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
	inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] -
			 m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
	inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] +
			  m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
	inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] -
			  m[12] * m[1] * m[6] + m[12] * m[2] * m[5];

	inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] -
			 m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
	inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] +
			 m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
	inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] -
			  m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
	inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] +
			  m[8] * m[1] * m[6] - m[8] * m[2] * m[5];

	det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
	if (fabsf(det) < 1e-12f) {
		Com_Memset(invOut, 0, sizeof(float) * 16);
		invOut[0] = invOut[5] = invOut[10] = invOut[15] = 1.0f;
		return qfalse;
	}

	det = 1.0f / det;
	for (i = 0; i < 16; i++) {
		invOut[i] = inv[i] * det;
	}
	return qtrue;
}

static void RB_StageIteratorDepth(void) {
	const shaderStage_t *pStage =
		(tess.shader && tess.shader->numUnfoggedPasses > 0) ? tess.xstages[0] : NULL;
	unsigned atestBits = pStage ? (pStage->stateBits & GLS_ATEST_BITS) : 0;
	int atestFunc = 0;
	float atestVal = 0.0f;
	VkDescriptorSet diffuseDesc = VK_NULL_HANDLE;
	cullType_t cull;

	if (tess.vboIndex != 0) {
		VBO_PrepareQueues();
		tess.vboStage = 0;
	} else {
		RB_DeformTessGeometry();
	}

	if (atestBits != 0 && pStage != NULL) {
		image_t *img;
		switch (atestBits) {
		case GLS_ATEST_GT_0:
			atestFunc = 1;
			atestVal = 0.0f;
			break;
		case GLS_ATEST_LT_80:
			atestFunc = 2;
			atestVal = 0.5f;
			break;
		case GLS_ATEST_GE_80:
			atestFunc = 3;
			atestVal = 0.5f;
			break;
		default:
			atestFunc = 0;
			break;
		}
		if (atestFunc != 0) {
			if (!tess.vboIndex) {
				R_ComputeTexCoords(0, &pStage->bundle[0]);
			}
			img = R_GetAnimatedImage(&pStage->bundle[0]);
			diffuseDesc = (img && img->descriptor) ? img->descriptor : tr.whiteImage->descriptor;
		}
	}

	vk_bind_index();
	vk_bind_geometry(atestFunc ? (TESS_XYZ | TESS_ST0) : TESS_XYZ);

	cull = tess.shader->cullType;
	if (backEnd.viewParms.portalView == PV_MIRROR) {
		if (cull == CT_FRONT_SIDED) {
			cull = CT_BACK_SIDED;
		} else if (cull == CT_BACK_SIDED) {
			cull = CT_FRONT_SIDED;
		}
	}

	vk_draw_depth_geometry(rb_depthIsSunShadow, rb_depthIsPshadow, (atestFunc != 0), cull, atestFunc, atestVal,
						   diffuseDesc);
}

static void RB_StageIteratorPshadow(void) {
	if (rb_activePshadow == NULL) {
		return;
	}

	if (tess.vboIndex != 0) {
		VBO_PrepareQueues();
		tess.vboStage = 0;
	} else {
		RB_DeformTessGeometry();
	}

	vk_bind_index();
	vk_bind_geometry(TESS_XYZ | TESS_NNN);
	vk_draw_pshadow_geometry(rb_activePshadowIdx, rb_activePshadow, NULL);
}

static qboolean RB_ShouldDrawDepthShader(const shader_t *shader) {
	const shaderStage_t *pStage;
	if (!shader || shader->isSky || shader->polygonOffset || (shader->surfaceFlags & SURF_NOIMPACT)) {
		return qfalse;
	}
	if (shader->numUnfoggedPasses <= 0 || shader->stages[0] == NULL) {
		return qfalse;
	}
	pStage = shader->stages[0];
	if ((pStage->stateBits & GLS_DEPTHMASK_TRUE) == 0) {
		return qfalse;
	}
	if (shader->sort > SS_OPAQUE && (pStage->stateBits & GLS_ATEST_BITS) == 0) {
		return qfalse;
	}
	return qtrue;
}

static void RB_RenderDepthSurfList(drawSurf_t *drawSurfs, int numDrawSurfs, qboolean isSunShadow, qboolean isPshadow,
								   int filterEntityNum) {
	shader_t *shader, *oldShader = NULL;
	int fogNum, entityNum, oldEntityNum = -1, dlighted, i;
	drawSurf_t *drawSurf;
	unsigned int oldSort = UINT_MAX;
	double originalTime = backEnd.refdef.floatTime;

	if (numDrawSurfs <= 0 || drawSurfs == NULL) {
		return;
	}

	rb_depthIsSunShadow = isSunShadow;
	rb_depthIsPshadow = isPshadow;
	backEnd.depthPass = qtrue;
	RB_SetStageIteratorOverride(RB_StageIteratorDepth);

	backEnd.currentEntity = &tr.worldEntity;
	Com_Memcpy(vk_world.modelview_transform, backEnd.viewParms.world.modelMatrix, 64);
	tess.depthRange = DEPTH_RANGE_NORMAL;

	for (i = 0, drawSurf = drawSurfs; i < numDrawSurfs; i++, drawSurf++) {
		R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &fogNum, &dlighted);

		if (filterEntityNum >= 0 && entityNum != filterEntityNum) {
			continue;
		}
		if (entityNum != REFENTITYNUM_WORLD &&
			(backEnd.refdef.entities[entityNum].e.renderfx & (RF_DEPTHHACK | RF_NOSHADOW))) {
			continue;
		}
		if (!RB_ShouldDrawDepthShader(shader)) {
			continue;
		}

		if (drawSurf->sort == oldSort) {
			rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
			continue;
		}

		if (((oldSort ^ drawSurf->sort) & ~QSORT_REFENTITYNUM_MASK) || !shader->entityMergable) {
			RB_EndSurface();
			RB_BeginSurface(shader, fogNum, 0);
			oldShader = shader;
		}

		oldSort = drawSurf->sort;

		if (entityNum != oldEntityNum) {
			if (entityNum != REFENTITYNUM_WORLD) {
				backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
				backEnd.refdef.floatTime = originalTime - backEnd.currentEntity->e.shaderTime;
				R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.or);
			} else {
				backEnd.currentEntity = &tr.worldEntity;
				backEnd.refdef.floatTime = originalTime;
				backEnd.or = backEnd.viewParms.world;
			}
			tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;
			Com_Memcpy(vk_world.modelview_transform, backEnd.or.modelMatrix, 64);
			tess.depthRange = DEPTH_RANGE_NORMAL;
			oldEntityNum = entityNum;
		}

		rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
	}

	if (oldShader != NULL) {
		RB_EndSurface();
	}

	RB_SetStageIteratorOverride(NULL);
	backEnd.depthPass = qfalse;
	rb_depthIsSunShadow = qfalse;
	rb_depthIsPshadow = qfalse;

	backEnd.refdef.floatTime = originalTime;
	backEnd.currentEntity = &tr.worldEntity;
	backEnd.or = backEnd.viewParms.world;
	Com_Memcpy(vk_world.modelview_transform, backEnd.viewParms.world.modelMatrix, 64);
	tess.depthRange = DEPTH_RANGE_NORMAL;
}

static void RB_BuildPshadowView(const pshadow_t *ps, viewParms_t *outParms) {
	float left = -ps->viewRadius;
	float right = ps->viewRadius;
	float bottom = -ps->viewRadius;
	float top = ps->viewRadius;
	float zNear = 1.0f;
	float zFar = ps->lightRadius * 2.0f + 128.0f;
	float viewerMatrix[16];
	static const float flip[16] = {0, 0, -1, 0, -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1};

	Com_Memset(outParms, 0, sizeof(*outParms));
	VectorCopy(ps->lightOrigin, outParms->or.origin);
	VectorCopy(ps->lightViewAxis[0], outParms->or.axis[0]);
	VectorCopy(ps->lightViewAxis[1], outParms->or.axis[1]);
	VectorCopy(ps->lightViewAxis[2], outParms->or.axis[2]);
	outParms->isShadowMap = qtrue;
	outParms->portalView = PV_NONE;
	outParms->zFar = zFar;

	viewerMatrix[0] = outParms->or.axis[0][0];
	viewerMatrix[4] = outParms->or.axis[0][1];
	viewerMatrix[8] = outParms->or.axis[0][2];
	viewerMatrix[12] = -outParms->or.origin[0] * viewerMatrix[0] - outParms->or.origin[1] * viewerMatrix[4] -
					   outParms->or.origin[2] * viewerMatrix[8];

	viewerMatrix[1] = outParms->or.axis[1][0];
	viewerMatrix[5] = outParms->or.axis[1][1];
	viewerMatrix[9] = outParms->or.axis[1][2];
	viewerMatrix[13] = -outParms->or.origin[0] * viewerMatrix[1] - outParms->or.origin[1] * viewerMatrix[5] -
					   outParms->or.origin[2] * viewerMatrix[9];

	viewerMatrix[2] = outParms->or.axis[2][0];
	viewerMatrix[6] = outParms->or.axis[2][1];
	viewerMatrix[10] = outParms->or.axis[2][2];
	viewerMatrix[14] = -outParms->or.origin[0] * viewerMatrix[2] - outParms->or.origin[1] * viewerMatrix[6] -
					   outParms->or.origin[2] * viewerMatrix[10];

	viewerMatrix[3] = 0.0f;
	viewerMatrix[7] = 0.0f;
	viewerMatrix[11] = 0.0f;
	viewerMatrix[15] = 1.0f;

	VectorCopy(outParms->or.origin, outParms->world.origin);
	outParms->world.axis[0][0] = outParms->world.axis[1][1] = outParms->world.axis[2][2] = 1.0f;
	VectorCopy(outParms->or.origin, outParms->world.viewOrigin);
	myGlMultMatrix(viewerMatrix, flip, outParms->world.modelMatrix);

	Com_Memset(outParms->projectionMatrix, 0, sizeof(outParms->projectionMatrix));
	outParms->projectionMatrix[0] = 2.0f / (right - left);
	outParms->projectionMatrix[5] = 2.0f / (top - bottom);
	outParms->projectionMatrix[10] = -1.0f / (zFar - zNear);
	outParms->projectionMatrix[12] = -(right + left) / (right - left);
	outParms->projectionMatrix[13] = -(top + bottom) / (top - bottom);
	outParms->projectionMatrix[14] = -zNear / (zFar - zNear);
	outParms->projectionMatrix[15] = 1.0f;
}

static void RB_RenderPshadowProjections(drawSurf_t *drawSurfs, int numDrawSurfs) {
	int p, i;
	double originalTime = backEnd.refdef.floatTime;

	if (backEnd.refdef.numPshadows <= 0 || numDrawSurfs <= 0 || drawSurfs == NULL) {
		return;
	}

	SetViewportAndScissor();
	backEnd.currentEntity = &tr.worldEntity;
	backEnd.or = backEnd.viewParms.world;
	Com_Memcpy(vk_world.modelview_transform, backEnd.viewParms.world.modelMatrix, 64);
	tess.depthRange = DEPTH_RANGE_NORMAL;

	RB_SetStageIteratorOverride(RB_StageIteratorPshadow);

	for (p = 0; p < backEnd.refdef.numPshadows; p++) {
		shader_t *shader, *oldShader = NULL;
		unsigned int oldSort = UINT_MAX;
		int fogNum, entityNum, dlighted;

		rb_activePshadowIdx = p;
		rb_activePshadow = &backEnd.refdef.pshadows[p];

		for (i = 0; i < numDrawSurfs; i++) {
			drawSurf_t *drawSurf = &drawSurfs[i];
			R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &fogNum, &dlighted);

			if (entityNum != REFENTITYNUM_WORLD) {
				continue;
			}
			if (shader->sort > SS_OPAQUE || !RB_ShouldDrawDepthShader(shader)) {
				continue;
			}

			if (drawSurf->sort == oldSort) {
				rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
				continue;
			}

			if ((oldSort ^ drawSurf->sort) & ~QSORT_REFENTITYNUM_MASK) {
				RB_EndSurface();
				RB_BeginSurface(shader, fogNum, 0);
				oldShader = shader;
			}
			oldSort = drawSurf->sort;
			rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
		}

		if (oldShader != NULL) {
			RB_EndSurface();
		}
	}

	RB_SetStageIteratorOverride(NULL);
	rb_activePshadow = NULL;
	backEnd.refdef.floatTime = originalTime;
}

/*
=============
RB_DrawSurfs
=============
*/
static const void *RB_DrawSurfs(const void *data) {
	const drawSurfsCommand_t *cmd;
	qboolean useDepthPrepass;

	// finish any 2D drawing if needed
	RB_EndSurface();

	cmd = (const drawSurfsCommand_t *)data;

	backEnd.refdef = cmd->refdef;
	backEnd.viewParms = cmd->viewParms;
	backEnd.sunShadowsActive = qfalse;
	backEnd.ssaoActive = qfalse;
	backEnd.depthPrepassRan = qfalse;
	backEnd.depthPass = qfalse;

#ifdef USE_VBO
	VBO_UnBind();
#endif

	useDepthPrepass = (vk.fboActive && vk.renderPassIndex != RENDER_PASS_SCREENMAP && !cmd->viewParms.isCubemap &&
					   !(cmd->refdef.rdflags & RDF_NOWORLDMODEL) && cmd->numDrawSurfs > 0 &&
					   (r_depthPrepass->integer || cmd->refdef.sunShadowsActive || cmd->refdef.numPshadows > 0 ||
						r_ssao->integer))
						  ? qtrue
						  : qfalse;

	if (useDepthPrepass) {
		viewParms_t savedViewParms = backEnd.viewParms;

		backEnd.depthPrepassRan = qtrue;
		vk_end_render_pass();

		// 1. Depth prepass for scene depth buffer
		vk_begin_depth_prepass();
		RB_RenderDepthSurfList(cmd->drawSurfs, cmd->numDrawSurfs, qfalse, qfalse, -1);
		vk_end_render_pass();

		if (cmd->refdef.sunShadowsActive || r_ssao->integer) {
			vk_run_depth_resolve();
		}

		// 1b. Screen-space ambient occlusion
		if (r_ssao->integer) {
			vk_run_ssao(r_znear->value, backEnd.viewParms.zFar, backEnd.viewParms.fovX, backEnd.viewParms.fovY);
			backEnd.ssaoActive = qtrue;
		}

		// 2. Cascaded sun shadow maps + screen-space shadowmask (+ optional depth-aware blur)
		if (cmd->refdef.sunShadowsActive) {
			float proj[16], viewProj[16], invViewProj[16];
			int c;

			for (c = 0; c < MAX_SHADOW_CASCADES; c++) {
				backEnd.viewParms = savedViewParms;
				backEnd.viewParms.world = backEnd.refdef.sunShadowWorld[c];
				Com_Memcpy(backEnd.viewParms.projectionMatrix, backEnd.refdef.sunShadowProj[c], sizeof(proj));
				backEnd.viewParms.isShadowMap = qtrue;
				backEnd.viewParms.portalView = PV_NONE;

				vk_begin_sun_shadow_pass(c);
				RB_RenderDepthSurfList(backEnd.refdef.drawSurfs + backEnd.refdef.firstSunShadowSurf[c],
									   backEnd.refdef.numSunShadowSurfs[c], qtrue, qfalse, -1);
				vk_end_render_pass();
			}

			backEnd.viewParms = savedViewParms;

			Com_Memcpy(proj, backEnd.viewParms.projectionMatrix, sizeof(proj));
			proj[5] = -proj[5];
			myGlMultMatrix(backEnd.viewParms.world.modelMatrix, proj, viewProj);
			R_InvertMatrix4(viewProj, invViewProj);

			vk_run_shadowmask(invViewProj, backEnd.refdef.sunShadowMvp, backEnd.viewParms.or.origin, r_znear->value,
							  backEnd.viewParms.zFar);
			if (r_shadowBlur->integer) {
				vk_run_shadow_blur(r_znear->value, backEnd.viewParms.zFar);
			}
			backEnd.sunShadowsActive = qtrue;
		}

		// 3. Entity projected shadow depth maps
		if (cmd->refdef.numPshadows > 0) {
			int p;
			for (p = 0; p < cmd->refdef.numPshadows; p++) {
				viewParms_t psParms;
				RB_BuildPshadowView(&cmd->refdef.pshadows[p], &psParms);
				backEnd.viewParms = psParms;
				vk_begin_pshadow_pass(p);
				RB_RenderDepthSurfList(cmd->drawSurfs, cmd->numDrawSurfs, qfalse, qtrue,
									   cmd->refdef.pshadows[p].entityNums[0]);
				vk_end_render_pass();
			}
			backEnd.viewParms = savedViewParms;
		}

		vk_begin_main_load_render_pass();
		RB_BeginDrawingView(qfalse);
	} else {
		// clear the z buffer, set the modelview, etc
		RB_BeginDrawingView(qtrue);
	}

	RB_RenderDrawSurfList(cmd->drawSurfs, cmd->numDrawSurfs);

	if (useDepthPrepass && cmd->refdef.numPshadows > 0) {
		RB_RenderPshadowProjections(cmd->drawSurfs, cmd->numDrawSurfs);
	}

#ifdef USE_VBO
	VBO_UnBind();
#endif

	if (r_drawSun->integer) {
		RB_DrawSun(0.1f, tr.sunShader);
	}

	// darken down any stencil shadows
	RB_ShadowFinish();

	// add light flares on lights that aren't obscured
	RB_RenderFlares();

#ifdef USE_PMLIGHT
	if (backEnd.refdef.numLitSurfs) {
		RB_BeginDrawingLitSurfs();
		RB_LightingPass();
	}
#endif

	// draw main system development information (surface outlines, etc)
	RB_DebugGraphics();

	if (cmd->refdef.switchRenderPass) {
		vk_end_render_pass();
		vk_begin_main_render_pass();
		backEnd.screenMapDone = qtrue;
	}

	backEnd.sunShadowsActive = qfalse;
	// TODO Maybe check for rdf_noworld stuff but q3mme has full 3d ui
	backEnd.doneSurfaces = qtrue; // for bloom

	return (const void *)(cmd + 1);
}

/*
=============
RB_DrawBuffer
=============
*/
static const void *RB_DrawBuffer(const void *data) {
	const drawBufferCommand_t *cmd;

	cmd = (const drawBufferCommand_t *)data;

	vk_begin_frame();

	tess.depthRange = DEPTH_RANGE_NORMAL;

	// force depth range and viewport/scissor updates
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;

	if (r_clear->integer && vk.clearAttachment) {
		const vec4_t color = {1, 0, 0.5, 1};
		backEnd.projection2D = qtrue; // to ensure we have viewport that occupies entire window
		vk_clear_color(color);
		backEnd.projection2D = qfalse;
	}

	return (const void *)(cmd + 1);
}

/*
===============
RB_ShowImages

Draw all the images to the screen, on top of whatever
was there.  This is used to test for texture thrashing.

Also called by RE_EndRegistration
===============
*/
void RB_ShowImages(void) {
	int i;

	RB_SetGL2D();

	// draw full-screen quad
	tess.numVertexes = 4;

	tess.svars.colors[0][0].u32 = ~0U; // 255-255-255-255
	tess.svars.colors[0][1].u32 = ~0U;
	tess.svars.colors[0][2].u32 = ~0U;
	tess.svars.colors[0][3].u32 = ~0U;

	tess.svars.texcoords[0][0][0] = 0.0f;
	tess.svars.texcoords[0][0][1] = 0.0f;

	tess.svars.texcoords[0][1][0] = 1.0f;
	tess.svars.texcoords[0][1][1] = 0.0f;

	tess.svars.texcoords[0][2][0] = 0.0f;
	tess.svars.texcoords[0][2][1] = 1.0f;

	tess.svars.texcoords[0][3][0] = 1.0f;
	tess.svars.texcoords[0][3][1] = 1.0f;

	tess.svars.texcoordPtr[0] = tess.svars.texcoords[0];

	tess.xyz[0][0] = 0.0f;
	tess.xyz[0][1] = 0.0f;

	tess.xyz[1][0] = (float)glConfig.vidWidth;
	tess.xyz[1][1] = 0.0f;

	tess.xyz[2][0] = 0.0f;
	tess.xyz[2][1] = (float)glConfig.vidHeight;

	tess.xyz[3][0] = (float)glConfig.vidWidth;
	tess.xyz[3][1] = (float)glConfig.vidHeight;

	vk_bind_pipeline(vk.images_debug_pipeline2);
	vk_bind_geometry(TESS_XYZ | TESS_RGBA0 | TESS_ST0);
	vk_draw_geometry(DEPTH_RANGE_NORMAL, qfalse);

	for (i = 0; i < tr.numImages; i++) {
		image_t *image = tr.images[i];

		float w = glConfig.vidWidth / 20;
		float h = glConfig.vidHeight / 15;
		float x = i % 20 * w;
		float y = i / 20 * h;

		// show in proportional size in mode 2
		if (r_showImages->integer == 2) {
			w *= image->uploadWidth / 512.0f;
			h *= image->uploadHeight / 512.0f;
		}

		tess.xyz[0][0] = x;
		tess.xyz[0][1] = y;

		tess.xyz[1][0] = x + w;
		tess.xyz[1][1] = y;

		tess.xyz[2][0] = x;
		tess.xyz[2][1] = y + h;

		tess.xyz[3][0] = x + w;
		tess.xyz[3][1] = y + h;

		GL_Bind(image);
		vk_bind_pipeline(vk.images_debug_pipeline);
		vk_bind_geometry(TESS_XYZ);
		vk_draw_geometry(DEPTH_RANGE_NORMAL, qfalse);
	}

	tess.numIndexes = 0;
	tess.numVertexes = 0;
}

/*
=============
RB_ColorMask
=============
*/
static const void *RB_ColorMask(const void *data) {
	const colorMaskCommand_t *cmd = data;

	RB_EndSurface();
	vk_set_color_mask(cmd->rgba[0] != 0, cmd->rgba[1] != 0, cmd->rgba[2] != 0, cmd->rgba[3] != 0);

	return (const void *)(cmd + 1);
}

/*
=============
RB_ClearDepth
=============
*/
static const void *RB_ClearDepth(const void *data) {
	const clearDepthCommand_t *cmd = data;

	RB_EndSurface();

	vk_clear_depth(r_shadows->integer == 2 ? qtrue : qfalse);

	return (const void *)(cmd + 1);
}

/*
=============
RB_ClearColor
=============
*/
static const void *RB_ClearColor(const void *data) {
	const clearColorCommand_t *cmd = data;

	backEnd.projection2D = qtrue;
	vk_clear_color(colorBlack);
	backEnd.projection2D = qfalse;

	return (const void *)(cmd + 1);
}

/*
=============
RB_FinishBloom
=============
*/
static const void *RB_FinishBloom(const void *data) {
	const finishBloomCommand_t *cmd = data;

	RB_EndSurface();

	if (r_bloom->integer) {
		vk_bloom();
	}

	// texture swapping test
	if (r_showImages->integer) {
		RB_ShowImages();
	}

	backEnd.drawConsole = qtrue;

	return (const void *)(cmd + 1);
}

static const void *RB_SwapBuffers(const void *data) {

	const swapBuffersCommand_t *cmd;

	// finish any 2D drawing if needed
	RB_EndSurface();

	// texture swapping test
	if (r_showImages->integer && !backEnd.drawConsole) {
		RB_ShowImages();
	}

	cmd = (const swapBuffersCommand_t *)data;

	tr.needScreenMap = 0;

	vk_end_frame();

	if (backEnd.doneSurfaces && !glState.finishCalled) {
		vk_queue_wait_idle();
	}

	if (backEnd.screenshotMask && vk.cmd->waitForFence) {
		if (backEnd.screenshotMask & SCREENSHOT_TGA && backEnd.screenshotTGA[0]) {
			RB_TakeScreenshot(0, 0, gls.captureWidth, gls.captureHeight, backEnd.screenshotTGA);
			if (!backEnd.screenShotTGAsilent) {
				ri.Printf(PRINT_ALL, "Wrote %s\n", backEnd.screenshotTGA);
			}
		}
		if (backEnd.screenshotMask & SCREENSHOT_JPG && backEnd.screenshotJPG[0]) {
			RB_TakeScreenshotJPEG(0, 0, gls.captureWidth, gls.captureHeight, backEnd.screenshotJPG);
			if (!backEnd.screenShotJPGsilent) {
				ri.Printf(PRINT_ALL, "Wrote %s\n", backEnd.screenshotJPG);
			}
		}
		if (backEnd.screenshotMask & SCREENSHOT_PNG && backEnd.screenshotPNG[0]) {
			RB_TakeScreenshotPNG(0, 0, gls.captureWidth, gls.captureHeight, backEnd.screenshotPNG);
			if (!backEnd.screenShotPNGsilent) {
				ri.Printf(PRINT_ALL, "Wrote %s\n", backEnd.screenshotPNG);
			}
		}
		if (backEnd.screenshotMask & SCREENSHOT_BMP &&
			(backEnd.screenshotBMP[0] || (backEnd.screenshotMask & SCREENSHOT_BMP_CLIPBOARD))) {
			RB_TakeScreenshotBMP(0, 0, gls.captureWidth, gls.captureHeight, backEnd.screenshotBMP,
								 backEnd.screenshotMask & SCREENSHOT_BMP_CLIPBOARD);
			if (!backEnd.screenShotBMPsilent) {
				ri.Printf(PRINT_ALL, "Wrote %s\n", backEnd.screenshotBMP);
			}
		}
		if (backEnd.screenshotMask & SCREENSHOT_AVI) {
			RB_TakeVideoFrameCmd(&backEnd.vcmd);
		}

		backEnd.screenshotPNG[0] = '\0';
		backEnd.screenshotJPG[0] = '\0';
		backEnd.screenshotTGA[0] = '\0';
		backEnd.screenshotBMP[0] = '\0';
		backEnd.screenshotMask = 0;
	}

	vk_present_frame();

	backEnd.projection2D = qfalse;
	backEnd.doneSurfaces = qfalse;
	backEnd.drawConsole = qfalse;
	backEnd.doneBloom = qfalse;
	backEnd.donePostProcess = qfalse;
	backEnd.ssaoActive = qfalse;
	backEnd.depthPrepassRan = qfalse;
	backEnd.depthPass = qfalse;

	return (const void *)(cmd + 1);
}

/*
====================
RB_ExecuteRenderCommands
====================
*/
void RB_ExecuteRenderCommands(const void *data) {

	backEnd.pc.msec = ri.Milliseconds();

	while (1) {
		data = PADP(data, sizeof(void *));

		switch (*(const int *)data) {
		case RC_SET_COLOR:
			data = RB_SetColor(data);
			break;
		case RC_STRETCH_PIC:
			data = RB_StretchPic(data);
			break;
		case RC_DRAW_SURFS:
			data = RB_DrawSurfs(data);
			break;
		case RC_DRAW_BUFFER:
			data = RB_DrawBuffer(data);
			break;
		case RC_SWAP_BUFFERS:
			data = RB_SwapBuffers(data);
			break;
		case RC_FINISHBLOOM:
			data = RB_FinishBloom(data);
			break;
		case RC_COLORMASK:
			data = RB_ColorMask(data);
			break;
		case RC_CLEARDEPTH:
			data = RB_ClearDepth(data);
			break;
		case RC_CLEARCOLOR:
			data = RB_ClearColor(data);
			break;
		case RC_END_OF_LIST:
		default:
			// stop rendering
			vk_end_frame();
//			if (com_errorEntered && (begin_frame_called && !end_frame_called)) {
//				vk_end_frame();
//			}
			return;
		}
	}
}
