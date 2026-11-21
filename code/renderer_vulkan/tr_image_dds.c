/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
			  2015 James Canete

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

typedef uint32_t ui32_t;

typedef struct ddsHeader_s {
	ui32_t headerSize;
	ui32_t flags;
	ui32_t height;
	ui32_t width;
	ui32_t pitchOrFirstMipSize;
	ui32_t volumeDepth;
	ui32_t numMips;
	ui32_t reserved1[11];
	ui32_t always_0x00000020;
	ui32_t pixelFormatFlags;
	ui32_t fourCC;
	ui32_t rgbBitCount;
	ui32_t rBitMask;
	ui32_t gBitMask;
	ui32_t bBitMask;
	ui32_t aBitMask;
	ui32_t caps;
	ui32_t caps2;
	ui32_t caps3;
	ui32_t caps4;
	ui32_t reserved2;
} ddsHeader_t;

// flags:
#define _DDSFLAGS_REQUIRED 0x001007
#define _DDSFLAGS_PITCH 0x8
#define _DDSFLAGS_MIPMAPCOUNT 0x20000
#define _DDSFLAGS_FIRSTMIPSIZE 0x80000
#define _DDSFLAGS_VOLUMEDEPTH 0x800000

// pixelFormatFlags:
#define DDSPF_ALPHAPIXELS 0x1
#define DDSPF_ALPHA 0x2
#define DDSPF_FOURCC 0x4
#define DDSPF_RGB 0x40
#define DDSPF_YUV 0x200
#define DDSPF_LUMINANCE 0x20000

// caps:
#define DDSCAPS_COMPLEX 0x8
#define DDSCAPS_MIPMAP 0x400000
#define DDSCAPS_REQUIRED 0x1000

// caps2:
#define DDSCAPS2_CUBEMAP 0xFE00
#define DDSCAPS2_VOLUME 0x200000

typedef struct ddsHeaderDxt10_s {
	ui32_t dxgiFormat;
	ui32_t dimensions;
	ui32_t miscFlags;
	ui32_t arraySize;
	ui32_t miscFlags2;
} ddsHeaderDxt10_t;

typedef enum DXGI_FORMAT {
	DXGI_FORMAT_UNKNOWN = 0,
	DXGI_FORMAT_R8G8B8A8_UNORM = 28,
	DXGI_FORMAT_R8G8B8A8_UNORM_SRGB = 29,
	DXGI_FORMAT_R8G8B8A8_SNORM = 31,
	DXGI_FORMAT_BC1_TYPELESS = 70,
	DXGI_FORMAT_BC1_UNORM = 71,
	DXGI_FORMAT_BC1_UNORM_SRGB = 72,
	DXGI_FORMAT_BC2_TYPELESS = 73,
	DXGI_FORMAT_BC2_UNORM = 74,
	DXGI_FORMAT_BC2_UNORM_SRGB = 75,
	DXGI_FORMAT_BC3_TYPELESS = 76,
	DXGI_FORMAT_BC3_UNORM = 77,
	DXGI_FORMAT_BC3_UNORM_SRGB = 78,
	DXGI_FORMAT_BC4_TYPELESS = 79,
	DXGI_FORMAT_BC4_UNORM = 80,
	DXGI_FORMAT_BC4_SNORM = 81,
	DXGI_FORMAT_BC5_TYPELESS = 82,
	DXGI_FORMAT_BC5_UNORM = 83,
	DXGI_FORMAT_BC5_SNORM = 84,
	DXGI_FORMAT_BC6H_TYPELESS = 94,
	DXGI_FORMAT_BC6H_UF16 = 95,
	DXGI_FORMAT_BC6H_SF16 = 96,
	DXGI_FORMAT_BC7_TYPELESS = 97,
	DXGI_FORMAT_BC7_UNORM = 98,
	DXGI_FORMAT_BC7_UNORM_SRGB = 99
} DXGI_FORMAT;

#define EncodeFourCC(x)                                                                                                \
	((((ui32_t)((x)[0]))) | (((ui32_t)((x)[1])) << 8) | (((ui32_t)((x)[2])) << 16) | (((ui32_t)((x)[3])) << 24))

void R_LoadDDS(const char *filename, byte **pic, int *width, int *height, VkFormat *picFormat, int *numMips,
			   int *dataSize) {
	union {
		byte *b;
		void *v;
	} buffer;
	int len;
	ddsHeader_t *ddsHeader = NULL;
	ddsHeaderDxt10_t *ddsHeaderDxt10 = NULL;
	byte *data;

	if (!picFormat) {
		ri.Printf(PRINT_ERROR, "R_LoadDDS() called without picFormat parameter!\n");
		return;
	}

	if (width)
		*width = 0;
	if (height)
		*height = 0;
	*picFormat = VK_FORMAT_R8G8B8A8_UNORM;
	if (numMips)
		*numMips = 1;
	if (dataSize)
		*dataSize = 0;

	*pic = NULL;

	//
	// load the file
	//
	len = ri.FS_ReadFile(filename, &buffer.v);
	if (!buffer.b || len < 0) {
		return;
	}

	//
	// reject files that are too small to hold even a header
	//
	if (len < (int)(4 + sizeof(*ddsHeader))) {
		ri.Printf(PRINT_ALL, "File %s is too small to be a DDS file.\n", filename);
		ri.FS_FreeFile(buffer.v);
		return;
	}

	//
	// reject files that don't start with "DDS "
	//
	if (*((ui32_t *)(buffer.b)) != EncodeFourCC("DDS ")) {
		ri.Printf(PRINT_ALL, "File %s is not a DDS file.\n", filename);
		ri.FS_FreeFile(buffer.v);
		return;
	}

	//
	// parse header and dx10 header if available
	//
	ddsHeader = (ddsHeader_t *)(buffer.b + 4);
	if ((ddsHeader->pixelFormatFlags & DDSPF_FOURCC) && ddsHeader->fourCC == EncodeFourCC("DX10")) {
		if (len < (int)(4 + sizeof(*ddsHeader) + sizeof(*ddsHeaderDxt10))) {
			ri.Printf(PRINT_ALL, "File %s indicates a DX10 header it is too small to contain.\n", filename);
			ri.FS_FreeFile(buffer.v);
			return;
		}

		ddsHeaderDxt10 = (ddsHeaderDxt10_t *)(buffer.b + 4 + sizeof(ddsHeader_t));
		data = buffer.b + 4 + sizeof(*ddsHeader) + sizeof(*ddsHeaderDxt10);
		len -= 4 + sizeof(*ddsHeader) + sizeof(*ddsHeaderDxt10);
	} else {
		data = buffer.b + 4 + sizeof(*ddsHeader);
		len -= 4 + sizeof(*ddsHeader);
	}

	if (width)
		*width = (int)ddsHeader->width;
	if (height)
		*height = (int)ddsHeader->height;

	if (numMips) {
		if (ddsHeader->flags & _DDSFLAGS_MIPMAPCOUNT)
			*numMips = (int)ddsHeader->numMips;
		else
			*numMips = 1;
	}

	//
	// Convert DXGI format/FourCC into Vulkan format
	//
	if (ddsHeaderDxt10) {
		switch (ddsHeaderDxt10->dxgiFormat) {
		case DXGI_FORMAT_BC1_TYPELESS:
		case DXGI_FORMAT_BC1_UNORM:
			*picFormat = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC1_UNORM_SRGB:
			*picFormat = VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
			break;

		case DXGI_FORMAT_BC2_TYPELESS:
		case DXGI_FORMAT_BC2_UNORM:
			*picFormat = VK_FORMAT_BC2_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC2_UNORM_SRGB:
			*picFormat = VK_FORMAT_BC2_SRGB_BLOCK;
			break;

		case DXGI_FORMAT_BC3_TYPELESS:
		case DXGI_FORMAT_BC3_UNORM:
			*picFormat = VK_FORMAT_BC3_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC3_UNORM_SRGB:
			*picFormat = VK_FORMAT_BC3_SRGB_BLOCK;
			break;

		case DXGI_FORMAT_BC4_TYPELESS:
		case DXGI_FORMAT_BC4_UNORM:
			*picFormat = VK_FORMAT_BC4_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC4_SNORM:
			*picFormat = VK_FORMAT_BC4_SNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC5_TYPELESS:
		case DXGI_FORMAT_BC5_UNORM:
			*picFormat = VK_FORMAT_BC5_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC5_SNORM:
			*picFormat = VK_FORMAT_BC5_SNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC6H_TYPELESS:
		case DXGI_FORMAT_BC6H_UF16:
			*picFormat = VK_FORMAT_BC6H_UFLOAT_BLOCK;
			break;

		case DXGI_FORMAT_BC6H_SF16:
			*picFormat = VK_FORMAT_BC6H_SFLOAT_BLOCK;
			break;

		case DXGI_FORMAT_BC7_TYPELESS:
		case DXGI_FORMAT_BC7_UNORM:
			*picFormat = VK_FORMAT_BC7_UNORM_BLOCK;
			break;

		case DXGI_FORMAT_BC7_UNORM_SRGB:
			*picFormat = VK_FORMAT_BC7_SRGB_BLOCK;
			break;

		case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
			*picFormat = VK_FORMAT_R8G8B8A8_SRGB;
			break;

		case DXGI_FORMAT_R8G8B8A8_UNORM:
		case DXGI_FORMAT_R8G8B8A8_SNORM:
			*picFormat = VK_FORMAT_R8G8B8A8_UNORM;
			break;

		default:
			ri.Printf(PRINT_ALL, "DDS File %s has unsupported DXGI format %d.\n", filename, ddsHeaderDxt10->dxgiFormat);
			ri.FS_FreeFile(buffer.v);
			return;
		}
	} else {
		if (ddsHeader->pixelFormatFlags & DDSPF_FOURCC) {
			if (ddsHeader->fourCC == EncodeFourCC("DXT1"))
				*picFormat = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("DXT2") || ddsHeader->fourCC == EncodeFourCC("DXT3"))
				*picFormat = VK_FORMAT_BC2_UNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("DXT4") || ddsHeader->fourCC == EncodeFourCC("DXT5"))
				*picFormat = VK_FORMAT_BC3_UNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("ATI1") || ddsHeader->fourCC == EncodeFourCC("BC4U"))
				*picFormat = VK_FORMAT_BC4_UNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("BC4S"))
				*picFormat = VK_FORMAT_BC4_SNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("ATI2") || ddsHeader->fourCC == EncodeFourCC("BC5U"))
				*picFormat = VK_FORMAT_BC5_UNORM_BLOCK;
			else if (ddsHeader->fourCC == EncodeFourCC("BC5S"))
				*picFormat = VK_FORMAT_BC5_SNORM_BLOCK;
			else {
				ri.Printf(PRINT_ALL, "DDS File %s has unsupported FourCC.\n", filename);
				ri.FS_FreeFile(buffer.v);
				return;
			}
		} else if (ddsHeader->pixelFormatFlags == (DDSPF_RGB | DDSPF_ALPHAPIXELS) && ddsHeader->rgbBitCount == 32 &&
				   ddsHeader->rBitMask == 0x000000ff && ddsHeader->gBitMask == 0x0000ff00 &&
				   ddsHeader->bBitMask == 0x00ff0000 && ddsHeader->aBitMask == 0xff000000) {
			*picFormat = VK_FORMAT_R8G8B8A8_UNORM;
		} else {
			ri.Printf(PRINT_ALL, "DDS File %s has unsupported RGBA format.\n", filename);
			ri.FS_FreeFile(buffer.v);
			return;
		}
	}

	if (len <= 0) {
		ri.FS_FreeFile(buffer.v);
		return;
	}

	*pic = ri.Malloc(len);
	Com_Memcpy(*pic, data, len);
	if (dataSize)
		*dataSize = len;

	ri.FS_FreeFile(buffer.v);
}

void R_SaveDDS(const char *filename, byte *pic, int width, int height, int depth) {
	byte *data;
	ddsHeader_t *ddsHeader;
	int picSize, size;

	if (!depth)
		depth = 1;

	picSize = width * height * depth * 4;
	size = (int)(4 + sizeof(*ddsHeader) + picSize);
	data = ri.Malloc(size);

	data[0] = 'D';
	data[1] = 'D';
	data[2] = 'S';
	data[3] = ' ';

	ddsHeader = (ddsHeader_t *)(data + 4);
	Com_Memset(ddsHeader, 0, sizeof(ddsHeader_t));

	ddsHeader->headerSize = 0x7c;
	ddsHeader->flags = _DDSFLAGS_REQUIRED;
	ddsHeader->height = height;
	ddsHeader->width = width;
	ddsHeader->always_0x00000020 = 0x00000020;
	ddsHeader->caps = DDSCAPS_COMPLEX | DDSCAPS_REQUIRED;

	if (depth == 6)
		ddsHeader->caps2 = DDSCAPS2_CUBEMAP;

	ddsHeader->pixelFormatFlags = DDSPF_RGB | DDSPF_ALPHAPIXELS;
	ddsHeader->rgbBitCount = 32;
	ddsHeader->rBitMask = 0x000000ff;
	ddsHeader->gBitMask = 0x0000ff00;
	ddsHeader->bBitMask = 0x00ff0000;
	ddsHeader->aBitMask = 0xff000000;

	Com_Memcpy(data + 4 + sizeof(*ddsHeader), pic, picSize);

	ri.FS_WriteFile(filename, data, size);

	ri.Free(data);
}
