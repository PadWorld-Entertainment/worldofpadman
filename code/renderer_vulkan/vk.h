#pragma once

#include "vulkan/vulkan.h"
#include "tr_common.h"

#define MAX_SWAPCHAIN_IMAGES 8
#define MIN_SWAPCHAIN_IMAGES_IMM 3
#define MIN_SWAPCHAIN_IMAGES_FIFO 3
#define MIN_SWAPCHAIN_IMAGES_FIFO_0 4
#define MIN_SWAPCHAIN_IMAGES_MAILBOX 3

#define MAX_VK_SAMPLERS 32
#define MAX_VK_PIPELINES ((1024 + 128) * 2)

#define VERTEX_BUFFER_SIZE (4 * 1024 * 1024) /* by default */
#define VERTEX_BUFFER_SIZE_HI (8 * 1024 * 1024)

#ifdef __PS5__
#define STAGING_BUFFER_SIZE (32 * 1024 * 1024)
#define STAGING_BUFFER_SIZE_HI (32 * 1024 * 1024)
#define USE_UPLOAD_QUEUE
#else
#define STAGING_BUFFER_SIZE (2 * 1024 * 1024)	  /* by default */
#define STAGING_BUFFER_SIZE_HI (24 * 1024 * 1024) /* enough for max.texture size upload with all mip levels at once */
#endif

#define IMAGE_CHUNK_SIZE (32 * 1024 * 1024)
#define MAX_IMAGE_CHUNKS 56

#define NUM_COMMAND_BUFFERS 2 // number of command buffers / render semaphores / framebuffer sets

#define USE_REVERSED_DEPTH

// #define USE_UPLOAD_QUEUE

#define VK_NUM_BLOOM_PASSES 4

#define MAX_SHADOW_CASCADES 4
#define MAX_DRAWN_PSHADOWS 16

#ifndef _DEBUG
#define USE_DEDICATED_ALLOCATION
#endif
// #define MIN_IMAGE_ALIGN (128*1024)
#define MAX_ATTACHMENTS_IN_POOL                                                                                        \
	(56 + VK_NUM_BLOOM_PASSES * 2) // depth + msaa + resolve + depth-resolve + screenmap + bloom + sun_shadow[4] +     \
								   // screen_shadow[2] + pshadow[16] + ssao[2] + sunrays[2] + post_scratch + exposure[6]

#define VK_DESC_STORAGE 0
#define VK_DESC_UNIFORM 0
#define VK_DESC_TEXTURE0 1
#define VK_DESC_TEXTURE1 2
#define VK_DESC_TEXTURE2 3
#define VK_DESC_FOG_COLLAPSE 4
#define VK_DESC_COUNT 5

#define VK_DESC_TEXTURE_BASE VK_DESC_TEXTURE0
#define VK_DESC_FOG_ONLY VK_DESC_TEXTURE1
#define VK_DESC_FOG_DLIGHT VK_DESC_TEXTURE1

typedef enum {
	TYPE_COLOR_BLACK,
	TYPE_COLOR_WHITE,
	TYPE_COLOR_GREEN,
	TYPE_COLOR_RED,
	TYPE_FOG_ONLY,
	TYPE_DOT,

	TYPE_SIGNLE_TEXTURE_LIGHTING,
	TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR,

	TYPE_SIGNLE_TEXTURE_DF,

	TYPE_GENERIC_BEGIN, // start of non-env/env shader pairs
	TYPE_SIGNLE_TEXTURE = TYPE_GENERIC_BEGIN,
	TYPE_SIGNLE_TEXTURE_ENV,

	TYPE_SIGNLE_TEXTURE_IDENTITY,
	TYPE_SIGNLE_TEXTURE_IDENTITY_ENV,

	TYPE_SIGNLE_TEXTURE_FIXED_COLOR,
	TYPE_SIGNLE_TEXTURE_FIXED_COLOR_ENV,

	TYPE_SIGNLE_TEXTURE_ENT_COLOR,
	TYPE_SIGNLE_TEXTURE_ENT_COLOR_ENV,

	TYPE_MULTI_TEXTURE_ADD2_IDENTITY,
	TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV,
	TYPE_MULTI_TEXTURE_MUL2_IDENTITY,
	TYPE_MULTI_TEXTURE_MUL2_IDENTITY_ENV,

	TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR,
	TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV,
	TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR,
	TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR_ENV,

	TYPE_MULTI_TEXTURE_MUL2,
	TYPE_MULTI_TEXTURE_MUL2_ENV,
	TYPE_MULTI_TEXTURE_ADD2_1_1,
	TYPE_MULTI_TEXTURE_ADD2_1_1_ENV,
	TYPE_MULTI_TEXTURE_ADD2,
	TYPE_MULTI_TEXTURE_ADD2_ENV,

	TYPE_MULTI_TEXTURE_MUL3,
	TYPE_MULTI_TEXTURE_MUL3_ENV,
	TYPE_MULTI_TEXTURE_ADD3_1_1,
	TYPE_MULTI_TEXTURE_ADD3_1_1_ENV,
	TYPE_MULTI_TEXTURE_ADD3,
	TYPE_MULTI_TEXTURE_ADD3_ENV,

	TYPE_BLEND2_ADD,
	TYPE_BLEND2_ADD_ENV,
	TYPE_BLEND2_MUL,
	TYPE_BLEND2_MUL_ENV,
	TYPE_BLEND2_ALPHA,
	TYPE_BLEND2_ALPHA_ENV,
	TYPE_BLEND2_ONE_MINUS_ALPHA,
	TYPE_BLEND2_ONE_MINUS_ALPHA_ENV,
	TYPE_BLEND2_MIX_ALPHA,
	TYPE_BLEND2_MIX_ALPHA_ENV,

	TYPE_BLEND2_MIX_ONE_MINUS_ALPHA,
	TYPE_BLEND2_MIX_ONE_MINUS_ALPHA_ENV,

	TYPE_BLEND2_DST_COLOR_SRC_ALPHA,
	TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV,

	TYPE_BLEND3_ADD,
	TYPE_BLEND3_ADD_ENV,
	TYPE_BLEND3_MUL,
	TYPE_BLEND3_MUL_ENV,
	TYPE_BLEND3_ALPHA,
	TYPE_BLEND3_ALPHA_ENV,
	TYPE_BLEND3_ONE_MINUS_ALPHA,
	TYPE_BLEND3_ONE_MINUS_ALPHA_ENV,
	TYPE_BLEND3_MIX_ALPHA,
	TYPE_BLEND3_MIX_ALPHA_ENV,
	TYPE_BLEND3_MIX_ONE_MINUS_ALPHA,
	TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV,

	TYPE_BLEND3_DST_COLOR_SRC_ALPHA,
	TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV,

	TYPE_GENERIC_END = TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV,

	TYPE_LIGHTALL = TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV + 1,
	TYPE_LIGHTALL_DLIGHT,
	TYPE_LIGHTALL_DLIGHT_LINEAR

} Vk_Shader_Type;

// used with cg_shadows == 2
typedef enum {
	SHADOW_DISABLED,
	SHADOW_EDGES,
	SHADOW_FS_QUAD,
} Vk_Shadow_Phase;

typedef enum { TRIANGLE_LIST = 0, TRIANGLE_STRIP, LINE_LIST, POINT_LIST } Vk_Primitive_Topology;

typedef enum {
	DEPTH_RANGE_NORMAL, // [0..1]
	DEPTH_RANGE_ZERO,	// [0..0]
	DEPTH_RANGE_ONE,	// [1..1]
	DEPTH_RANGE_WEAPON, // [0..0.3]
	DEPTH_RANGE_COUNT
} Vk_Depth_Range;

typedef struct {
	VkSamplerAddressMode address_mode; // clamp/repeat texture addressing mode
	int gl_mag_filter;				   // GL_XXX mag filter
	int gl_min_filter;				   // GL_XXX min filter
	qboolean max_lod_1_0;			   // fixed 1.0 lod
	qboolean noAnisotropy;
} Vk_Sampler_Def;

typedef enum { RENDER_PASS_MAIN = 0, RENDER_PASS_SCREENMAP, RENDER_PASS_POST_BLOOM, RENDER_PASS_COUNT } renderPass_t;

typedef struct {
	Vk_Shader_Type shader_type;
	unsigned int state_bits; // GLS_XXX flags
	cullType_t face_culling;
	qboolean polygon_offset;
	qboolean mirror;
	Vk_Shadow_Phase shadow_phase;
	Vk_Primitive_Topology primitives;
	int line_width;
	int fog_stage; // off, fog-in / fog-out
	int abs_light;
	int allow_discard;
	int acff; // none, rgb, rgba, alpha
	struct {
		byte rgb;
		byte alpha;
	} color;
	uint8_t color_mask; // 0 = default all RGBA, 0x10 | VkColorComponentFlags = explicit mask
	uint32_t lightall_flags;
} Vk_Pipeline_Def;

typedef struct VK_Pipeline {
	Vk_Pipeline_Def def;
	VkPipeline handle[RENDER_PASS_COUNT];
} VK_Pipeline_t;

typedef struct {
	float sort;
	int numEntities;
	int entityNums[8];
	vec3_t entityOrigins[8];
	float entityRadiuses[8];
	float viewRadius;
	float lightRadius;
	vec3_t viewOrigin;
	vec3_t lightOrigin;
	vec3_t lightViewAxis[3];
	float mvp[16];
} pshadow_t;

// this structure must be in sync with shader uniforms!
typedef struct vkUniform_s {
	// light/env parameters:
	vec4_t eyePos; // vertex
	union {
		struct {
			vec4_t pos;	   // vertex: light origin
			vec4_t color;  // fragment: rgb + 1/(r*r)
			vec4_t vector; // fragment: linear dynamic light
		} light;
		struct {
			vec4_t color[3]; // ent.color[3]
		} ent;
	};
	// fog parameters:
	vec4_t fogDistanceVector; // vertex
	vec4_t fogDepthVector;	  // vertex
	vec4_t fogEyeT;			  // vertex
	vec4_t fogColor;		  // fragment
	// lightall material & lighting parameters (appended after first 128 bytes):
	vec4_t normalScale;	   // xy = normal strength, z = 1, w = parallax depth
	vec4_t specularScale;  // rgb = specular / (smoothness, metal), a = gloss
	vec4_t directedLight;  // xyz = entity directed light (0..1), w = deluxeSpecular
	vec4_t ambientLight;   // xyz = entity ambient light (0..1), w = parallaxMapOffset
	vec4_t lightDir;	   // xyz = entity light direction (object space), w = packed glossType/parallaxShadows
	// sun shadow & screen parameters (appended after first 208 bytes, total 272 bytes):
	vec4_t sunDir;	   // xyz = sun direction (object space), w = sunlightMode
	vec4_t sunColor;   // rgb = sun color, a = sunShadowScale
	vec4_t screenInfo; // xy = 1/renderWidth, 1/renderHeight, z = sunShadowsActive, w = r_pbr
	vec4_t cubeMapInfo; // xyz = (cubemapOrigin - viewOrigin)/parallaxRadius, w = 1/parallaxRadius
} vkUniform_t;

#define LIGHTALL_LIGHTMAP (1u << 0)
#define LIGHTALL_LIGHT_VECTOR (1u << 1)
#define LIGHTALL_LIGHT_VERTEX (1u << 2)
#define LIGHTALL_NORMALMAP (1u << 3)
#define LIGHTALL_PARALLAXMAP (1u << 4)
#define LIGHTALL_DELUXEMAP (1u << 5)
#define LIGHTALL_SPECULARMAP (1u << 6)
#define LIGHTALL_SHADOWMAP (1u << 7)
#define LIGHTALL_CUBEMAP (1u << 8)

#define TESS_XYZ (1)
#define TESS_RGBA0 (2)
#define TESS_RGBA1 (4)
#define TESS_RGBA2 (8)
#define TESS_ST0 (16)
#define TESS_ST1 (32)
#define TESS_ST2 (64)
#define TESS_NNN (128)
#define TESS_VPOS (256)	  // uniform with eyePos
#define TESS_ENV (512)	  // mark shader stage with environment mapping
#define TESS_ENT0 (1024)  // uniform with ent.color[0]
#define TESS_ENT1 (2048)  // uniform with ent.color[1]
#define TESS_ENT2 (4096)  // uniform with ent.color[2]
#define TESS_TAN (8192)	  // vertex tangents
#define TESS_LDIR (16384) // vertex light direction
//
// Initialization.
//

// Initializes VK_Instance structure.
// After calling this function we get fully functional vulkan subsystem.
void vk_initialize(void);

// Called after initialization or renderer restart
void vk_init_descriptors(void);

// Shutdown vulkan subsystem by releasing resources acquired by Vk_Instance.
void vk_shutdown(refShutdownCode_t code);

// Releases vulkan resources allocated during program execution.
// This effectively puts vulkan subsystem into initial state (the state we have after vk_initialize call).
void vk_release_resources(void);

void vk_wait_idle(void);
void vk_queue_wait_idle(void);

//
// Resources allocation.
//
void vk_create_image(image_t *image, int width, int height, int mip_levels);
void vk_upload_image_data(image_t *image, int x, int y, int width, int height, int miplevels, const byte *pixels,
						  int size, qboolean update);
void vk_update_descriptor_set(image_t *image, qboolean mipmap);
void vk_destroy_image_resources(VkImage *image, VkImageView *imageView);
void vk_update_attachment_descriptors(void);
void vk_destroy_samplers(void);

uint32_t vk_find_pipeline_ext(uint32_t base, const Vk_Pipeline_Def *def, qboolean use);
void vk_get_pipeline_def(uint32_t pipeline, Vk_Pipeline_Def *def);

void vk_create_post_process_pipeline(int program_index, uint32_t width, uint32_t height);
void vk_create_pipelines(void);

//
// Rendering setup.
//

void vk_clear_color(const vec4_t color);
void vk_clear_depth(qboolean clear_stencil);
void vk_begin_frame(void);
void vk_end_frame(void);
void vk_present_frame(void);

void vk_end_render_pass(void);
void vk_begin_main_render_pass(void);
void vk_begin_depth_prepass(void);
void vk_begin_main_load_render_pass(void);
void vk_begin_sun_shadow_pass(int cascade);
void vk_begin_pshadow_pass(int index);
void vk_run_depth_resolve(void);
void vk_run_shadowmask(const float invViewProj[16], const float sunShadowMvp[MAX_SHADOW_CASCADES][16],
					   const vec3_t eyePos, float zNear, float zFar);
void vk_run_shadow_blur(float zNear, float zFar);
void vk_draw_depth_geometry(qboolean isSunShadow, qboolean isPshadow, qboolean alphaTest, cullType_t cull,
							int atestFunc, float atestVal, VkDescriptorSet diffuseDesc);
void vk_draw_pshadow_geometry(int pshadowIdx, const pshadow_t *ps, const float modelMatrix[16]);
void vk_sync_screen_shadow_image(void);

void vk_bind_pipeline(uint32_t pipeline);
void vk_bind_index(void);
void vk_bind_index_ext(const int numIndexes, const uint32_t *indexes);
void vk_bind_geometry(uint32_t flags);
void vk_bind_lighting(int stage, int bundle);
void vk_draw_geometry(Vk_Depth_Range depth_range, qboolean indexed);
void vk_draw_dot(uint32_t storage_offset);

void vk_read_pixels(byte *buffer, uint32_t width, uint32_t height); // screenshots
qboolean vk_bloom(void);

qboolean vk_alloc_vbo(const byte *vbo_data, int vbo_size);
void vk_update_mvp(const float *m);

uint32_t vk_tess_index(uint32_t numIndexes, const void *src);
void vk_bind_index_buffer(VkBuffer buffer, uint32_t offset);
#ifdef USE_VBO
void vk_draw_indexed(uint32_t indexCount, uint32_t firstIndex);
#endif
void vk_reset_descriptor(int index);
void vk_update_descriptor(int index, VkDescriptorSet descriptor);
void vk_update_descriptor_offset(int index, uint32_t offset);
VkDescriptorSet vk_get_material_descriptor(const image_t *diffuse, const image_t *lightmap, const image_t *normal,
										   const image_t *deluxe, const image_t *specular, const image_t *fog,
										   const image_t *shadow, const image_t *cubemap);
void vk_run_ssao(float zNear, float zFar, float fovX, float fovY);
void vk_post_process(void);
void vk_create_cubemap_image(image_t *image, int size, int mipLevels);
void vk_upload_cubemap_face(image_t *image, int face, int mip, int width, int height, const byte *data, int dataSize);
void vk_capture_cubemap_face(image_t *cubemap, int face, int size);
void vk_generate_cubemap_mips(image_t *cubemap, int size, int mipLevels);
void vk_readback_cubemap_face(const image_t *cubemap, int face, int size, byte *dstRgba);
void vk_bind_material_descriptor(VkDescriptorSet descriptor);
void vk_bind_lighting_tangent(int stage, int bundle);

void vk_update_post_process_pipelines(void);

const char *vk_format_string(VkFormat format);
void vk_set_color_mask(qboolean r, qboolean g, qboolean b, qboolean a);
qboolean vk_format_is_compressed(VkFormat format);
qboolean vk_format_is_sampled_supported(VkFormat format);

void VBO_PrepareQueues(void);
void VBO_RenderIBOItems(void);
void VBO_ClearQueue(void);

typedef struct vk_tess_s {
	VkCommandBuffer command_buffer;

	VkSemaphore image_acquired;
	uint32_t swapchain_image_index;
	qboolean swapchain_image_acquired;
#ifdef USE_UPLOAD_QUEUE
	VkSemaphore rendering_finished2;
#endif
	VkFence rendering_finished_fence;
	qboolean waitForFence;

	VkBuffer vertex_buffer;
	byte *vertex_buffer_ptr;	   // pointer to mapped vertex buffer
	uint32_t vertex_buffer_offset; // VkDeviceSize

	VkDescriptorSet uniform_descriptor;
	VkDescriptorSet shadow_uniform_descriptor;
	uint32_t uniform_read_offset;
	VkDeviceSize buf_offset[10];
	VkDeviceSize vbo_offset[10];

	VkBuffer curr_index_buffer;
	uint32_t curr_index_offset;

	struct {
		uint32_t start, end;
		VkDescriptorSet current[5]; // 0:uniform, 1:color0, 2:color1, 3:color2, 4:fog
		uint32_t offset[1];			// 0 (uniform)
	} descriptor_set;

	VkDescriptorSet material_descriptor;
	VkPipelineLayout active_pipeline_layout;
	float mvp[16];
	qboolean mvp_valid;

	Vk_Depth_Range depth_range;
	VkPipeline last_pipeline;

	uint32_t num_indexes; // value from most recent vk_bind_index() call

	VkRect2D scissor_rect;
} vk_tess_t;

// Vk_Instance contains engine-specific vulkan resources that persist entire renderer lifetime.
// This structure is initialized/deinitialized by vk_initialize/vk_shutdown functions correspondingly.
typedef struct {
	VkPhysicalDevice physical_device;
	VkSurfaceFormatKHR base_format;
	VkSurfaceFormatKHR present_format;

	uint32_t queue_family_index;
	VkDevice device;
	VkQueue queue;

	VkSwapchainKHR swapchain;
	uint32_t swapchain_image_count;
	VkImage swapchain_images[MAX_SWAPCHAIN_IMAGES];
	qboolean swapchain_images_inited[MAX_SWAPCHAIN_IMAGES];
	VkImageView swapchain_image_views[MAX_SWAPCHAIN_IMAGES];
	VkSemaphore swapchain_rendering_finished[MAX_SWAPCHAIN_IMAGES];
	// uint32_t swapchain_image_index;

	VkCommandPool command_pool;
#ifdef USE_UPLOAD_QUEUE
	VkCommandBuffer staging_command_buffer;
#endif

	VkDeviceMemory image_memory[MAX_ATTACHMENTS_IN_POOL];
	uint32_t image_memory_count;

	struct {
		VkRenderPass main;
		VkRenderPass main_load;
		VkRenderPass depth_prepass;
		VkRenderPass depth_resolve;
		VkRenderPass sun_shadow;
		VkRenderPass screen_shadow;
		VkRenderPass screenmap;
		VkRenderPass gamma;
		VkRenderPass capture;
		VkRenderPass bloom_extract;
		VkRenderPass blur[VK_NUM_BLOOM_PASSES * 2]; // horizontal-vertical pairs
		VkRenderPass post_bloom;
		VkRenderPass post_resume;
		VkRenderPass hdr_post;
		VkRenderPass exposure_clear;
		VkRenderPass exposure_blend;
	} render_pass;

	VkDescriptorPool descriptor_pool;
	VkDescriptorSetLayout set_layout_sampler;	 // combined image sampler
	VkDescriptorSetLayout set_layout_uniform;	 // dynamic uniform buffer
	VkDescriptorSetLayout set_layout_storage;	 // feedback buffer
	VkDescriptorSetLayout set_layout_material;	 // lightall material textures (bindings 0..7)
	VkDescriptorSetLayout set_layout_shadowmask; // sceneDepth + 4 cascade shadow maps
	VkDescriptorSetLayout set_layout_depthblur;	 // image + depth sampler
	VkDescriptorSetLayout set_layout_tonemap;	 // sceneColor + levelsMap + ssaoMap + sunraysMap

	VkPipelineLayout pipeline_layout;				   // default shaders
	VkPipelineLayout pipeline_layout_storage;		   // flare test shader layout
	VkPipelineLayout pipeline_layout_post_process;	   // post-processing
	VkPipelineLayout pipeline_layout_blend;			   // post-processing
	VkPipelineLayout pipeline_layout_lightall;		   // lightall & material dlight shaders
	VkPipelineLayout pipeline_layout_shadowmask;	   // shadowmask fullscreen pass
	VkPipelineLayout pipeline_layout_depthblur;		   // depth-aware blur pass
	VkPipelineLayout pipeline_layout_pshadow;		   // projected shadow pass
	VkPipelineLayout pipeline_layout_ssao;			   // SSAO fullscreen pass
	VkPipelineLayout pipeline_layout_sunrays_extract;  // sun rays extraction pass
	VkPipelineLayout pipeline_layout_sunrays_blur;	   // sun rays radial blur pass
	VkPipelineLayout pipeline_layout_calclevels;	   // auto-exposure luminance reduction
	VkPipelineLayout pipeline_layout_tonemap;		   // filmic tonemap + composite pass

	VkDescriptorSet color_descriptor;
	VkDescriptorSet shadowmask_descriptor;
	VkDescriptorSet depth_resolve_descriptor;
	VkDescriptorSet depthblur_descriptor[2];
	VkDescriptorSet post_scratch_descriptor;
	VkDescriptorSet tonemap_descriptor;

	VkImage color_image;
	VkImageView color_image_view;

	VkImage bloom_image[1 + VK_NUM_BLOOM_PASSES * 2];
	VkImageView bloom_image_view[1 + VK_NUM_BLOOM_PASSES * 2];

	VkDescriptorSet bloom_image_descriptor[1 + VK_NUM_BLOOM_PASSES * 2];

	VkImage depth_image;
	VkImageView depth_image_view;
	VkImageView depth_sampler_view;

	VkImage depth_resolve_image;
	VkImageView depth_resolve_view;

	VkSampler shadow_sampler;

	struct {
		VkImage image[MAX_SHADOW_CASCADES];
		VkImageView view[MAX_SHADOW_CASCADES];
	} sun_shadow;

	struct {
		VkImage image[2];
		VkImageView view[2];
	} screen_shadow;

	struct {
		VkImage image[MAX_DRAWN_PSHADOWS];
		VkImageView view[MAX_DRAWN_PSHADOWS];
		VkDescriptorSet descriptor[MAX_DRAWN_PSHADOWS];
		qboolean active;
	} pshadow;

	VkImage msaa_image;
	VkImageView msaa_image_view;

	// screenMap
	struct {
		VkDescriptorSet color_descriptor;
		VkImage color_image;
		VkImageView color_image_view;

		VkImage color_image_msaa;
		VkImageView color_image_view_msaa;

		VkImage depth_image;
		VkImageView depth_image_view;

	} screenMap;

	struct {
		VkImage image;
		VkImageView image_view;
	} capture;

	VkImage post_scratch_image;
	VkImageView post_scratch_view;

	struct {
		VkImage image[2];
		VkImageView view[2];
		VkDescriptorSet descriptor;
		VkDescriptorSet blur_descriptor[2];
		uint32_t width;
		uint32_t height;
	} ssao;

	struct {
		VkImage image[2];
		VkImageView view[2];
		VkDescriptorSet extract_descriptor;
		VkDescriptorSet blur_descriptor[2];
		uint32_t width;
		uint32_t height;
	} sunrays;

	struct {
		VkFormat format;
		VkImage mip_image[4];
		VkImageView mip_view[4];
		VkImage target_image;
		VkImageView target_view;
		VkImage calc_image;
		VkImageView calc_view;
		VkDescriptorSet mip_descriptor[5]; // [0..3]: mip 0..3 -> next, [4]: target -> calc blend
		qboolean calc_initialized;
	} exposure;

	struct {
		VkFramebuffer blur[VK_NUM_BLOOM_PASSES * 2];
		VkFramebuffer bloom_extract;
		VkFramebuffer main[MAX_SWAPCHAIN_IMAGES];
		VkFramebuffer gamma[MAX_SWAPCHAIN_IMAGES];
		VkFramebuffer depth_prepass;
		VkFramebuffer depth_resolve;
		VkFramebuffer sun_shadow[MAX_SHADOW_CASCADES];
		VkFramebuffer screen_shadow[2];
		VkFramebuffer pshadow[MAX_DRAWN_PSHADOWS];
		VkFramebuffer post_scratch;
		VkFramebuffer ssao[2];
		VkFramebuffer sunrays[2];
		VkFramebuffer exposure_mip[4];
		VkFramebuffer exposure_target;
		VkFramebuffer exposure_calc;
		VkFramebuffer screenmap;
		VkFramebuffer capture;
	} framebuffers;

#ifdef USE_UPLOAD_QUEUE
	VkSemaphore rendering_finished; // reference to vk.cmd->rendering_finished2
	VkSemaphore image_uploaded2;
	VkSemaphore image_uploaded; // reference to vk.image_uploaded2
#endif

	vk_tess_t tess[NUM_COMMAND_BUFFERS], *cmd;
	int cmd_index;

	struct {
		VkBuffer buffer;
		byte *buffer_ptr;
		VkDeviceMemory memory;
		VkDescriptorSet descriptor;
	} storage;

	uint32_t uniform_item_size;
	uint32_t uniform_alignment;
	uint32_t storage_alignment;

	struct {
		VkBuffer vertex_buffer;
		VkDeviceMemory buffer_memory;
	} vbo;

	// host visible memory that holds vertex, index and uniform data
	VkDeviceMemory geometry_buffer_memory;
	VkDeviceSize geometry_buffer_size;
	VkDeviceSize geometry_buffer_size_new;

	// statistics
	struct {
		VkDeviceSize vertex_buffer_max;
		uint32_t push_size;
		uint32_t push_size_max;
	} stats;

	//
	// Shader modules.
	//
	struct {
		struct {
			VkShaderModule gen[3][2][2][2]; // tx[0,1,2], cl[0,1] env0[0,1] fog[0,1]
			VkShaderModule ident1[2][2][2]; // tx[0,1], env0[0,1] fog[0,1]
			VkShaderModule fixed[2][2][2];	// tx[0,1], env0[0,1] fog[0,1]
			VkShaderModule light[2];		// fog[0,1]
			VkShaderModule lightall[2];		// fog[0,1]
			VkShaderModule light_mat[2];	// fog[0,1]
		} vert;
		struct {
			VkShaderModule gen0_df;
			VkShaderModule gen[3][2][2]; // tx[0,1,2] cl[0,1] fog[0,1]
			VkShaderModule ident1[2][2]; // tx[0,1], fog[0,1]
			VkShaderModule fixed[2][2];	 // tx[0,1], fog[0,1]
			VkShaderModule ent[1][2];	 // tx[0], fog[0,1]
			VkShaderModule light[2][2];	 // linear[0,1] fog[0,1]
			VkShaderModule lightall[2];	 // fog[0,1]
			VkShaderModule light_mat[2][2]; // linear[0,1] fog[0,1]
		} frag;

		VkShaderModule color_fs;
		VkShaderModule color_vs;

		VkShaderModule bloom_fs;
		VkShaderModule blur_fs;
		VkShaderModule blend_fs;

		VkShaderModule gamma_fs;
		VkShaderModule gamma_vs;

		VkShaderModule fog_fs;
		VkShaderModule fog_vs;

		VkShaderModule dot_fs;
		VkShaderModule dot_vs;

		VkShaderModule shadowfill_vs;
		VkShaderModule shadowfill_fs;
		VkShaderModule shadowfill_atest_vs;
		VkShaderModule shadowfill_atest_fs;
		VkShaderModule depth_resolve_fs;
		VkShaderModule shadowmask_fs;
		VkShaderModule depthblur_h_fs;
		VkShaderModule depthblur_v_fs;
		VkShaderModule pshadow_vs;
		VkShaderModule pshadow_fs;

		VkShaderModule ssao_fs;
		VkShaderModule sunrays_extract_fs;
		VkShaderModule sunrays_blur_fs;
		VkShaderModule calclevels_first_fs;
		VkShaderModule calclevels_down_fs;
		VkShaderModule tonemap_fs;
		VkShaderModule post_copy_fs;
	} modules;

	VkPipelineCache pipelineCache;

	VK_Pipeline_t pipelines[MAX_VK_PIPELINES];
	uint32_t pipelines_count;
	uint32_t pipelines_world_base;

	// pipeline statistics
	int32_t pipeline_create_count;

	//
	// Standard pipelines.
	//
	uint32_t skybox_pipeline;

	// dim 0: 0 - front side, 1 - back size
	// dim 1: 0 - normal view, 1 - mirror view
	uint32_t shadow_volume_pipelines[2][2];
	uint32_t shadow_finish_pipeline;

	// dim 0 is based on fogPass_t: 0 - corresponds to FP_EQUAL, 1 - corresponds to FP_LE.
	// dim 1 is directly a cullType_t enum value.
	// dim 2 is a polygon offset value (0 - off, 1 - on).
	uint32_t fog_pipelines[2][3][2];

	// dim 0 is based on dlight additive flag: 0 - not additive, 1 - additive
	// dim 1 is directly a cullType_t enum value.
	// dim 2 is a polygon offset value (0 - off, 1 - on).
#ifdef USE_LEGACY_DLIGHTS
	uint32_t dlight_pipelines[2][3][2];
#endif

	// cullType[3], polygonOffset[2], fogStage[2], absLight[2]
#ifdef USE_PMLIGHT
	uint32_t dlight_pipelines_x[3][2][2][2];
	uint32_t dlight1_pipelines_x[3][2][2][2];
#endif

	// debug visualization pipelines
	uint32_t tris_debug_pipeline;
	uint32_t tris_mirror_debug_pipeline;
	uint32_t tris_debug_green_pipeline;
	uint32_t tris_mirror_debug_green_pipeline;
	uint32_t tris_debug_red_pipeline;
	uint32_t tris_mirror_debug_red_pipeline;

	uint32_t normals_debug_pipeline;
	uint32_t surface_debug_pipeline_solid;
	uint32_t surface_debug_pipeline_outline;
	uint32_t images_debug_pipeline;
	uint32_t images_debug_pipeline2;
	uint32_t surface_beam_pipeline;
	uint32_t surface_axis_pipeline;
	uint32_t dot_pipeline;

	VkPipeline gamma_pipeline;
	VkPipeline capture_pipeline;
	VkPipeline bloom_extract_pipeline;
	VkPipeline blur_pipeline[VK_NUM_BLOOM_PASSES * 2]; // horizontal & vertical pairs
	VkPipeline bloom_blend_pipeline;

	VkPipeline shadowfill_pipelines[3][4];	  // [cull][0=opaque, 1=GT0, 2=LT80, 3=GE80]
	VkPipeline depth_prepass_pipelines[3][4]; // [cull][0=opaque, 1=GT0, 2=LT80, 3=GE80]
	VkPipeline depth_resolve_pipeline;
	VkPipeline shadowmask_pipelines[3]; // [shadowFilter 0/1/2]
	VkPipeline depthblur_pipelines[2];	// [0: horizontal, 1: vertical]
	VkPipeline pshadow_pipeline;

	VkPipeline ssao_pipeline;
	VkPipeline ssao_blur_pipelines[2];
	VkPipeline sunrays_extract_pipeline;
	VkPipeline sunrays_blur_pipeline;
	VkPipeline calclevels_first_pipeline;
	VkPipeline calclevels_down_pipeline;
	VkPipeline exposure_blend_pipeline;
	VkPipeline tonemap_pipeline;
	VkPipeline post_copy_pipeline;

	uint32_t frame_count;
	qboolean active;
	qboolean fillModeNonSolid;
	qboolean wideLines;
	qboolean samplerAnisotropy;
	qboolean fragmentStores;
	qboolean dedicatedAllocation;
	qboolean debugMarkers;
	qboolean textureCompressionBC;
	qboolean depthClamp;

	VkColorComponentFlags color_write_mask;

	float maxAnisotropy;
	float maxLod;

	VkFormat color_format;
	VkFormat capture_format;
	VkFormat depth_format;
	VkFormat shadow_depth_format;
	VkFormat bloom_format;
	uint32_t shadow_map_size;

	VkImageLayout initSwapchainLayout;

	qboolean clearAttachment; // requires VK_IMAGE_USAGE_TRANSFER_DST_BIT for swapchains
	qboolean fboActive;
	qboolean blitEnabled;
	qboolean msaaActive;

	qboolean offscreenRender;

	qboolean windowAdjusted;
	int blitX0;
	int blitY0;
	int blitFilter;

	uint32_t renderWidth;
	uint32_t renderHeight;

	float renderScaleX;
	float renderScaleY;

	renderPass_t renderPassIndex;

	uint32_t screenMapWidth;
	uint32_t screenMapHeight;
	uint32_t screenMapSamples;

	uint32_t image_chunk_size;

	uint32_t maxBoundDescriptorSets;

#ifdef USE_UPLOAD_QUEUE
	VkFence aux_fence;
	qboolean aux_fence_wait;
#endif

	struct staging_buffer_s {
		VkBuffer handle;
		VkDeviceMemory memory;
		VkDeviceSize size;
		byte *ptr; // pointer to mapped staging buffer
#ifdef USE_UPLOAD_QUEUE
		VkDeviceSize offset;
#endif
	} staging_buffer;

	struct samplers_s {
		int count;
		Vk_Sampler_Def def[MAX_VK_SAMPLERS];
		VkSampler handle[MAX_VK_SAMPLERS];
		int filter_min;
		int filter_max;
	} samplers;

	struct defaults_t {
		VkDeviceSize staging_size;
		VkDeviceSize geometry_size;
	} defaults;

	char driverNote[200];

} Vk_Instance;

typedef struct {
	VkDeviceMemory memory;
	VkDeviceSize used;
} ImageChunk;

typedef struct {
	const image_t *diffuse;
	const image_t *lightmap;
	const image_t *normal;
	const image_t *deluxe;
	const image_t *specular;
	const image_t *fog;
	const image_t *shadow;
	VkImageView shadow_view;
	const image_t *cubemap;
	VkImageView cubemap_view;
	VkDescriptorSet descriptor;
} vk_material_set_t;

#define MAX_VK_MATERIAL_SETS 4096

// Vk_World contains vulkan resources/state requested by the game code.
// It is reinitialized on a map change.
typedef struct {
	//
	// Memory allocations.
	//
	int num_image_chunks;
	ImageChunk image_chunks[MAX_IMAGE_CHUNKS];

	vk_material_set_t material_sets[MAX_VK_MATERIAL_SETS];
	int num_material_sets;

	//
	// State.
	//

	// Descriptor sets corresponding to bound texture images.
	// VkDescriptorSet current_descriptor_sets[ MAX_TEXTURE_UNITS ];

	// This flag is used to decide whether framebuffer's depth attachment should be cleared
	// with vmCmdClearAttachment (dirty_depth_attachment != 0), or it have just been
	// cleared by render pass instance clear op (dirty_depth_attachment == 0).
	int dirty_depth_attachment;

	float modelview_transform[16];
} Vk_World;

extern Vk_Instance vk;	  // shouldn't be cleared during ref re-init
extern Vk_World vk_world; // this data is cleared during ref re-init
