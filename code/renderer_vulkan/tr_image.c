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
// tr_image.c
#include "tr_local.h"

static byte s_intensitytable[256];
static unsigned char s_gammatable[256];

#define OffsetByteToFloat(a) ((float)(a)*1.0f / 127.5f - 1.0f)
#define FloatToOffsetByte(a) (byte)((a)*127.5f + 128.0f)
#ifndef CLAMP
#define CLAMP(a, b, c) ((a) < (b) ? (b) : ((a) > (c) ? (c) : (a)))
#endif


GLint gl_filter_min = GL_LINEAR_MIPMAP_NEAREST;
GLint gl_filter_max = GL_LINEAR;

#define FILE_HASH_SIZE 1024
static image_t *hashTable[FILE_HASH_SIZE];

/*
================
return a hash value for the filename
================
*/
#define generateHashValue(fname) Com_GenerateHashValue((fname), FILE_HASH_SIZE)

/*
** R_GammaCorrect
*/
void R_GammaCorrect(byte *buffer, int bufSize) {
	int i;
	if (vk.capture.image != VK_NULL_HANDLE)
		return;
	if (!gls.deviceSupportsGamma)
		return;
	for (i = 0; i < bufSize; i++) {
		buffer[i] = s_gammatable[buffer[i]];
	}
}

typedef struct {
	const char *name;
	GLint minimize, maximize;
} textureMode_t;

static const textureMode_t modes[] = {{"GL_NEAREST", GL_NEAREST, GL_NEAREST},
									  {"GL_LINEAR", GL_LINEAR, GL_LINEAR},
									  {"GL_NEAREST_MIPMAP_NEAREST", GL_NEAREST_MIPMAP_NEAREST, GL_NEAREST},
									  {"GL_LINEAR_MIPMAP_NEAREST", GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR},
									  {"GL_NEAREST_MIPMAP_LINEAR", GL_NEAREST_MIPMAP_LINEAR, GL_NEAREST},
									  {"GL_LINEAR_MIPMAP_LINEAR", GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR}};

/*
===============
GL_TextureMode
===============
*/
void GL_TextureMode(const char *string) {
	const textureMode_t *mode;
	image_t *img;
	int i;

	mode = NULL;
	for (i = 0; i < ARRAY_LEN(modes); i++) {
		if (!Q_stricmp(modes[i].name, string)) {
			mode = &modes[i];
			break;
		}
	}

	if (mode == NULL) {
		ri.Printf(PRINT_ALL, "bad texture filter name '%s'\n", string);
		return;
	}

	gl_filter_min = mode->minimize;
	gl_filter_max = mode->maximize;

	if (gl_filter_min == vk.samplers.filter_min && gl_filter_max == vk.samplers.filter_max) {
		return;
	}
	vk_wait_idle();
	vk_destroy_samplers();

	vk.samplers.filter_min = gl_filter_min;
	vk.samplers.filter_max = gl_filter_max;
	vk_update_attachment_descriptors();
	for (i = 0; i < tr.numImages; i++) {
		img = tr.images[i];
		if (img->flags & IMGFLAG_MIPMAP) {
			vk_update_descriptor_set(img, qtrue);
		}
	}
}

/*
===============
R_SumOfUsedImages
===============
*/
int R_SumOfUsedImages(void) {
	const image_t *img;
	int i, total = 0;

	for (i = 0; i < tr.numImages; i++) {
		img = tr.images[i];
		if (img->frameUsed == tr.frameCount) {
			total += img->uploadWidth * img->uploadHeight;
		}
	}

	return total;
}

/*
===============
R_ImageList_f
===============
*/
void R_ImageList_f(void) {
	const image_t *image;
	int i, estTotalSize = 0;
	char *name, buf[MAX_QPATH * 2 + 5];

	ri.Printf(PRINT_ALL, "\n -n- --w-- --h-- type  -size- --name-------\n");

	for (i = 0; i < tr.numImages; i++) {
		const char *format = "???? ";
		const char *sizeSuffix;
		int estSize;
		int displaySize;

		image = tr.images[i];
		estSize = image->uploadHeight * image->uploadWidth;

		switch (image->internalFormat) {
		case VK_FORMAT_B8G8R8A8_UNORM:
			format = "BGRA ";
			estSize *= 4;
			break;
		case VK_FORMAT_R8G8B8A8_UNORM:
			format = "RGBA ";
			estSize *= 4;
			break;
		case VK_FORMAT_R8G8B8_UNORM:
			format = "RGB  ";
			estSize *= 3;
			break;
		case VK_FORMAT_B4G4R4A4_UNORM_PACK16:
			format = "RGBA ";
			estSize *= 2;
			break;
		case VK_FORMAT_A1R5G5B5_UNORM_PACK16:
			format = "RGB  ";
			estSize *= 2;
			break;
		}

		// mipmap adds about 50%
		if (image->flags & IMGFLAG_MIPMAP)
			estSize += estSize / 2;

		sizeSuffix = "b ";
		displaySize = estSize;

		if (displaySize >= 2048) {
			displaySize = (displaySize + 1023) / 1024;
			sizeSuffix = "kb";
		}

		if (displaySize >= 2048) {
			displaySize = (displaySize + 1023) / 1024;
			sizeSuffix = "Mb";
		}

		if (displaySize >= 2048) {
			displaySize = (displaySize + 1023) / 1024;
			sizeSuffix = "Gb";
		}

		if (Q_stricmp(image->imgName, image->imgName2) == 0) {
			name = image->imgName;
		} else {
			Com_sprintf(buf, sizeof(buf), "%s => " S_COLOR_YELLOW "%s", image->imgName, image->imgName2);
			name = buf;
		}

		ri.Printf(PRINT_ALL, " %3i %5i %5i %s %4i%s %s\n", i, image->uploadWidth, image->uploadHeight, format,
				  displaySize, sizeSuffix, name);
		estTotalSize += estSize;
	}

	ri.Printf(PRINT_ALL, " -----------------------\n");
	ri.Printf(PRINT_ALL, " approx %i kbytes\n", (estTotalSize + 1023) / 1024);
	ri.Printf(PRINT_ALL, " %i total images\n\n", tr.numImages);
}

//=======================================================================

/*
================
ResampleTexture

Used to resample images in a more general than quartering fashion.

This will only be filtered properly if the resampled size
is greater than half the original size.

If a larger shrinking is needed, use the mipmap function
before or after.
================
*/
static void ResampleTexture(const unsigned *in, int inwidth, int inheight, unsigned *out, int outwidth, int outheight) {
	int i, j;
	const unsigned *inrow, *inrow2;
	unsigned frac, fracstep;
	unsigned p1[MAX_TEXTURE_SIZE];
	unsigned p2[MAX_TEXTURE_SIZE];
	byte *pix1, *pix2, *pix3, *pix4;

	if (outwidth > ARRAY_LEN(p1))
		ri.Error(ERR_DROP, "ResampleTexture: max width");

	fracstep = inwidth * 0x10000 / outwidth;

	frac = fracstep >> 2;
	for (i = 0; i < outwidth; i++) {
		p1[i] = 4 * (frac >> 16);
		frac += fracstep;
	}
	frac = 3 * (fracstep >> 2);
	for (i = 0; i < outwidth; i++) {
		p2[i] = 4 * (frac >> 16);
		frac += fracstep;
	}

	for (i = 0; i < outheight; i++, out += outwidth) {
		inrow = in + inwidth * (int)((i + 0.25) * inheight / outheight);
		inrow2 = in + inwidth * (int)((i + 0.75) * inheight / outheight);
		for (j = 0; j < outwidth; j++) {
			pix1 = (byte *)inrow + p1[j];
			pix2 = (byte *)inrow + p2[j];
			pix3 = (byte *)inrow2 + p1[j];
			pix4 = (byte *)inrow2 + p2[j];
			((byte *)(out + j))[0] = (pix1[0] + pix2[0] + pix3[0] + pix4[0]) >> 2;
			((byte *)(out + j))[1] = (pix1[1] + pix2[1] + pix3[1] + pix4[1]) >> 2;
			((byte *)(out + j))[2] = (pix1[2] + pix2[2] + pix3[2] + pix4[2]) >> 2;
			((byte *)(out + j))[3] = (pix1[3] + pix2[3] + pix3[3] + pix4[3]) >> 2;
		}
	}
}

/*
================
R_LightScaleTexture

Scale up the pixel values in a texture to increase the
lighting range
================
*/
static void R_LightScaleTexture(byte *in, int inwidth, int inheight, qboolean only_gamma) {
	if (in == NULL)
		return;

	if (only_gamma) {
		if (!glConfig.deviceSupportsGamma && !vk.fboActive)
		{
			int i, c;
			byte *p;

			p = (byte *)in;

			c = inwidth * inheight;
			for (i = 0; i < c; i++, p += 4) {
				p[0] = s_gammatable[p[0]];
				p[1] = s_gammatable[p[1]];
				p[2] = s_gammatable[p[2]];
			}
		}
	} else {
		int i, c;
		byte *p;

		p = (byte *)in;

		c = inwidth * inheight;

		if (glConfig.deviceSupportsGamma || vk.fboActive)
		{
			for (i = 0; i < c; i++, p += 4) {
				p[0] = s_intensitytable[p[0]];
				p[1] = s_intensitytable[p[1]];
				p[2] = s_intensitytable[p[2]];
			}
		} else {
			for (i = 0; i < c; i++, p += 4) {
				p[0] = s_gammatable[s_intensitytable[p[0]]];
				p[1] = s_gammatable[s_intensitytable[p[1]]];
				p[2] = s_gammatable[s_intensitytable[p[2]]];
			}
		}
	}
}

/*
================
R_MipMap2

Operates in place, quartering the size of the texture
Proper linear filter
================
*/
static void R_MipMap2(unsigned *const out, unsigned *const in, int inWidth, int inHeight) {
	int i, j, k;
	byte *outpix;
	int inWidthMask, inHeightMask;
	int total;
	int outWidth, outHeight;
	unsigned *temp;

	outWidth = inWidth >> 1;
	outHeight = inHeight >> 1;

	if (out == in)
		temp = ri.Hunk_AllocateTempMemory(outWidth * outHeight * 4);
	else
		temp = out;

	inWidthMask = inWidth - 1;
	inHeightMask = inHeight - 1;

	for (i = 0; i < outHeight; i++) {
		for (j = 0; j < outWidth; j++) {
			outpix = (byte *)(temp + i * outWidth + j);
			for (k = 0; k < 4; k++) {
				total = 1 * ((byte *)&in[((i * 2 - 1) & inHeightMask) * inWidth + ((j * 2 - 1) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2 - 1) & inHeightMask) * inWidth + ((j * 2) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2 - 1) & inHeightMask) * inWidth + ((j * 2 + 1) & inWidthMask)])[k] +
						1 * ((byte *)&in[((i * 2 - 1) & inHeightMask) * inWidth + ((j * 2 + 2) & inWidthMask)])[k] +

						2 * ((byte *)&in[((i * 2) & inHeightMask) * inWidth + ((j * 2 - 1) & inWidthMask)])[k] +
						4 * ((byte *)&in[((i * 2) & inHeightMask) * inWidth + ((j * 2) & inWidthMask)])[k] +
						4 * ((byte *)&in[((i * 2) & inHeightMask) * inWidth + ((j * 2 + 1) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2) & inHeightMask) * inWidth + ((j * 2 + 2) & inWidthMask)])[k] +

						2 * ((byte *)&in[((i * 2 + 1) & inHeightMask) * inWidth + ((j * 2 - 1) & inWidthMask)])[k] +
						4 * ((byte *)&in[((i * 2 + 1) & inHeightMask) * inWidth + ((j * 2) & inWidthMask)])[k] +
						4 * ((byte *)&in[((i * 2 + 1) & inHeightMask) * inWidth + ((j * 2 + 1) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2 + 1) & inHeightMask) * inWidth + ((j * 2 + 2) & inWidthMask)])[k] +

						1 * ((byte *)&in[((i * 2 + 2) & inHeightMask) * inWidth + ((j * 2 - 1) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2 + 2) & inHeightMask) * inWidth + ((j * 2) & inWidthMask)])[k] +
						2 * ((byte *)&in[((i * 2 + 2) & inHeightMask) * inWidth + ((j * 2 + 1) & inWidthMask)])[k] +
						1 * ((byte *)&in[((i * 2 + 2) & inHeightMask) * inWidth + ((j * 2 + 2) & inWidthMask)])[k];
				outpix[k] = total / 36;
			}
		}
	}

	if (out == in) {
		Com_Memcpy(out, temp, outWidth * outHeight * 4);
		ri.Hunk_FreeTempMemory(temp);
	}
}

/*
================
R_MipMapNormalHeight

Renormalizing mipmap for tangent-space normal maps (alpha stores height via max filter).
================
*/
static void R_MipMapNormalHeight(const byte *in, byte *out, int width, int height) {
	int i, j;
	int row;

	if (width == 1 && height == 1) {
		return;
	}

	row = width * 4;
	width >>= 1;
	height >>= 1;

	if (width == 0 || height == 0) {
		width += height;
		for (i = 0; i < width; i++, out += 4, in += 8) {
			vec3_t v;
			v[0] = OffsetByteToFloat(in[0]) + OffsetByteToFloat(in[4]);
			v[1] = OffsetByteToFloat(in[1]) + OffsetByteToFloat(in[5]);
			v[2] = OffsetByteToFloat(in[2]) + OffsetByteToFloat(in[6]);
			if (!VectorNormalize2(v, v)) {
				VectorSet(v, 0.0f, 0.0f, 1.0f);
			}
			out[0] = FloatToOffsetByte(v[0]);
			out[1] = FloatToOffsetByte(v[1]);
			out[2] = FloatToOffsetByte(v[2]);
			out[3] = MAX(in[3], in[7]);
		}
		return;
	}

	for (i = 0; i < height; i++, in += row) {
		for (j = 0; j < width; j++, out += 4, in += 8) {
			vec3_t v;

			v[0] = OffsetByteToFloat(in[0]) + OffsetByteToFloat(in[4]) + OffsetByteToFloat(in[row + 0]) +
				   OffsetByteToFloat(in[row + 4]);
			v[1] = OffsetByteToFloat(in[1]) + OffsetByteToFloat(in[5]) + OffsetByteToFloat(in[row + 1]) +
				   OffsetByteToFloat(in[row + 5]);
			v[2] = OffsetByteToFloat(in[2]) + OffsetByteToFloat(in[6]) + OffsetByteToFloat(in[row + 2]) +
				   OffsetByteToFloat(in[row + 6]);

			if (!VectorNormalize2(v, v)) {
				VectorSet(v, 0.0f, 0.0f, 1.0f);
			}

			out[0] = FloatToOffsetByte(v[0]);
			out[1] = FloatToOffsetByte(v[1]);
			out[2] = FloatToOffsetByte(v[2]);
			out[3] = MAX(MAX(in[3], in[7]), MAX(in[row + 3], in[row + 7]));
		}
	}
}

/*
================
R_MipMap

Operates in place, quartering the size of the texture
================
*/
static void R_MipMap(byte *out, byte *in, int width, int height) {
	int i, j;
	int row;

	if (in == NULL)
		return;

	if (!r_simpleMipMaps->integer) {
		R_MipMap2((unsigned *)out, (unsigned *)in, width, height);
		return;
	}

	if (width == 1 && height == 1) {
		return;
	}

	row = width * 4;
	width >>= 1;
	height >>= 1;

	if (width == 0 || height == 0) {
		width += height; // get largest
		for (i = 0; i < width; i++, out += 4, in += 8) {
			out[0] = (in[0] + in[4]) >> 1;
			out[1] = (in[1] + in[5]) >> 1;
			out[2] = (in[2] + in[6]) >> 1;
			out[3] = (in[3] + in[7]) >> 1;
		}
		return;
	}

	for (i = 0; i < height; i++, in += row) {
		for (j = 0; j < width; j++, out += 4, in += 8) {
			out[0] = (in[0] + in[4] + in[row + 0] + in[row + 4]) >> 2;
			out[1] = (in[1] + in[5] + in[row + 1] + in[row + 5]) >> 2;
			out[2] = (in[2] + in[6] + in[row + 2] + in[row + 6]) >> 2;
			out[3] = (in[3] + in[7] + in[row + 3] + in[row + 7]) >> 2;
		}
	}
}

/*
==================
R_BlendOverTexture

Apply a color blend over a set of pixels
==================
*/
static void R_BlendOverTexture(byte *data, int pixelCount, int mipLevel) {

	static const byte blendColors[][4] = {{255, 0, 0, 128},	  {255, 255, 0, 128}, {0, 255, 0, 128},
										  {0, 255, 255, 128}, {0, 0, 255, 128},	  {255, 0, 255, 128}};

	const byte *blend;
	int i;
	int inverseAlpha;
	int premult[3];

	if (data == NULL)
		return;

	if (mipLevel <= 0)
		return;

	blend = blendColors[(mipLevel - 1) % ARRAY_LEN(blendColors)];

	inverseAlpha = 255 - blend[3];
	premult[0] = blend[0] * blend[3];
	premult[1] = blend[1] * blend[3];
	premult[2] = blend[2] * blend[3];

	for (i = 0; i < pixelCount; i++, data += 4) {
		data[0] = (data[0] * inverseAlpha + premult[0]) >> 9;
		data[1] = (data[1] * inverseAlpha + premult[1]) >> 9;
		data[2] = (data[2] * inverseAlpha + premult[2]) >> 9;
	}
}

static qboolean RawImage_HasAlpha(const byte *scan, const int numPixels) {
	int i;

	if (!scan)
		return qtrue;

	for (i = 0; i < numPixels; i++) {
		if (scan[i * 4 + 3] != 255) {
			return qtrue;
		}
	}

	return qfalse;
}

static void RGBAtoYCoCgA(const byte *in, byte *out, int width, int height) {
	int x, y;

	for (y = 0; y < height; y++) {
		const byte *inbyte = in + y * width * 4;
		byte *outbyte = out + y * width * 4;

		for (x = 0; x < width; x++) {
			byte r, g, b, a, _Y, Co, Cg;

			r = *inbyte++;
			g = *inbyte++;
			b = *inbyte++;
			a = *inbyte++;

			_Y = (r >> 2) + (g >> 1) + (b >> 2);
			Co = (r >> 1) - (b >> 1) + 128;
			Cg = -(r >> 2) + (g >> 1) - (b >> 2) + 128;

			*outbyte++ = _Y;
			*outbyte++ = Co;
			*outbyte++ = Cg;
			*outbyte++ = a;
		}
	}
}

static void YCoCgAtoRGBA(const byte *in, byte *out, int width, int height) {
	int x, y;

	for (y = 0; y < height; y++) {
		const byte *inbyte = in + y * width * 4;
		byte *outbyte = out + y * width * 4;

		for (x = 0; x < width; x++) {
			byte a, _Y, Co, Cg;

			_Y = *inbyte++;
			Co = *inbyte++;
			Cg = *inbyte++;
			a = *inbyte++;

			*outbyte++ = CLAMP(_Y + Co - Cg, 0, 255);
			*outbyte++ = CLAMP(_Y + Cg - 128, 0, 255);
			*outbyte++ = CLAMP(_Y - Co - Cg + 256, 0, 255);
			*outbyte++ = a;
		}
	}
}

static void RGBAtoNormal(const byte *in, byte *out, int width, int height, qboolean clampToEdge) {
	int x, y, max;

	max = 1;
	for (y = 0; y < height; y++) {
		const byte *inbyte = in + y * width * 4;
		byte *outbyte = out + y * width * 4 + 3;

		for (x = 0; x < width; x++) {
			byte result = (inbyte[0] >> 2) + (inbyte[1] >> 1) + (inbyte[2] >> 2);
			result = result * result / 255;
			*outbyte = result;
			max = MAX(max, *outbyte);
			outbyte += 4;
			inbyte += 4;
		}
	}

	if (max < 255) {
		for (y = 0; y < height; y++) {
			byte *outbyte = out + y * width * 4 + 3;

			for (x = 0; x < width; x++) {
				*outbyte = *outbyte + (255 - max);
				outbyte += 4;
			}
		}
	}

	for (y = 0; y < height; y++) {
		byte *outbyte = out + y * width * 4;

		for (x = 0; x < width; x++) {
			byte s[9];
			int x2, y2, i;
			vec3_t normal;

			i = 0;
			for (y2 = -1; y2 <= 1; y2++) {
				int src_y = y + y2;

				if (clampToEdge) {
					src_y = CLAMP(src_y, 0, height - 1);
				} else {
					src_y = (src_y + height) % height;
				}

				for (x2 = -1; x2 <= 1; x2++) {
					int src_x = x + x2;

					if (clampToEdge) {
						src_x = CLAMP(src_x, 0, width - 1);
					} else {
						src_x = (src_x + width) % width;
					}

					s[i++] = *(out + (src_y * width + src_x) * 4 + 3);
				}
			}

			normal[0] = s[0] - s[2] + 2 * s[3] - 2 * s[5] + s[6] - s[8];
			normal[1] = s[0] + 2 * s[1] + s[2] - s[6] - 2 * s[7] - s[8];
			normal[2] = s[4] * 4;

			if (!VectorNormalize2(normal, normal)) {
				VectorSet(normal, 0, 0, 1);
			}

			*outbyte++ = FloatToOffsetByte(normal[0]);
			*outbyte++ = FloatToOffsetByte(normal[1]);
			*outbyte++ = FloatToOffsetByte(normal[2]);
			outbyte++;
		}
	}
}

#define COPYSAMPLE(a, b) *(unsigned int *)(a) = *(unsigned int *)(b)

static void DoFCBI(byte *in, byte *out, int width, int height, int component) {
	int x, y;
	byte *outbyte, *inbyte;

	for (y = 2; y < height - 2; y += 2) {
		inbyte = in + (y * width + 2) * 4 + component;
		outbyte = out + (y * width + 2) * 4 + component;

		for (x = 2; x < width - 2; x += 2) {
			*outbyte = *inbyte;
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 3; y < height - 3; y += 2) {
		byte sa, sb, sc, sd, se, sf, sg, sh, si, sj, sk, sl;
		byte *line1, *line2, *line3, *line4;

		x = 3;

		line1 = in + ((y - 3) * width + (x - 1)) * 4 + component;
		line2 = in + ((y - 1) * width + (x - 3)) * 4 + component;
		line3 = in + ((y + 1) * width + (x - 3)) * 4 + component;
		line4 = in + ((y + 3) * width + (x - 1)) * 4 + component;

		sa = *line1;
		line1 += 8;
		sc = *line2;
		line2 += 8;
		sd = *line2;
		line2 += 8;
		se = *line2;
		line2 += 8;
		sg = *line3;
		line3 += 8;
		sh = *line3;
		line3 += 8;
		si = *line3;
		line3 += 8;
		sk = *line4;
		line4 += 8;

		outbyte = out + (y * width + x) * 4 + component;

		for (; x < width - 3; x += 2) {
			int NWd, NEd, NWp, NEp;

			sb = *line1;
			line1 += 8;
			sf = *line2;
			line2 += 8;
			sj = *line3;
			line3 += 8;
			sl = *line4;
			line4 += 8;

			NWp = sd + si;
			NEp = se + sh;
			NWd = abs(sd - si);
			NEd = abs(se - sh);

			if (NWd > 100 || NEd > 100 || abs(NWp - NEp) > 200) {
				if (NWd < NEd)
					*outbyte = NWp >> 1;
				else
					*outbyte = NEp >> 1;
			} else {
				int NWdd, NEdd;

				NEdd = abs(sg + sb - 3 * NEp + sk + sf + NWp);
				NWdd = abs(sa + sj - 3 * NWp + sc + sl + NEp);

				if (NWdd > NEdd)
					*outbyte = NWp >> 1;
				else
					*outbyte = NEp >> 1;
			}

			outbyte += 8;

			sa = sb;
			sc = sd;
			sd = se;
			se = sf;
			sg = sh;
			sh = si;
			si = sj;
			sk = sl;
		}
	}

	for (y = 3; y < height - 3; y += 2) {
		inbyte = out + (y * width + 3) * 4 + component;
		outbyte = in + (y * width + 3) * 4 + component;

		for (x = 3; x < width - 3; x += 2) {
			*outbyte = *inbyte;
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 2; y < height - 3; y++) {
		byte sa, sb, sc, sd, sf, sg, sh, si, sj, sk, sl;
		byte *line1, *line2, *line3, *line4, *line5;

		x = (y + 1) % 2 + 2;

		line1 = in + ((y - 2) * width + (x - 1)) * 4 + component;
		line2 = in + ((y - 1) * width + (x - 2)) * 4 + component;
		line3 = in + ((y)*width + (x - 1)) * 4 + component;
		line4 = in + ((y + 1) * width + (x - 2)) * 4 + component;
		line5 = in + ((y + 2) * width + (x - 1)) * 4 + component;

		sa = *line1;
		line1 += 8;
		sc = *line2;
		line2 += 8;
		sd = *line2;
		line2 += 8;
		sf = *line3;
		line3 += 8;
		sh = *line4;
		line4 += 8;
		si = *line4;
		line4 += 8;
		sk = *line5;
		line5 += 8;

		outbyte = out + (y * width + x) * 4 + component;

		for (; x < width - 3; x += 2) {
			int hd, vd, hp, vp;
			byte se;

			sb = *line1;
			line1 += 8;
			se = *line2;
			line2 += 8;
			sg = *line3;
			line3 += 8;
			sj = *line4;
			line4 += 8;
			sl = *line5;
			line5 += 8;

			hp = sf + sg;
			vp = sd + si;
			hd = abs(sf - sg);
			vd = abs(sd - si);

			if (hd > 100 || vd > 100 || abs(hp - vp) > 200) {
				if (hd < vd)
					*outbyte = hp >> 1;
				else
					*outbyte = vp >> 1;
			} else {
				int hdd, vdd;

				hdd = abs(sc + se - 3 * hp + sh + sj + vp);
				vdd = abs(sa + sk - 3 * vp + sb + sl + hp);

				if (hdd > vdd)
					*outbyte = hp >> 1;
				else
					*outbyte = vp >> 1;
			}

			outbyte += 8;

			sa = sb;
			sc = sd;
			sd = se;
			sf = sg;
			sh = si;
			si = sj;
			sk = sl;
		}
	}
}

static void DoFCBIQuick(byte *in, byte *out, int width, int height, int component) {
	int x, y;
	byte *outbyte, *inbyte;

	for (y = 2; y < height - 2; y += 2) {
		inbyte = in + (y * width + 2) * 4 + component;
		outbyte = out + (y * width + 2) * 4 + component;

		for (x = 2; x < width - 2; x += 2) {
			*outbyte = *inbyte;
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 3; y < height - 4; y += 2) {
		byte sd, se, sh, si;
		byte *line2, *line3;

		x = 3;

		line2 = in + ((y - 1) * width + (x - 1)) * 4 + component;
		line3 = in + ((y + 1) * width + (x - 1)) * 4 + component;

		sd = *line2;
		line2 += 8;
		sh = *line3;
		line3 += 8;

		outbyte = out + (y * width + x) * 4 + component;

		for (; x < width - 4; x += 2) {
			int NWd, NEd, NWp, NEp;

			se = *line2;
			line2 += 8;
			si = *line3;
			line3 += 8;

			NWp = sd + si;
			NEp = se + sh;
			NWd = abs(sd - si);
			NEd = abs(se - sh);

			if (NWd < NEd)
				*outbyte = NWp >> 1;
			else
				*outbyte = NEp >> 1;

			outbyte += 8;

			sd = se;
			sh = si;
		}
	}

	for (y = 3; y < height - 3; y += 2) {
		inbyte = out + (y * width + 3) * 4 + component;
		outbyte = in + (y * width + 3) * 4 + component;

		for (x = 3; x < width - 3; x += 2) {
			*outbyte = *inbyte;
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 2; y < height - 3; y++) {
		byte sd, sf, sg, si;
		byte *line2, *line3, *line4;

		x = (y + 1) % 2 + 2;

		line2 = in + ((y - 1) * width + (x)) * 4 + component;
		line3 = in + ((y)*width + (x - 1)) * 4 + component;
		line4 = in + ((y + 1) * width + (x)) * 4 + component;

		outbyte = out + (y * width + x) * 4 + component;

		sf = *line3;
		line3 += 8;

		for (; x < width - 3; x += 2) {
			int hd, vd, hp, vp;

			sd = *line2;
			line2 += 8;
			sg = *line3;
			line3 += 8;
			si = *line4;
			line4 += 8;

			hp = sf + sg;
			vp = sd + si;
			hd = abs(sf - sg);
			vd = abs(sd - si);

			if (hd < vd)
				*outbyte = hp >> 1;
			else
				*outbyte = vp >> 1;

			outbyte += 8;

			sf = sg;
		}
	}
}

static void DoLinear(byte *in, byte *out, int width, int height) {
	int x, y, i;
	byte *outbyte, *inbyte;

	for (y = 2; y < height - 2; y += 2) {
		x = 2;

		inbyte = in + (y * width + x) * 4;
		outbyte = out + (y * width + x) * 4;

		for (; x < width - 2; x += 2) {
			COPYSAMPLE(outbyte, inbyte);
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 1; y < height - 1; y += 2) {
		byte sd[4] = {0}, se[4] = {0}, sh[4] = {0}, si[4] = {0};
		byte *line2, *line3;

		x = 1;

		line2 = in + ((y - 1) * width + (x - 1)) * 4;
		line3 = in + ((y + 1) * width + (x - 1)) * 4;

		COPYSAMPLE(sd, line2);
		line2 += 8;
		COPYSAMPLE(sh, line3);
		line3 += 8;

		outbyte = out + (y * width + x) * 4;

		for (; x < width - 1; x += 2) {
			COPYSAMPLE(se, line2);
			line2 += 8;
			COPYSAMPLE(si, line3);
			line3 += 8;

			for (i = 0; i < 4; i++) {
				*outbyte++ = (sd[i] + si[i] + se[i] + sh[i]) >> 2;
			}

			outbyte += 4;

			COPYSAMPLE(sd, se);
			COPYSAMPLE(sh, si);
		}
	}

	for (y = 1; y < height - 1; y += 2) {
		x = 1;

		inbyte = out + (y * width + x) * 4;
		outbyte = in + (y * width + x) * 4;

		for (; x < width - 1; x += 2) {
			COPYSAMPLE(outbyte, inbyte);
			outbyte += 8;
			inbyte += 8;
		}
	}

	for (y = 1; y < height - 1; y++) {
		byte sd[4], sf[4], sg[4], si[4];
		byte *line2, *line3, *line4;

		x = y % 2 + 1;

		line2 = in + ((y - 1) * width + (x)) * 4;
		line3 = in + ((y)*width + (x - 1)) * 4;
		line4 = in + ((y + 1) * width + (x)) * 4;

		COPYSAMPLE(sf, line3);
		line3 += 8;

		outbyte = out + (y * width + x) * 4;

		for (; x < width - 1; x += 2) {
			COPYSAMPLE(sd, line2);
			line2 += 8;
			COPYSAMPLE(sg, line3);
			line3 += 8;
			COPYSAMPLE(si, line4);
			line4 += 8;

			for (i = 0; i < 4; i++) {
				*outbyte++ = (sf[i] + sg[i] + sd[i] + si[i]) >> 2;
			}

			outbyte += 4;

			COPYSAMPLE(sf, sg);
		}
	}
}

static void ExpandHalfTextureToGrid(byte *data, int width, int height) {
	int x, y;

	for (y = height / 2; y > 0; y--) {
		byte *outbyte = data + ((y * 2 - 1) * (width)-2) * 4;
		byte *inbyte = data + (y * (width / 2) - 1) * 4;

		for (x = width / 2; x > 0; x--) {
			COPYSAMPLE(outbyte, inbyte);

			outbyte -= 8;
			inbyte -= 4;
		}
	}
}

static void FillInNormalizedZ(const byte *in, byte *out, int width, int height) {
	int x, y;

	for (y = 0; y < height; y++) {
		const byte *inbyte = in + y * width * 4;
		byte *outbyte = out + y * width * 4;

		for (x = 0; x < width; x++) {
			byte nx, ny, nz, h;
			float fnx, fny, fll, fnz;

			nx = *inbyte++;
			ny = *inbyte++;
			inbyte++;
			h = *inbyte++;

			fnx = OffsetByteToFloat(nx);
			fny = OffsetByteToFloat(ny);
			fll = 1.0f - fnx * fnx - fny * fny;
			if (fll >= 0.0f)
				fnz = (float)sqrt(fll);
			else
				fnz = 0.0f;

			nz = FloatToOffsetByte(fnz);

			*outbyte++ = nx;
			*outbyte++ = ny;
			*outbyte++ = nz;
			*outbyte++ = h;
		}
	}
}

#define WORKBLOCK_SIZE 128
#define WORKBLOCK_BORDER 4
#define WORKBLOCK_REALSIZE (WORKBLOCK_SIZE + WORKBLOCK_BORDER * 2)

static void FCBIByBlock(byte *data, int width, int height, qboolean clampToEdge, qboolean normalized) {
	byte workdata[WORKBLOCK_REALSIZE * WORKBLOCK_REALSIZE * 4];
	byte outdata[WORKBLOCK_REALSIZE * WORKBLOCK_REALSIZE * 4];
	byte *inbyte, *outbyte;
	int x, y;
	int srcx, srcy;

	ExpandHalfTextureToGrid(data, width, height);

	for (y = 0; y < height; y += WORKBLOCK_SIZE) {
		for (x = 0; x < width; x += WORKBLOCK_SIZE) {
			int x2, y2;
			int workwidth, workheight, fullworkwidth, fullworkheight;

			workwidth = MIN(WORKBLOCK_SIZE, width - x);
			workheight = MIN(WORKBLOCK_SIZE, height - y);

			fullworkwidth = workwidth + WORKBLOCK_BORDER * 2;
			fullworkheight = workheight + WORKBLOCK_BORDER * 2;

			for (y2 = 0; y2 < fullworkheight; y2 += 2) {
				srcy = y + y2 - WORKBLOCK_BORDER;

				if (clampToEdge) {
					srcy = CLAMP(srcy, 0, height - 2);
				} else {
					srcy = (srcy + height) % height;
				}

				outbyte = workdata + y2 * fullworkwidth * 4;
				inbyte = data + srcy * width * 4;

				for (x2 = 0; x2 < fullworkwidth; x2 += 2) {
					srcx = x + x2 - WORKBLOCK_BORDER;

					if (clampToEdge) {
						srcx = CLAMP(srcx, 0, width - 2);
					} else {
						srcx = (srcx + width) % width;
					}

					COPYSAMPLE(outbyte, inbyte + srcx * 4);
					outbyte += 8;
				}
			}

			DoLinear(workdata, outdata, fullworkwidth, fullworkheight);

			if (!normalized) {
				switch (r_imageUpsampleType->integer) {
				case 0:
					break;
				case 1:
					DoFCBIQuick(workdata, outdata, fullworkwidth, fullworkheight, 0);
					break;
				case 2:
				default:
					DoFCBI(workdata, outdata, fullworkwidth, fullworkheight, 0);
					break;
				}
			} else {
				switch (r_imageUpsampleType->integer) {
				case 0:
					break;
				case 1:
					DoFCBIQuick(workdata, outdata, fullworkwidth, fullworkheight, 0);
					DoFCBIQuick(workdata, outdata, fullworkwidth, fullworkheight, 1);
					break;
				case 2:
				default:
					DoFCBI(workdata, outdata, fullworkwidth, fullworkheight, 0);
					DoFCBI(workdata, outdata, fullworkwidth, fullworkheight, 1);
					break;
				}
			}

			for (y2 = 0; y2 < workheight; y2++) {
				inbyte = outdata + ((y2 + WORKBLOCK_BORDER) * fullworkwidth + WORKBLOCK_BORDER) * 4;
				outbyte = data + ((y + y2) * width + x) * 4;
				for (x2 = 0; x2 < workwidth; x2++) {
					COPYSAMPLE(outbyte, inbyte);
					outbyte += 4;
					inbyte += 4;
				}
			}
		}
	}
}
#undef COPYSAMPLE


typedef struct {
	byte *buffer;
	int buffer_size;
	int mip_levels;
	int base_level_width;
	int base_level_height;
} Image_Upload_Data;

static void generate_image_upload_data(image_t *image, const byte *data, Image_Upload_Data *upload_data) {

	qboolean mipmap = (image->flags & IMGFLAG_MIPMAP) ? qtrue : qfalse;
	qboolean picmip = (image->flags & IMGFLAG_PICMIP) ? qtrue : qfalse;
	qboolean normalmap = (image->flags & IMGFLAG_NORMALMAP) ? qtrue : qfalse;
	qboolean upsample = qfalse;
	byte *resampled_buffer = NULL;
	int scaled_width, scaled_height;
	int width = image->width;
	int height = image->height;
	int finalwidth = 0, finalheight = 0;
	unsigned *scaled_buffer;
	int mip_level_size;
	int miplevel;

	Com_Memset(upload_data, 0, sizeof(*upload_data));

	if (image->flags & IMGFLAG_NOSCALE) {
		//
		// keep original dimensions
		//
		scaled_width = width;
		scaled_height = height;
	} else {
		//
		// convert to exact power of 2 sizes
		//
		for (scaled_width = 1; scaled_width < width; scaled_width <<= 1)
			;
		for (scaled_height = 1; scaled_height < height; scaled_height <<= 1)
			;

		if (r_roundImagesDown->integer && scaled_width > width)
			scaled_width >>= 1;
		if (r_roundImagesDown->integer && scaled_height > height)
			scaled_height >>= 1;
	}

	if (picmip && data && r_imageUpsample->integer > 0 && scaled_width < r_imageUpsampleMaxSize->integer &&
		scaled_height < r_imageUpsampleMaxSize->integer) {
		finalwidth = scaled_width << r_imageUpsample->integer;
		finalheight = scaled_height << r_imageUpsample->integer;

		while (finalwidth > r_imageUpsampleMaxSize->integer || finalheight > r_imageUpsampleMaxSize->integer) {
			finalwidth >>= 1;
			finalheight >>= 1;
		}
		while (finalwidth > glConfig.maxTextureSize || finalheight > glConfig.maxTextureSize) {
			finalwidth >>= 1;
			finalheight >>= 1;
		}
		if (finalwidth > scaled_width && finalheight > scaled_height) {
			upsample = qtrue;
		}
	}

	//
	// clamp to the current upper OpenGL limit
	// scale both axis down equally so we don't have to
	// deal with a half mip resampling
	//
	while (scaled_width > glConfig.maxTextureSize || scaled_height > glConfig.maxTextureSize) {
		scaled_width >>= 1;
		scaled_height >>= 1;
	}

	if (upsample) {
		upload_data->buffer = (byte *)ri.Hunk_AllocateTempMemory(2 * 4 * finalwidth * finalheight);
		resampled_buffer = (byte *)ri.Hunk_AllocateTempMemory(finalwidth * finalheight * 4);
		if (scaled_width != width || scaled_height != height) {
			ResampleTexture((const unsigned *)data, width, height, (unsigned *)resampled_buffer, scaled_width,
							scaled_height);
		} else {
			Com_Memcpy(resampled_buffer, data, width * height * 4);
		}

		if (!normalmap) {
			RGBAtoYCoCgA(resampled_buffer, resampled_buffer, scaled_width, scaled_height);
		}

		while (scaled_width < finalwidth || scaled_height < finalheight) {
			scaled_width <<= 1;
			scaled_height <<= 1;
			FCBIByBlock(resampled_buffer, scaled_width, scaled_height,
						(image->flags & IMGFLAG_CLAMPTOEDGE) ? qtrue : qfalse, normalmap);
		}

		if (!normalmap) {
			YCoCgAtoRGBA(resampled_buffer, resampled_buffer, scaled_width, scaled_height);
		} else {
			FillInNormalizedZ(resampled_buffer, resampled_buffer, scaled_width, scaled_height);
		}
		data = resampled_buffer;
	} else {
		upload_data->buffer = (byte *)ri.Hunk_AllocateTempMemory(2 * 4 * scaled_width * scaled_height);
		if (data == NULL) {
			Com_Memset(upload_data->buffer, 0, 2 * 4 * scaled_width * scaled_height);
		}

		if ((scaled_width != width || scaled_height != height) && data) {
			resampled_buffer = (byte *)ri.Hunk_AllocateTempMemory(scaled_width * scaled_height * 4);
			ResampleTexture((const unsigned *)data, width, height, (unsigned *)resampled_buffer, scaled_width,
							scaled_height);
			data = resampled_buffer;
		}
	}

	width = scaled_width;
	height = scaled_height;

	if (data == NULL) {
		data = upload_data->buffer;
	} else {
		if (image->flags & IMGFLAG_COLORSHIFT) {
			if (!resampled_buffer) {
				resampled_buffer = ri.Hunk_AllocateTempMemory(width * height * 4);
				memcpy(resampled_buffer, data, width * height * 4);
				data = resampled_buffer;
			}
			byte *p = resampled_buffer;
			int i, n = width * height;
			for (i = 0; i < n; i++, p += 4) {
				R_ColorShiftLightingBytes(p, p, qfalse);
			}
		}
	}

	//
	// perform optional picmip operation
	//
	if (picmip && (tr.mapLoading || r_nomip->integer == 0)) {
		scaled_width >>= r_picmip->integer;
		scaled_height >>= r_picmip->integer;
		// x >>= r_picmip->integer;
		// y >>= r_picmip->integer;
	}

	//
	// clamp to minimum size
	//
	if (scaled_width < 1) {
		scaled_width = 1;
	}
	if (scaled_height < 1) {
		scaled_height = 1;
	}

	upload_data->base_level_width = scaled_width;
	upload_data->base_level_height = scaled_height;

	if (scaled_width == width && scaled_height == height && !mipmap) {
		upload_data->mip_levels = 1;
		upload_data->buffer_size = scaled_width * scaled_height * 4;

		if (data != NULL) {
			Com_Memcpy(upload_data->buffer, data, upload_data->buffer_size);
		}

		if (resampled_buffer != NULL) {
			ri.Hunk_FreeTempMemory(resampled_buffer);
		}

		return; // return upload_data;
	}

	// Use the normal mip-mapping to go down from [width, height] to [scaled_width, scaled_height] dimensions.
	if ((width > scaled_width || height > scaled_height) && !resampled_buffer) {
		resampled_buffer = ri.Hunk_AllocateTempMemory(width * height * 4);
		memcpy(resampled_buffer, data, width * height * 4);
		data = resampled_buffer;
	}
	while (width > scaled_width || height > scaled_height) {
		if (normalmap) {
			R_MipMapNormalHeight(resampled_buffer, resampled_buffer, width, height);
		} else {
			R_MipMap(resampled_buffer, resampled_buffer, width, height);
		}

		width >>= 1;
		if (width < 1)
			width = 1;

		height >>= 1;
		if (height < 1)
			height = 1;
	}

	// At this point width == scaled_width and height == scaled_height.

	scaled_buffer = (unsigned int *)ri.Hunk_AllocateTempMemory(sizeof(unsigned) * scaled_width * scaled_height);
	Com_Memcpy(scaled_buffer, data, scaled_width * scaled_height * 4);

	if (!(image->flags & (IMGFLAG_NOLIGHTSCALE | IMGFLAG_NORMALMAP))) {
		R_LightScaleTexture((byte *)scaled_buffer, scaled_width, scaled_height, !mipmap);
	}

	miplevel = 0;
	mip_level_size = scaled_width * scaled_height * 4;

	Com_Memcpy(upload_data->buffer, scaled_buffer, mip_level_size);
	upload_data->buffer_size = mip_level_size;

	if (mipmap) {
		while (scaled_width > 1 && scaled_height > 1) {
			if (normalmap) {
				R_MipMapNormalHeight((byte *)scaled_buffer, (byte *)scaled_buffer, scaled_width, scaled_height);
			} else {
				R_MipMap((byte *)scaled_buffer, (byte *)scaled_buffer, scaled_width, scaled_height);
			}

			scaled_width >>= 1;
			if (scaled_width < 1)
				scaled_width = 1;

			scaled_height >>= 1;
			if (scaled_height < 1)
				scaled_height = 1;

			miplevel++;
			mip_level_size = scaled_width * scaled_height * 4;

			if (r_colorMipLevels->integer) {
				R_BlendOverTexture((byte *)scaled_buffer, scaled_width * scaled_height, miplevel);
			}

			Com_Memcpy(&upload_data->buffer[upload_data->buffer_size], scaled_buffer, mip_level_size);
			upload_data->buffer_size += mip_level_size;
		}
	}

	upload_data->mip_levels = miplevel + 1;

	ri.Hunk_FreeTempMemory(scaled_buffer);

	if (resampled_buffer != NULL)
		ri.Hunk_FreeTempMemory(resampled_buffer);
}

static void upload_vk_image(image_t *image, const byte *pic) {

	Image_Upload_Data upload_data;
	int w, h;

	if (image->flags & IMGFLAG_FLOAT) {
		image->internalFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
		image->uploadWidth = image->width;
		image->uploadHeight = image->height;

		vk_create_image(image, image->width, image->height, 1);
		if (pic != NULL) {
			vk_upload_image_data(image, 0, 0, image->width, image->height, 1, pic,
								 image->width * image->height * 8, qfalse);
		}
		return;
	}

	generate_image_upload_data(image, pic, &upload_data);

	w = upload_data.base_level_width;
	h = upload_data.base_level_height;

	if (r_texturebits->integer > 16 || r_texturebits->integer == 0 || (image->flags & IMGFLAG_LIGHTMAP)) {
		image->internalFormat = VK_FORMAT_R8G8B8A8_UNORM;
		// image->internalFormat = VK_FORMAT_B8G8R8A8_UNORM;
	} else {
		qboolean has_alpha = RawImage_HasAlpha(upload_data.buffer, w * h);
		image->internalFormat = has_alpha ? VK_FORMAT_B4G4R4A4_UNORM_PACK16 : VK_FORMAT_A1R5G5B5_UNORM_PACK16;
	}

	image->uploadWidth = w;
	image->uploadHeight = h;

	vk_create_image(image, w, h, upload_data.mip_levels);
	vk_upload_image_data(image, 0, 0, w, h, upload_data.mip_levels, upload_data.buffer, upload_data.buffer_size,
						 qfalse);

	ri.Hunk_FreeTempMemory(upload_data.buffer);
}


/*
================
R_CreateImage2

This is the only way any image_t are created
Picture data may be modified in-place during mipmap processing
================
*/
image_t *R_CreateImage2(const char *name, const char *name2, const byte *pic, int width, int height, imgFlags_t flags) {
	image_t *image;
	long hash;
	int namelen, namelen2;
	const char *slash;

	namelen = (int)strlen(name) + 1;
	if (namelen > MAX_QPATH) {
		ri.Error(ERR_DROP, "R_CreateImage: \"%s\" is too long", name);
	}

	if (name2 && Q_stricmp(name, name2) != 0) {
		// leave only file name
		name2 = (slash = strrchr(name2, '/')) != NULL ? slash + 1 : name2;
		namelen2 = (int)strlen(name2) + 1;
	} else {
		namelen2 = 0;
	}

	if (tr.numImages == MAX_DRAWIMAGES) {
		ri.Error(ERR_DROP, "R_CreateImage: MAX_DRAWIMAGES hit");
	}

	image = ri.Hunk_Alloc(sizeof(*image) + namelen + namelen2, h_low);
	image->imgName = (char *)(image + 1);
	strcpy(image->imgName, name);
	if (namelen2) {
		image->imgName2 = image->imgName + namelen;
		strcpy(image->imgName2, name2);
	} else {
		image->imgName2 = image->imgName;
	}

	hash = generateHashValue(name);
	image->next = hashTable[hash];
	hashTable[hash] = image;

	tr.images[tr.numImages++] = image;

	image->flags = flags;
	image->width = width;
	image->height = height;

	if (namelen > 6 && Q_stristr(image->imgName, "maps/") == image->imgName &&
		Q_stristr(image->imgName + 6, "/lm_") != NULL) {
		// external lightmap atlases stored in maps/<mapname>/lm_XXXX textures
		// image->flags = IMGFLAG_NOLIGHTSCALE | IMGFLAG_NO_COMPRESSION | IMGFLAG_NOSCALE | IMGFLAG_COLORSHIFT;
		image->flags |= IMGFLAG_NO_COMPRESSION | IMGFLAG_NOSCALE;
	}

	if (flags & IMGFLAG_CLAMPTOBORDER)
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
	else if (flags & IMGFLAG_CLAMPTOEDGE)
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	else
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_REPEAT;

	image->handle = VK_NULL_HANDLE;
	image->view = VK_NULL_HANDLE;
	image->descriptor = VK_NULL_HANDLE;

	upload_vk_image(image, pic);
	return image;
}

image_t *R_CreateCubemapImage(const char *name, int size, imgFlags_t flags) {
	image_t *image;
	long hash;
	int namelen;
	int mipLevels = 1;

	namelen = (int)strlen(name) + 1;
	if (namelen > MAX_QPATH) {
		ri.Error(ERR_DROP, "R_CreateCubemapImage: \"%s\" is too long", name);
	}
	if (tr.numImages == MAX_DRAWIMAGES) {
		ri.Error(ERR_DROP, "R_CreateCubemapImage: MAX_DRAWIMAGES hit");
	}

	image = ri.Hunk_Alloc(sizeof(*image) + namelen, h_low);
	image->imgName = (char *)(image + 1);
	strcpy(image->imgName, name);
	image->imgName2 = image->imgName;

	hash = generateHashValue(name);
	image->next = hashTable[hash];
	hashTable[hash] = image;

	tr.images[tr.numImages++] = image;

	image->flags = flags | IMGFLAG_CUBEMAP;
	image->width = size;
	image->height = size;
	image->uploadWidth = size;
	image->uploadHeight = size;
	image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	image->handle = VK_NULL_HANDLE;
	image->view = VK_NULL_HANDLE;
	image->descriptor = VK_NULL_HANDLE;

	if (flags & IMGFLAG_MIPMAP) {
		while ((size >> mipLevels) > 0) {
			mipLevels++;
		}
	}

	vk_create_cubemap_image(image, size, mipLevels);
	return image;
}

//===================================================================

typedef struct {
	const char *ext;
	void (*ImageLoader)(const char *, unsigned char **, int *, int *);
} imageExtToLoaderMap_t;

// Note that the ordering indicates the order of preference used
// when there are multiple images of different formats available
static const imageExtToLoaderMap_t imageLoaders[] = {{"png", R_LoadPNG},  {"tga", R_LoadTGA}, {"jpg", R_LoadJPG},
													 {"jpeg", R_LoadJPG}, {"pcx", R_LoadPCX}, {"bmp", R_LoadBMP}};

static const int numImageLoaders = ARRAY_LEN(imageLoaders);

/*
=================
R_LoadImage

Loads any of the supported image types into a canonical
32 bit format.
=================
*/
static const char *R_LoadImage(const char *name, byte **pic, int *width, int *height) {
	static char localName[MAX_QPATH];
	const char *altName, *ext;
	// qboolean orgNameFailed = qfalse;
	int orgLoader = -1;
	int i;

	*pic = NULL;
	*width = 0;
	*height = 0;

	Q_strncpyz(localName, name, sizeof(localName));

	ext = COM_GetExtension(localName);
	if (*ext) {
		// Look for the correct loader and use it
		for (i = 0; i < numImageLoaders; i++) {
			if (!Q_stricmp(ext, imageLoaders[i].ext)) {
				// Load
				imageLoaders[i].ImageLoader(localName, pic, width, height);
				break;
			}
		}

		// A loader was found
		if (i < numImageLoaders) {
			if (*pic == NULL) {
				// Loader failed, most likely because the file isn't there;
				// try again without the extension
				// orgNameFailed = qtrue;
				orgLoader = i;
				COM_StripExtension(name, localName, MAX_QPATH);
			} else {
				// Something loaded
				return localName;
			}
		}
	}

	// Try and find a suitable match using all
	// the image formats supported
	for (i = 0; i < numImageLoaders; i++) {
		if (i == orgLoader)
			continue;

		altName = va("%s.%s", localName, imageLoaders[i].ext);

		// Load
		imageLoaders[i].ImageLoader(altName, pic, width, height);

		if (*pic) {
#if 0
			if ( orgNameFailed )
			{
				ri.Printf( PRINT_DEVELOPER, S_COLOR_YELLOW "WARNING: %s not present, using %s instead\n",
						name, altName );
			}
#endif
			Q_strncpyz(localName, altName, sizeof(localName));
			break;
		}
	}

	return localName;
}

static int R_CompressedFormatBlockSize(VkFormat format) {
	switch (format) {
	case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
	case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
	case VK_FORMAT_BC4_UNORM_BLOCK:
	case VK_FORMAT_BC4_SNORM_BLOCK:
		return 8;
	default:
		return 16;
	}
}

static image_t *R_CreateCompressedImage(const char *name, const char *name2, const byte *data, int dataSize, int width,
										int height, VkFormat format, int numMips, imgFlags_t flags) {
	image_t *image;
	long hash;
	int namelen, namelen2;
	const char *slash;
	int mipLevels = MAX(1, numMips);
	int blockSize = R_CompressedFormatBlockSize(format);

	namelen = (int)strlen(name) + 1;
	if (namelen > MAX_QPATH) {
		ri.Error(ERR_DROP, "R_CreateCompressedImage: \"%s\" is too long", name);
	}

	if (name2 && Q_stricmp(name, name2) != 0) {
		name2 = (slash = strrchr(name2, '/')) != NULL ? slash + 1 : name2;
		namelen2 = (int)strlen(name2) + 1;
	} else {
		namelen2 = 0;
	}

	if (tr.numImages == MAX_DRAWIMAGES) {
		ri.Error(ERR_DROP, "R_CreateCompressedImage: MAX_DRAWIMAGES hit");
	}

	if ((flags & IMGFLAG_PICMIP) && (tr.mapLoading || r_nomip->integer == 0) && r_picmip->integer > 0 &&
		mipLevels > 1) {
		int skipMips = MIN(r_picmip->integer, mipLevels - 1);
		while (skipMips > 0 && mipLevels > 1 && (width > 1 || height > 1)) {
			int mipBytes = ((width + 3) / 4) * ((height + 3) / 4) * blockSize;
			if (mipBytes >= dataSize) {
				break;
			}
			data += mipBytes;
			dataSize -= mipBytes;
			width = MAX(1, width >> 1);
			height = MAX(1, height >> 1);
			mipLevels--;
			skipMips--;
		}
	}

	if (!(flags & IMGFLAG_MIPMAP)) {
		mipLevels = 1;
	}

	image = ri.Hunk_Alloc(sizeof(*image) + namelen + namelen2, h_low);
	image->imgName = (char *)(image + 1);
	strcpy(image->imgName, name);
	if (namelen2) {
		image->imgName2 = image->imgName + namelen;
		strcpy(image->imgName2, name2);
	} else {
		image->imgName2 = image->imgName;
	}

	hash = generateHashValue(name);
	image->next = hashTable[hash];
	hashTable[hash] = image;

	tr.images[tr.numImages++] = image;

	image->flags = flags;
	image->width = width;
	image->height = height;
	image->uploadWidth = width;
	image->uploadHeight = height;
	image->internalFormat = format;

	if (flags & IMGFLAG_CLAMPTOBORDER)
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
	else if (flags & IMGFLAG_CLAMPTOEDGE)
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	else
		image->wrapClampMode = VK_SAMPLER_ADDRESS_MODE_REPEAT;

	image->handle = VK_NULL_HANDLE;
	image->view = VK_NULL_HANDLE;
	image->descriptor = VK_NULL_HANDLE;

	vk_create_image(image, width, height, mipLevels);
	vk_upload_image_data(image, 0, 0, width, height, mipLevels, data, dataSize, qfalse);

	return image;
}

/*
===============
R_FindImageFile

Finds or loads the given image.
Returns NULL if it fails, not a default image.
==============
*/
image_t *R_FindImageFile(const char *name, imgFlags_t flags) {
	image_t *image;
	const char *localName;
	char strippedName[MAX_QPATH];
	int width, height;
	byte *pic = NULL;
	int hash;
	const char *ext;
	char ddsName[MAX_QPATH];
	VkFormat ddsFormat = VK_FORMAT_R8G8B8A8_UNORM;
	int numMips = 1;
	int ddsSize = 0;

	if (!name) {
		return NULL;
	}

	hash = generateHashValue(name);

	//
	// see if the image is already loaded
	//
	for (image = hashTable[hash]; image; image = image->next) {
		if (!Q_stricmp(name, image->imgName)) {
			// the white image can be used with any set of parms, but other mismatches are errors
			if (strcmp(name, "*white")) {
				if (image->flags != flags) {
					ri.Printf(PRINT_DEVELOPER, "WARNING: reused image %s with mixed flags (%i vs %i)\n", name,
							  image->flags, flags);
				}
			}
			return image;
		}
	}

	COM_StripExtension(name, strippedName, sizeof(strippedName));
	if (strrchr(name, '.') > name) {
		// try with stripped extension
		for (image = hashTable[hash]; image; image = image->next) {
			if (!Q_stricmp(strippedName, image->imgName)) {
				// if ( strcmp( strippedName, "*white" ) ) {
				if (image->flags != flags) {
					ri.Printf(PRINT_DEVELOPER, "WARNING: reused image %s with mixed flags (%i vs %i)\n", strippedName,
							  image->flags, flags);
				}
				//}
				return image;
			}
		}
	}

	//
	// load the pic from disk
	//
	ext = COM_GetExtension(name);
	if ((r_ext_compressed_textures->integer && vk.textureCompressionBC && !(flags & IMGFLAG_NO_COMPRESSION)) ||
		!Q_stricmp(ext, "dds")) {
		Com_sprintf(ddsName, sizeof(ddsName), "%s.dds", strippedName);
		R_LoadDDS(ddsName, &pic, &width, &height, &ddsFormat, &numMips, &ddsSize);
		if (pic != NULL) {
			if (vk_format_is_compressed(ddsFormat)) {
				if (vk.textureCompressionBC && vk_format_is_sampled_supported(ddsFormat)) {
					image = R_CreateCompressedImage(name, ddsName, pic, ddsSize, width, height, ddsFormat, numMips,
													flags);
					ri.Free(pic);
					return image;
				}
				ri.Free(pic);
				pic = NULL;
			} else if (ddsFormat == VK_FORMAT_R8G8B8A8_UNORM) {
				localName = ddsName;
				goto apply_image_filters;
			} else {
				ri.Free(pic);
				pic = NULL;
			}
		}
	}

	localName = R_LoadImage(name, &pic, &width, &height);
	if (pic == NULL) {
		return NULL;
	}

apply_image_filters:
	if (tr.mapLoading && r_mapGreyScale->value > 0) {
		byte *img;
		int i;
		for (i = 0, img = pic; i < width * height; i++, img += 4) {
			if (r_mapGreyScale->integer) {
				byte luma = LUMA(img[0], img[1], img[2]);
				img[0] = luma;
				img[1] = luma;
				img[2] = luma;
			} else {
				float luma = LUMA(img[0], img[1], img[2]);
				img[0] = LERP(img[0], luma, r_mapGreyScale->value);
				img[1] = LERP(img[1], luma, r_mapGreyScale->value);
				img[2] = LERP(img[2], luma, r_mapGreyScale->value);
			}
		}
	}

	image = R_CreateImage2(name, localName, pic, width, height, flags);
	ri.Free(pic);
	return image;
}

/*
================
R_FindOrCreateNormalMap

Generates a tangent-space normal/height map via Sobel filtering from the diffuse texture.
================
*/
image_t *R_FindOrCreateNormalMap(const image_t *diffuseImage) {
	char strippedName[MAX_QPATH];
	char normalName[MAX_QPATH];
	long hash;
	image_t *image;
	byte *pic = NULL;
	int width = 0, height = 0;
	imgFlags_t flags;

	if (!diffuseImage || !diffuseImage->imgName || diffuseImage->imgName[0] == '*') {
		return NULL;
	}

	COM_StripExtension(diffuseImage->imgName, strippedName, sizeof(strippedName));
	Com_sprintf(normalName, sizeof(normalName), "%s_genn", strippedName);

	hash = generateHashValue(normalName);
	for (image = hashTable[hash]; image; image = image->next) {
		if (!Q_stricmp(normalName, image->imgName)) {
			return image;
		}
	}

	if (!R_LoadImage(diffuseImage->imgName, &pic, &width, &height) || pic == NULL) {
		return NULL;
	}

	RGBAtoNormal(pic, pic, width, height, (diffuseImage->flags & IMGFLAG_CLAMPTOEDGE) ? qtrue : qfalse);

	flags = IMGFLAG_MIPMAP | IMGFLAG_PICMIP | IMGFLAG_NOLIGHTSCALE | IMGFLAG_NORMALMAP |
			(diffuseImage->flags & IMGFLAG_CLAMPTOEDGE);
	image = R_CreateImage2(normalName, NULL, pic, width, height, flags);
	ri.Free(pic);
	return image;
}

/*
================
R_CreateImage

Compatibility wrapper for renderercommon callers using the ioq3 7-argument signature.
================
*/
image_t *R_CreateImage(const char *name, byte *pic, int width, int height, int type, int flags, int internalFormat) {
	imgFlags_t vkFlags = IMGFLAG_NONE;
	(void)type;
	(void)internalFormat;
	if (flags & 0x0001)
		vkFlags |= IMGFLAG_MIPMAP;
	if (flags & 0x0002)
		vkFlags |= IMGFLAG_PICMIP;
	if (flags & 0x0010)
		vkFlags |= IMGFLAG_NO_COMPRESSION;
	if (flags & 0x0020)
		vkFlags |= IMGFLAG_NOLIGHTSCALE;
	if (flags & 0x0040)
		vkFlags |= IMGFLAG_CLAMPTOEDGE;
	return R_CreateImage2(name, NULL, pic, width, height, vkFlags);
}

/*
================
R_CreateDlightImage
================
*/
#define DLIGHT_SIZE 16
static void R_CreateDlightImage(void) {
	int x, y;
	byte data[DLIGHT_SIZE][DLIGHT_SIZE][4];
	int b;

	// make a centered inverse-square falloff blob for dynamic lighting
	for (x = 0; x < DLIGHT_SIZE; x++) {
		for (y = 0; y < DLIGHT_SIZE; y++) {
			float d;

			d = (DLIGHT_SIZE / 2 - 0.5f - x) * (DLIGHT_SIZE / 2 - 0.5f - x) +
				(DLIGHT_SIZE / 2 - 0.5f - y) * (DLIGHT_SIZE / 2 - 0.5f - y);
			b = 4000 / d;
			if (b > 255) {
				b = 255;
			} else if (b < 75) {
				b = 0;
			}
			data[y][x][0] = data[y][x][1] = data[y][x][2] = b;
			data[y][x][3] = 255;
		}
	}
	tr.dlightImage = R_CreateImage2("*dlight", NULL, (byte *)data, DLIGHT_SIZE, DLIGHT_SIZE, IMGFLAG_CLAMPTOEDGE);
}

/*
=================
R_InitFogTable
=================
*/
void R_InitFogTable(void) {
	int i;
	float d;
	float exp;

	exp = 0.5;

	for (i = 0; i < FOG_TABLE_SIZE; i++) {
		d = powf((float)i / (FOG_TABLE_SIZE - 1), exp);

		tr.fogTable[i] = d;
	}
}

/*
================
R_FogFactor

Returns a 0.0 to 1.0 fog density value
This is called for each texel of the fog texture on startup
and for each vertex of transparent shaders in fog dynamically
================
*/
float R_FogFactor(float s, float t) {
	float d;

	s -= 1.0 / 512;
	if (s < 0) {
		return 0;
	}
	if (t < 1.0 / 32) {
		return 0;
	}
	if (t < 31.0 / 32) {
		s *= (t - 1.0f / 32.0f) / (30.0f / 32.0f);
	}

	// we need to leave a lot of clamp range
	s *= 8;

	if (s > 1.0) {
		s = 1.0;
	}

	d = tr.fogTable[(uint32_t)(s * (FOG_TABLE_SIZE - 1))];

	return d;
}

/*
================
R_CreateFogImage
================
*/
#define FOG_S 256
#define FOG_T 32
static void R_CreateFogImage(void) {
	int x, y;
	byte *data;
	float d;

	data = ri.Hunk_AllocateTempMemory(FOG_S * FOG_T * 4);

	// S is distance, T is depth
	for (x = 0; x < FOG_S; x++) {
		for (y = 0; y < FOG_T; y++) {
			d = R_FogFactor((x + 0.5f) / FOG_S, (y + 0.5f) / FOG_T);

			data[(y * FOG_S + x) * 4 + 0] = data[(y * FOG_S + x) * 4 + 1] = data[(y * FOG_S + x) * 4 + 2] = 255;
			data[(y * FOG_S + x) * 4 + 3] = 255 * d;
		}
	}
	tr.fogImage = R_CreateImage2("*fog", NULL, data, FOG_S, FOG_T, IMGFLAG_CLAMPTOEDGE);
	ri.Hunk_FreeTempMemory(data);
}

static int Hex(char c) {
	if (c >= '0' && c <= '9') {
		return c - '0';
	}
	if (c >= 'A' && c <= 'F') {
		return 10 + c - 'A';
	}
	if (c >= 'a' && c <= 'f') {
		return 10 + c - 'a';
	}

	return -1;
}

/*
==================
R_BuildDefaultImage

Create solid color texture from following input formats (hex):
#rgb
#rrggbb
==================
*/
#define DEFAULT_SIZE 16
static qboolean R_BuildDefaultImage(const char *format) {
	byte data[DEFAULT_SIZE][DEFAULT_SIZE][4];
	byte color[4];
	int i, len, hex[6];
	int x, y;

	if (*format++ != '#') {
		return qfalse;
	}

	len = (int)strlen(format);
	if (len <= 0 || len > 6) {
		return qfalse;
	}

	for (i = 0; i < len; i++) {
		hex[i] = Hex(format[i]);
		if (hex[i] == -1) {
			return qfalse;
		}
	}

	switch (len) {
	case 3: // #rgb
		color[0] = hex[0] << 4 | hex[0];
		color[1] = hex[1] << 4 | hex[1];
		color[2] = hex[2] << 4 | hex[2];
		color[3] = 255;
		break;
	case 6: // #rrggbb
		color[0] = hex[0] << 4 | hex[1];
		color[1] = hex[2] << 4 | hex[3];
		color[2] = hex[4] << 4 | hex[5];
		color[3] = 255;
		break;
	default: // unsupported format
		return qfalse;
	}

	for (y = 0; y < DEFAULT_SIZE; y++) {
		for (x = 0; x < DEFAULT_SIZE; x++) {
			data[x][y][0] = color[0];
			data[x][y][1] = color[1];
			data[x][y][2] = color[2];
			data[x][y][3] = color[3];
		}
	}

	tr.defaultImage = R_CreateImage2("*default", NULL, (byte *)data, DEFAULT_SIZE, DEFAULT_SIZE, IMGFLAG_MIPMAP);

	return qtrue;
}

/*
==================
R_CreateDefaultImage
==================
*/
static void R_CreateDefaultImage(void) {
	int x;
	byte data[DEFAULT_SIZE][DEFAULT_SIZE][4];

	if (r_defaultImage->string[0]) {
		// build from format
		if (R_BuildDefaultImage(r_defaultImage->string))
			return;
		// load from external file
		tr.defaultImage = R_FindImageFile(r_defaultImage->string, IMGFLAG_MIPMAP | IMGFLAG_PICMIP);
		if (tr.defaultImage)
			return;
	}

	// the default image will be a box, to allow you to see the mapping coordinates
	Com_Memset(data, 32, sizeof(data));
	for (x = 0; x < DEFAULT_SIZE; x++) {
		data[0][x][0] = data[0][x][1] = data[0][x][2] = data[0][x][3] = 255;

		data[x][0][0] = data[x][0][1] = data[x][0][2] = data[x][0][3] = 255;

		data[DEFAULT_SIZE - 1][x][0] = data[DEFAULT_SIZE - 1][x][1] = data[DEFAULT_SIZE - 1][x][2] =
			data[DEFAULT_SIZE - 1][x][3] = 255;

		data[x][DEFAULT_SIZE - 1][0] = data[x][DEFAULT_SIZE - 1][1] = data[x][DEFAULT_SIZE - 1][2] =
			data[x][DEFAULT_SIZE - 1][3] = 255;
	}

	tr.defaultImage = R_CreateImage2("*default", NULL, (byte *)data, DEFAULT_SIZE, DEFAULT_SIZE, IMGFLAG_MIPMAP);
}

/*
==================
R_CreateBuiltinImages
==================
*/
static void R_CreateBuiltinImages(void) {
	int x, y;
	byte data[DEFAULT_SIZE][DEFAULT_SIZE][4];

	R_CreateDefaultImage();

	Com_Memset(data, 0, sizeof(data));
	tr.blackImage = R_CreateImage2("*black", NULL, (byte *)data, 8, 8, IMGFLAG_NONE);

	// we use a solid white image instead of disabling texturing
	Com_Memset(data, 255, sizeof(data));
	tr.whiteImage = R_CreateImage2("*white", NULL, (byte *)data, 8, 8, IMGFLAG_NONE);

	tr.screenShadowImage = R_CreateImage2("*screenShadow", NULL, (byte *)data, 8, 8,
										  IMGFLAG_CLAMPTOEDGE | IMGFLAG_NOLIGHTSCALE);
	vk_sync_screen_shadow_image();

	// with overbright bits active, we need an image which is some fraction of full color,
	// for default lightmaps, etc
	for (x = 0; x < DEFAULT_SIZE; x++) {
		for (y = 0; y < DEFAULT_SIZE; y++) {
			data[y][x][0] = data[y][x][1] = data[y][x][2] = tr.identityLightByte;
			data[y][x][3] = 255;
		}
	}

	tr.identityLightImage = R_CreateImage2("*identityLight", NULL, (byte *)data, 8, 8, IMGFLAG_NONE);

	// default flat tangent-space normal map (0.5, 0.5, 1.0, 1.0)
	for (x = 0; x < DEFAULT_SIZE; x++) {
		for (y = 0; y < DEFAULT_SIZE; y++) {
			data[y][x][0] = 128;
			data[y][x][1] = 128;
			data[y][x][2] = 255;
			data[y][x][3] = 255;
		}
	}
	tr.flatNormalImage = R_CreateImage2("*flatNormal", NULL, (byte *)data, 8, 8, IMGFLAG_NOLIGHTSCALE | IMGFLAG_NORMALMAP);

	{
		static const byte blackPixel[4] = {0, 0, 0, 255};
		int face;
		tr.defaultCubemapImage = R_CreateCubemapImage("*defaultCubemap", 1, IMGFLAG_CLAMPTOEDGE | IMGFLAG_NOLIGHTSCALE);
		for (face = 0; face < 6; face++) {
			vk_upload_cubemap_face(tr.defaultCubemapImage, face, 0, 1, 1, blackPixel, 4);
		}
	}

	// for ( x = 0; x < ARRAY_LEN( tr.scratchImage ); x++ ) {
	//  scratchimage is usually used for cinematic drawing
	// tr.scratchImage[x] = R_CreateImage( "*scratch", (byte*)data, DEFAULT_SIZE, DEFAULT_SIZE,
	//	IMGFLAG_PICMIP | IMGFLAG_CLAMPTOEDGE | IMGFLAG_RGB );
	//}

	R_CreateDlightImage();
	R_CreateFogImage();
}

/*
===============
R_SetColorMappings
===============
*/
void R_SetColorMappings(void) {
	int i, j;
	float g;
	int inf;
	int shift;

	if (!tr.inited) {
		// it may be called from window handling functions where gamma flags is now yet known/set
		return;
	}

	// setup the overbright lighting
	// negative value will force gamma in windowed mode
	tr.overbrightBits = abs(r_overBrightBits->integer);

	// never overbright in windowed mode
	if (!glConfig.isFullscreen && r_overBrightBits->integer >= 0 && !vk.fboActive) {
		tr.overbrightBits = 0;
	} else {
		if (!glConfig.deviceSupportsGamma && !vk.fboActive) {
			tr.overbrightBits = 0; // need hardware gamma for overbright
		}
	}

	// allow 2 overbright bits in 24 bit, but only 1 in 16 bit
	if (glConfig.colorBits > 16) {
		if (tr.overbrightBits > 2) {
			tr.overbrightBits = 2;
		}
	} else {
		if (tr.overbrightBits > 1) {
			tr.overbrightBits = 1;
		}
	}
	if (tr.overbrightBits < 0) {
		tr.overbrightBits = 0;
	}

	tr.identityLight = 1.0f / (1 << tr.overbrightBits);
	tr.identityLightByte = 255 * tr.identityLight;

	g = r_gamma->value;

	shift = tr.overbrightBits;

	for (i = 0; i < ARRAY_LEN(s_gammatable); i++) {
		if (g == 1.0f) {
			inf = i;
		} else {
			inf = 255 * powf(i / 255.0f, 1.0f / g) + 0.5f;
		}
		inf <<= shift;
		if (inf < 0) {
			inf = 0;
		}
		if (inf > 255) {
			inf = 255;
		}
		s_gammatable[i] = inf;
	}

	for (i = 0; i < ARRAY_LEN(s_intensitytable); i++) {
		j = i * r_intensity->value;
		if (j > 255) {
			j = 255;
		}
		s_intensitytable[i] = j;
	}
}

/*
===============
R_InitImages
===============
*/
void R_InitImages(void) {

	Com_Memset(hashTable, 0, sizeof(hashTable));

	// build brightness translation tables
	R_SetColorMappings();

	// create default texture and white texture
	R_CreateBuiltinImages();

	vk_update_post_process_pipelines();
}

/*
===============
R_DeleteTextures
===============
*/
void R_DeleteTextures(void) {
	int i;

	if (tr.numImages == 0) {
		return;
	}

	vk_wait_idle();

	for (i = 0; i < tr.numImages; i++) {
		image_t *img = tr.images[i];
		vk_destroy_image_resources(&img->handle, &img->view);

		// img->descriptor will be released with pool reset
	}

	Com_Memset(tr.images, 0, sizeof(tr.images));
	Com_Memset(tr.scratchImage, 0, sizeof(tr.scratchImage));
	tr.defaultCubemapImage = NULL;
	tr.cubemaps = NULL;
	tr.numCubemaps = 0;
	tr.numImages = 0;

	Com_Memset(glState.currenttextures, 0, sizeof(glState.currenttextures));
}

/*
============================================================================

SKINS

============================================================================
*/

/*
==================
CommaParse

This is unfortunate, but the skin files aren't
compatible with our normal parsing rules.
==================
*/
static char *CommaParse(const char **data_p) {
	int c, len;
	const char *data;
	static char com_token[MAX_TOKEN_CHARS];

	data = *data_p;
	com_token[0] = '\0';

	// make sure incoming data is valid
	if (!data) {
		*data_p = NULL;
		return com_token;
	}

	len = 0;

	while (1) {
		// skip whitespace
		while ((c = *data) <= ' ') {
			if (c == '\0') {
				break;
			}
			data++;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/') {
			data += 2;
			while (*data && *data != '\n') {
				data++;
			}
		}
		// skip /* */ comments
		else if (c == '/' && data[1] == '*') {
			data += 2;
			while (*data && (*data != '*' || data[1] != '/')) {
				data++;
			}
			if (*data) {
				data += 2;
			}
		} else {
			break;
		}
	}

	if (c == '\0') {
		return "";
	}

	// handle quoted strings
	if (c == '\"') {
		data++;
		while (1) {
			c = *data;
			if (c == '\"' || c == '\0') {
				if (c == '\"')
					data++;
				com_token[len] = '\0';
				*data_p = data;
				return com_token;
			}
			data++;
			if (len < MAX_TOKEN_CHARS - 1) {
				com_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do {
		if (len < MAX_TOKEN_CHARS - 1) {
			com_token[len] = c;
			len++;
		}
		data++;
		c = *data;
	} while (c > ' ' && c != ',');

	com_token[len] = '\0';

	*data_p = data;
	return com_token;
}

/*
===============
RE_RegisterSkin
===============
*/
qhandle_t RE_RegisterSkin(const char *name) {
	skinSurface_t parseSurfaces[MAX_SKIN_SURFACES];
	qhandle_t hSkin;
	skin_t *skin;
	skinSurface_t *surf;
	union {
		char *c;
		void *v;
	} text;
	const char *text_p;
	const char *token;
	char surfName[MAX_QPATH];
	int totalSurfaces;

	if (!name || !name[0]) {
		ri.Printf(PRINT_DEVELOPER, "Empty name passed to RE_RegisterSkin\n");
		return 0;
	}

	if (strlen(name) >= MAX_QPATH) {
		ri.Printf(PRINT_DEVELOPER, "Skin name exceeds MAX_QPATH\n");
		return 0;
	}

	// see if the skin is already loaded
	for (hSkin = 1; hSkin < tr.numSkins; hSkin++) {
		skin = tr.skins[hSkin];
		if (!Q_stricmp(skin->name, name)) {
			if (skin->numSurfaces == 0) {
				return 0; // default skin
			}
			return hSkin;
		}
	}

	// allocate a new skin
	if (tr.numSkins == MAX_SKINS) {
		ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
		return 0;
	}
	tr.numSkins++;
	skin = ri.Hunk_Alloc(sizeof(skin_t), h_low);
	tr.skins[hSkin] = skin;
	Q_strncpyz(skin->name, name, sizeof(skin->name));
	skin->numSurfaces = 0;

	// If not a .skin file, load as a single shader
	if (strcmp(name + strlen(name) - 5, ".skin")) {
		skin->numSurfaces = 1;
		skin->surfaces = ri.Hunk_Alloc(sizeof(skinSurface_t), h_low);
		skin->surfaces[0].shader = R_FindShader(name, LIGHTMAP_NONE, qtrue);
		return hSkin;
	}

	// load and parse the skin file
	ri.FS_ReadFile(name, &text.v);
	if (!text.c) {
		return 0;
	}

	totalSurfaces = 0;
	text_p = text.c;
	while (text_p && *text_p) {
		// get surface name
		token = CommaParse(&text_p);
		Q_strncpyz(surfName, token, sizeof(surfName));

		if (!token[0]) {
			break;
		}
		// lowercase the surface name so skin compares are faster
		Q_strlwr(surfName);

		if (*text_p == ',') {
			text_p++;
		}

		if (strstr(token, "tag_")) {
			continue;
		}

		// parse the shader name
		token = CommaParse(&text_p);

		if (skin->numSurfaces < MAX_SKIN_SURFACES) {
			surf = &parseSurfaces[skin->numSurfaces];
			Q_strncpyz(surf->name, surfName, sizeof(surf->name));
			surf->shader = R_FindShader(token, LIGHTMAP_NONE, qtrue);
			skin->numSurfaces++;
		}

		totalSurfaces++;
	}

	ri.FS_FreeFile(text.v);

	if (totalSurfaces > MAX_SKIN_SURFACES) {
		ri.Printf(PRINT_WARNING, "WARNING: Ignoring excess surfaces (found %d, max is %d) in skin '%s'!\n",
				  totalSurfaces, MAX_SKIN_SURFACES, name);
	}

	// never let a skin have 0 shaders
	if (skin->numSurfaces == 0) {
		return 0; // use default skin
	}

	// copy surfaces to skin
	skin->surfaces = ri.Hunk_Alloc(skin->numSurfaces * sizeof(skinSurface_t), h_low);
	memcpy(skin->surfaces, parseSurfaces, skin->numSurfaces * sizeof(skinSurface_t));

	return hSkin;
}

/*
===============
R_InitSkins
===============
*/
void R_InitSkins(void) {
	skin_t *skin;

	tr.numSkins = 1;

	// make the default skin have all default shaders
	skin = tr.skins[0] = ri.Hunk_Alloc(sizeof(skin_t), h_low);
	Q_strncpyz(skin->name, "<default skin>", sizeof(skin->name));
	skin->numSurfaces = 1;
	skin->surfaces = ri.Hunk_Alloc(sizeof(skinSurface_t), h_low);
	skin->surfaces[0].shader = tr.defaultShader;
}

/*
===============
R_GetSkinByHandle
===============
*/
skin_t *R_GetSkinByHandle(qhandle_t hSkin) {
	if (hSkin < 1 || hSkin >= tr.numSkins) {
		return tr.skins[0];
	}
	return tr.skins[hSkin];
}

/*
===============
R_SkinList_f
===============
*/
void R_SkinList_f(void) {
	int i, j;
	skin_t *skin;

	ri.Printf(PRINT_ALL, "------------------\n");

	for (i = 0; i < tr.numSkins; i++) {
		skin = tr.skins[i];

		ri.Printf(PRINT_ALL, "%3i:%s (%d surfaces)\n", i, skin->name, skin->numSurfaces);
		for (j = 0; j < skin->numSurfaces; j++) {
			ri.Printf(PRINT_ALL, "       %s = %s\n", skin->surfaces[j].name, skin->surfaces[j].shader->name);
		}
	}
	ri.Printf(PRINT_ALL, "------------------\n");
}
