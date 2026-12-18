#include "tr_local.h"
#ifdef __PS5__
#define VK_FENCE_TIMEOUT_NS UINT64_MAX
#else
#define VK_FENCE_TIMEOUT_NS (5 * 1000000000ULL)
#endif
#include "vk.h"
#include "vk_platform_sdl.h"

#if defined(_DEBUG)
#if defined(_WIN32)
#define USE_VK_VALIDATION
#include <windows.h> // for win32 debug callback
#endif
#endif

static int vkSamples = VK_SAMPLE_COUNT_1_BIT;
static int vkMaxSamples = VK_SAMPLE_COUNT_1_BIT;

static VkInstance vk_instance = VK_NULL_HANDLE;
static VkSurfaceKHR vk_surface = VK_NULL_HANDLE;

#ifndef NDEBUG
VkDebugReportCallbackEXT vk_debug_callback = VK_NULL_HANDLE;
#endif

//
// Vulkan API functions used by the renderer.
//
static PFN_vkCreateInstance qvkCreateInstance;
static PFN_vkEnumerateInstanceExtensionProperties qvkEnumerateInstanceExtensionProperties;

static PFN_vkCreateDevice qvkCreateDevice;
static PFN_vkDestroyInstance qvkDestroyInstance;
static PFN_vkEnumerateDeviceExtensionProperties qvkEnumerateDeviceExtensionProperties;
static PFN_vkEnumeratePhysicalDevices qvkEnumeratePhysicalDevices;
static PFN_vkGetDeviceProcAddr qvkGetDeviceProcAddr;
static PFN_vkGetPhysicalDeviceFeatures qvkGetPhysicalDeviceFeatures;
static PFN_vkGetPhysicalDeviceFormatProperties qvkGetPhysicalDeviceFormatProperties;
static PFN_vkGetPhysicalDeviceMemoryProperties qvkGetPhysicalDeviceMemoryProperties;
static PFN_vkGetPhysicalDeviceProperties qvkGetPhysicalDeviceProperties;
static PFN_vkGetPhysicalDeviceQueueFamilyProperties qvkGetPhysicalDeviceQueueFamilyProperties;
static PFN_vkDestroySurfaceKHR qvkDestroySurfaceKHR;
static PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR qvkGetPhysicalDeviceSurfaceCapabilitiesKHR;
static PFN_vkGetPhysicalDeviceSurfaceFormatsKHR qvkGetPhysicalDeviceSurfaceFormatsKHR;
static PFN_vkGetPhysicalDeviceSurfacePresentModesKHR qvkGetPhysicalDeviceSurfacePresentModesKHR;
static PFN_vkGetPhysicalDeviceSurfaceSupportKHR qvkGetPhysicalDeviceSurfaceSupportKHR;
#ifdef USE_VK_VALIDATION
static PFN_vkCreateDebugReportCallbackEXT qvkCreateDebugReportCallbackEXT;
static PFN_vkDestroyDebugReportCallbackEXT qvkDestroyDebugReportCallbackEXT;
#endif
static PFN_vkAllocateCommandBuffers qvkAllocateCommandBuffers;
static PFN_vkAllocateDescriptorSets qvkAllocateDescriptorSets;
static PFN_vkAllocateMemory qvkAllocateMemory;
static PFN_vkBeginCommandBuffer qvkBeginCommandBuffer;
static PFN_vkBindBufferMemory qvkBindBufferMemory;
static PFN_vkBindImageMemory qvkBindImageMemory;
static PFN_vkCmdBeginRenderPass qvkCmdBeginRenderPass;
static PFN_vkCmdBindDescriptorSets qvkCmdBindDescriptorSets;
static PFN_vkCmdBindIndexBuffer qvkCmdBindIndexBuffer;
static PFN_vkCmdBindPipeline qvkCmdBindPipeline;
static PFN_vkCmdBindVertexBuffers qvkCmdBindVertexBuffers;
static PFN_vkCmdBlitImage qvkCmdBlitImage;
static PFN_vkCmdClearAttachments qvkCmdClearAttachments;
static PFN_vkCmdCopyBuffer qvkCmdCopyBuffer;
static PFN_vkCmdCopyBufferToImage qvkCmdCopyBufferToImage;
static PFN_vkCmdCopyImage qvkCmdCopyImage;
static PFN_vkCmdDraw qvkCmdDraw;
static PFN_vkCmdDrawIndexed qvkCmdDrawIndexed;
static PFN_vkCmdEndRenderPass qvkCmdEndRenderPass;
static PFN_vkCmdNextSubpass qvkCmdNextSubpass;
static PFN_vkCmdPipelineBarrier qvkCmdPipelineBarrier;
static PFN_vkCmdPushConstants qvkCmdPushConstants;
static PFN_vkCmdSetDepthBias qvkCmdSetDepthBias;
static PFN_vkCmdSetScissor qvkCmdSetScissor;
static PFN_vkCmdSetViewport qvkCmdSetViewport;
static PFN_vkCreateBuffer qvkCreateBuffer;
static PFN_vkCreateCommandPool qvkCreateCommandPool;
static PFN_vkCreateDescriptorPool qvkCreateDescriptorPool;
static PFN_vkCreateDescriptorSetLayout qvkCreateDescriptorSetLayout;
static PFN_vkCreateFence qvkCreateFence;
static PFN_vkCreateFramebuffer qvkCreateFramebuffer;
static PFN_vkCreateGraphicsPipelines qvkCreateGraphicsPipelines;
static PFN_vkCreateImage qvkCreateImage;
static PFN_vkCreateImageView qvkCreateImageView;
static PFN_vkCreatePipelineLayout qvkCreatePipelineLayout;
static PFN_vkCreatePipelineCache qvkCreatePipelineCache;
static PFN_vkCreateRenderPass qvkCreateRenderPass;
static PFN_vkCreateSampler qvkCreateSampler;
static PFN_vkCreateSemaphore qvkCreateSemaphore;
static PFN_vkCreateShaderModule qvkCreateShaderModule;
static PFN_vkDestroyBuffer qvkDestroyBuffer;
static PFN_vkDestroyCommandPool qvkDestroyCommandPool;
static PFN_vkDestroyDescriptorPool qvkDestroyDescriptorPool;
static PFN_vkDestroyDescriptorSetLayout qvkDestroyDescriptorSetLayout;
static PFN_vkDestroyDevice qvkDestroyDevice;
static PFN_vkDestroyFence qvkDestroyFence;
static PFN_vkDestroyFramebuffer qvkDestroyFramebuffer;
static PFN_vkDestroyImage qvkDestroyImage;
static PFN_vkDestroyImageView qvkDestroyImageView;
static PFN_vkDestroyPipeline qvkDestroyPipeline;
static PFN_vkDestroyPipelineCache qvkDestroyPipelineCache;
static PFN_vkDestroyPipelineLayout qvkDestroyPipelineLayout;
static PFN_vkDestroyRenderPass qvkDestroyRenderPass;
static PFN_vkDestroySampler qvkDestroySampler;
static PFN_vkDestroySemaphore qvkDestroySemaphore;
static PFN_vkDestroyShaderModule qvkDestroyShaderModule;
static PFN_vkDeviceWaitIdle qvkDeviceWaitIdle;
static PFN_vkEndCommandBuffer qvkEndCommandBuffer;
static PFN_vkFlushMappedMemoryRanges qvkFlushMappedMemoryRanges;
static PFN_vkFreeCommandBuffers qvkFreeCommandBuffers;
static PFN_vkFreeDescriptorSets qvkFreeDescriptorSets;
static PFN_vkFreeMemory qvkFreeMemory;
static PFN_vkGetBufferMemoryRequirements qvkGetBufferMemoryRequirements;
static PFN_vkGetDeviceQueue qvkGetDeviceQueue;
static PFN_vkGetImageMemoryRequirements qvkGetImageMemoryRequirements;
static PFN_vkGetImageSubresourceLayout qvkGetImageSubresourceLayout;
static PFN_vkInvalidateMappedMemoryRanges qvkInvalidateMappedMemoryRanges;
static PFN_vkMapMemory qvkMapMemory;
static PFN_vkQueueSubmit qvkQueueSubmit;
static PFN_vkQueueWaitIdle qvkQueueWaitIdle;
static PFN_vkResetCommandBuffer qvkResetCommandBuffer;
static PFN_vkResetDescriptorPool qvkResetDescriptorPool;
static PFN_vkResetFences qvkResetFences;
static PFN_vkUnmapMemory qvkUnmapMemory;
static PFN_vkUpdateDescriptorSets qvkUpdateDescriptorSets;
static PFN_vkWaitForFences qvkWaitForFences;
static PFN_vkAcquireNextImageKHR qvkAcquireNextImageKHR;
static PFN_vkCreateSwapchainKHR qvkCreateSwapchainKHR;
static PFN_vkDestroySwapchainKHR qvkDestroySwapchainKHR;
static PFN_vkGetSwapchainImagesKHR qvkGetSwapchainImagesKHR;
static PFN_vkQueuePresentKHR qvkQueuePresentKHR;

static PFN_vkGetBufferMemoryRequirements2KHR qvkGetBufferMemoryRequirements2KHR;
static PFN_vkGetImageMemoryRequirements2KHR qvkGetImageMemoryRequirements2KHR;

static PFN_vkDebugMarkerSetObjectNameEXT qvkDebugMarkerSetObjectNameEXT;

////////////////////////////////////////////////////////////////////////////

// forward declaration
VkPipeline create_pipeline(const Vk_Pipeline_Def *def, renderPass_t renderPassIndex, uint32_t def_index);

static uint32_t find_memory_type(uint32_t memory_type_bits, VkMemoryPropertyFlags properties) {
	VkPhysicalDeviceMemoryProperties memory_properties;
	uint32_t i;

	qvkGetPhysicalDeviceMemoryProperties(vk.physical_device, &memory_properties);

	for (i = 0; i < memory_properties.memoryTypeCount; i++) {
		if ((memory_type_bits & (1 << i)) != 0 &&
			(memory_properties.memoryTypes[i].propertyFlags & properties) == properties) {
			return i;
		}
	}
	ri.Error(ERR_FATAL, "Vulkan: failed to find matching memory type with requested properties");
	return ~0U;
}

static uint32_t find_memory_type2(uint32_t memory_type_bits, VkMemoryPropertyFlags properties,
								  VkMemoryPropertyFlags *outprops) {
	VkPhysicalDeviceMemoryProperties memory_properties;
	uint32_t i;

	qvkGetPhysicalDeviceMemoryProperties(vk.physical_device, &memory_properties);

	for (i = 0; i < memory_properties.memoryTypeCount; i++) {
		if ((memory_type_bits & (1 << i)) != 0 &&
			(memory_properties.memoryTypes[i].propertyFlags & properties) == properties) {
			if (outprops) {
				*outprops = memory_properties.memoryTypes[i].propertyFlags;
			}
			return i;
		}
	}

	return ~0U;
}

static const char *pmode_to_str(VkPresentModeKHR mode) {
	static char buf[32];

	switch (mode) {
	case VK_PRESENT_MODE_IMMEDIATE_KHR:
		return "IMMEDIATE";
	case VK_PRESENT_MODE_MAILBOX_KHR:
		return "MAILBOX";
	case VK_PRESENT_MODE_FIFO_KHR:
		return "FIFO";
	case VK_PRESENT_MODE_FIFO_RELAXED_KHR:
		return "FIFO_RELAXED";
	case VK_PRESENT_MODE_FIFO_LATEST_READY_EXT:
		return "FIFO_LATEST_READY";
	default:
		sprintf(buf, "mode#%x", mode);
		return buf;
	};
}

#define CASE_STR(x)                                                                                                    \
	case (x):                                                                                                          \
		return #x

const char *vk_format_string(VkFormat format) {
	static char buf[16];

	switch (format) {
		// color formats
		CASE_STR(VK_FORMAT_R5G5B5A1_UNORM_PACK16);
		CASE_STR(VK_FORMAT_B5G5R5A1_UNORM_PACK16);
		CASE_STR(VK_FORMAT_R5G6B5_UNORM_PACK16);
		CASE_STR(VK_FORMAT_B5G6R5_UNORM_PACK16);
		CASE_STR(VK_FORMAT_B8G8R8A8_SRGB);
		CASE_STR(VK_FORMAT_R8G8B8A8_SRGB);
		CASE_STR(VK_FORMAT_B8G8R8A8_SNORM);
		CASE_STR(VK_FORMAT_R8G8B8A8_SNORM);
		CASE_STR(VK_FORMAT_B8G8R8A8_UNORM);
		CASE_STR(VK_FORMAT_R8G8B8A8_UNORM);
		CASE_STR(VK_FORMAT_B4G4R4A4_UNORM_PACK16);
		CASE_STR(VK_FORMAT_R4G4B4A4_UNORM_PACK16);
		CASE_STR(VK_FORMAT_R16G16B16A16_UNORM);
		CASE_STR(VK_FORMAT_R16G16B16A16_SFLOAT);
		CASE_STR(VK_FORMAT_A2B10G10R10_UNORM_PACK32);
		CASE_STR(VK_FORMAT_A2R10G10B10_UNORM_PACK32);
		CASE_STR(VK_FORMAT_B10G11R11_UFLOAT_PACK32);
		// compressed formats
		CASE_STR(VK_FORMAT_BC1_RGB_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC1_RGB_SRGB_BLOCK);
		CASE_STR(VK_FORMAT_BC1_RGBA_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC1_RGBA_SRGB_BLOCK);
		CASE_STR(VK_FORMAT_BC2_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC2_SRGB_BLOCK);
		CASE_STR(VK_FORMAT_BC3_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC3_SRGB_BLOCK);
		CASE_STR(VK_FORMAT_BC4_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC4_SNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC5_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC5_SNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC6H_UFLOAT_BLOCK);
		CASE_STR(VK_FORMAT_BC6H_SFLOAT_BLOCK);
		CASE_STR(VK_FORMAT_BC7_UNORM_BLOCK);
		CASE_STR(VK_FORMAT_BC7_SRGB_BLOCK);
		// depth formats
		CASE_STR(VK_FORMAT_D16_UNORM);
		CASE_STR(VK_FORMAT_D16_UNORM_S8_UINT);
		CASE_STR(VK_FORMAT_X8_D24_UNORM_PACK32);
		CASE_STR(VK_FORMAT_D24_UNORM_S8_UINT);
		CASE_STR(VK_FORMAT_D32_SFLOAT);
		CASE_STR(VK_FORMAT_D32_SFLOAT_S8_UINT);
	default:
		Com_sprintf(buf, sizeof(buf), "#%i", format);
		return buf;
	}
}

static const char *vk_result_string(VkResult code) {
	static char buffer[32];

	switch (code) {
		CASE_STR(VK_SUCCESS);
		CASE_STR(VK_NOT_READY);
		CASE_STR(VK_TIMEOUT);
		CASE_STR(VK_EVENT_SET);
		CASE_STR(VK_EVENT_RESET);
		CASE_STR(VK_INCOMPLETE);
		CASE_STR(VK_ERROR_OUT_OF_HOST_MEMORY);
		CASE_STR(VK_ERROR_OUT_OF_DEVICE_MEMORY);
		CASE_STR(VK_ERROR_INITIALIZATION_FAILED);
		CASE_STR(VK_ERROR_DEVICE_LOST);
		CASE_STR(VK_ERROR_MEMORY_MAP_FAILED);
		CASE_STR(VK_ERROR_LAYER_NOT_PRESENT);
		CASE_STR(VK_ERROR_EXTENSION_NOT_PRESENT);
		CASE_STR(VK_ERROR_FEATURE_NOT_PRESENT);
		CASE_STR(VK_ERROR_INCOMPATIBLE_DRIVER);
		CASE_STR(VK_ERROR_TOO_MANY_OBJECTS);
		CASE_STR(VK_ERROR_FORMAT_NOT_SUPPORTED);
		CASE_STR(VK_ERROR_FRAGMENTED_POOL);
		CASE_STR(VK_ERROR_UNKNOWN);
		CASE_STR(VK_ERROR_OUT_OF_POOL_MEMORY);
		CASE_STR(VK_ERROR_INVALID_EXTERNAL_HANDLE);
		CASE_STR(VK_ERROR_FRAGMENTATION);
		CASE_STR(VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS);
		CASE_STR(VK_ERROR_SURFACE_LOST_KHR);
		CASE_STR(VK_ERROR_NATIVE_WINDOW_IN_USE_KHR);
		CASE_STR(VK_SUBOPTIMAL_KHR);
		CASE_STR(VK_ERROR_OUT_OF_DATE_KHR);
		CASE_STR(VK_ERROR_INCOMPATIBLE_DISPLAY_KHR);
		CASE_STR(VK_ERROR_VALIDATION_FAILED_EXT);
		CASE_STR(VK_ERROR_INVALID_SHADER_NV);
		CASE_STR(VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT);
		CASE_STR(VK_ERROR_NOT_PERMITTED_EXT);
		CASE_STR(VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT);
		CASE_STR(VK_THREAD_IDLE_KHR);
		CASE_STR(VK_THREAD_DONE_KHR);
		CASE_STR(VK_OPERATION_DEFERRED_KHR);
		CASE_STR(VK_OPERATION_NOT_DEFERRED_KHR);
		CASE_STR(VK_PIPELINE_COMPILE_REQUIRED_EXT);
	default:
		sprintf(buffer, "code %i", code);
		return buffer;
	}
}
#undef CASE_STR

#define VK_CHECK(function_call)                                                                                        \
	{                                                                                                                  \
		VkResult res = function_call;                                                                                  \
		if (res < 0) {                                                                                                 \
			ri.Error(ERR_FATAL, "Vulkan: %s returned %s", #function_call, vk_result_string(res));                      \
		}                                                                                                              \
	}

/*
static VkFlags get_composite_alpha( VkCompositeAlphaFlagsKHR flags )
{
	const VkCompositeAlphaFlagBitsKHR compositeFlags[] = {
		VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
		VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
		VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
	};
	int i;

	for ( i = 1; i < ARRAY_LEN( compositeFlags ); i++ ) {
		if ( flags & compositeFlags[i] ) {
			return compositeFlags[i];
		}
	}

	return compositeFlags[0];
}
*/

static VkCommandBuffer begin_command_buffer(void) {
	VkCommandBufferBeginInfo begin_info;
	VkCommandBufferAllocateInfo alloc_info;
	VkCommandBuffer command_buffer;

	alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.commandPool = vk.command_pool;
	alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	alloc_info.commandBufferCount = 1;
	VK_CHECK(qvkAllocateCommandBuffers(vk.device, &alloc_info, &command_buffer));

	begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	begin_info.pNext = NULL;
	begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	begin_info.pInheritanceInfo = NULL;

	VK_CHECK(qvkBeginCommandBuffer(command_buffer, &begin_info));

	return command_buffer;
}

static void end_command_buffer(VkCommandBuffer command_buffer, const char *location) {
#ifdef USE_UPLOAD_QUEUE
	const VkPipelineStageFlags wait_dst_stage_mask = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
	VkSemaphore waits;
#endif
	VkSubmitInfo submit_info;
	VkCommandBuffer cmdbuf[1];

	cmdbuf[0] = command_buffer;

	VK_CHECK(qvkEndCommandBuffer(command_buffer));

	submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submit_info.pNext = NULL;
#ifdef USE_UPLOAD_QUEUE
	if (vk.rendering_finished != VK_NULL_HANDLE) {
		waits = vk.rendering_finished;
		vk.rendering_finished = VK_NULL_HANDLE;
		submit_info.waitSemaphoreCount = 1;
		submit_info.pWaitSemaphores = &waits;
		submit_info.pWaitDstStageMask = &wait_dst_stage_mask;
	} else
#endif
	{
		submit_info.waitSemaphoreCount = 0;
		submit_info.pWaitSemaphores = NULL;
		submit_info.pWaitDstStageMask = NULL;
	}

	submit_info.commandBufferCount = 1;
	submit_info.pCommandBuffers = cmdbuf;
	submit_info.signalSemaphoreCount = 0;
	submit_info.pSignalSemaphores = NULL;

	VK_CHECK(qvkQueueSubmit(vk.queue, 1, &submit_info, VK_NULL_HANDLE));

	vk_queue_wait_idle();

	qvkFreeCommandBuffers(vk.device, vk.command_pool, 1, cmdbuf);
}

static void record_image_layout_transition(VkCommandBuffer command_buffer, VkImage image,
										   VkImageAspectFlags image_aspect_flags, VkImageLayout old_layout,
										   VkImageLayout new_layout, uint32_t src_stage_override,
										   uint32_t dst_stage_override) {
	VkImageMemoryBarrier barrier;
	uint32_t src_stage, dst_stage;

	switch (old_layout) {
	case VK_IMAGE_LAYOUT_UNDEFINED:
		if (src_stage_override != 0)
			src_stage = src_stage_override;
		else
			src_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		barrier.srcAccessMask = VK_ACCESS_NONE;
		break;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
		src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		break;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
		src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
		break;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
		src_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
		break;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
		src_stage = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		barrier.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		break;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
		src_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
		break;
	case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
		src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.srcAccessMask = VK_ACCESS_NONE;
		break;
	default:
		ri.Error(ERR_DROP, "unsupported old layout %i", old_layout);
		src_stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		barrier.srcAccessMask = VK_ACCESS_NONE;
		break;
	}

	switch (new_layout) {
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		break;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		barrier.dstAccessMask =
			VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		break;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		break;
	case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
		dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.dstAccessMask = VK_ACCESS_NONE;
		break;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
		break;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		break;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
		dst_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
		break;
	default:
		ri.Error(ERR_DROP, "unsupported new layout %i", new_layout);
		dst_stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		barrier.dstAccessMask = VK_ACCESS_NONE;
		break;
	}

	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.pNext = NULL;
	// barrier.srcAccessMask = src_access_flags;
	// barrier.dstAccessMask = dst_access_flags;
	barrier.oldLayout = old_layout;
	barrier.newLayout = new_layout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = image;
	barrier.subresourceRange.aspectMask = image_aspect_flags;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;

	qvkCmdPipelineBarrier(command_buffer, src_stage, dst_stage, 0, 0, NULL, 0, NULL, 1, &barrier);
}

// debug markers
#define SET_OBJECT_NAME(obj, objName, objType) vk_set_object_name((uint64_t)(obj), (objName), (objType))

static void vk_set_object_name(uint64_t obj, const char *objName, VkDebugReportObjectTypeEXT objType) {
	if (qvkDebugMarkerSetObjectNameEXT && obj) {
		VkDebugMarkerObjectNameInfoEXT info;
		info.sType = VK_STRUCTURE_TYPE_DEBUG_MARKER_OBJECT_NAME_INFO_EXT;
		info.pNext = NULL;
		info.objectType = objType;
		info.object = obj;
		info.pObjectName = objName;
		qvkDebugMarkerSetObjectNameEXT(vk.device, &info);
	}
}

static void vk_create_swapchain(VkPhysicalDevice physical_device, VkDevice device, VkSurfaceKHR surface,
								VkSurfaceFormatKHR surface_format, VkSwapchainKHR *swapchain, qboolean verbose) {
	VkImageViewCreateInfo view;
	VkSurfaceCapabilitiesKHR surface_caps;
	VkExtent2D image_extent;
	uint32_t present_mode_count, i;
	VkPresentModeKHR present_mode;
	VkPresentModeKHR *present_modes;
	uint32_t image_count;
	VkSwapchainCreateInfoKHR desc;
	qboolean mailbox_supported = qfalse;
	qboolean immediate_supported = qfalse;
	qboolean fifo_relaxed_supported = qfalse;
	int v;

	VK_CHECK(qvkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &surface_caps));

	image_extent = surface_caps.currentExtent;
	if (image_extent.width == 0xffffffff && image_extent.height == 0xffffffff) {
		image_extent.width =
			MIN(surface_caps.maxImageExtent.width, MAX(surface_caps.minImageExtent.width, (uint32_t)glConfig.vidWidth));
		image_extent.height = MIN(surface_caps.maxImageExtent.height,
								  MAX(surface_caps.minImageExtent.height, (uint32_t)glConfig.vidHeight));
	}

	vk.clearAttachment = qtrue;

	if (!vk.fboActive) {
		// VK_IMAGE_USAGE_TRANSFER_DST_BIT is required by image clear operations.
		if ((surface_caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0) {
			vk.clearAttachment = qfalse;
			ri.Printf(PRINT_WARNING,
					  "VK_IMAGE_USAGE_TRANSFER_DST_BIT is not supported by the swapchain, \\r_clear might not work\n");
		}
		// VK_IMAGE_USAGE_TRANSFER_SRC_BIT is required in order to take screenshots.
		if ((surface_caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) == 0) {
			ri.Error(ERR_FATAL, "create_swapchain: VK_IMAGE_USAGE_TRANSFER_SRC_BIT is not supported by the swapchain");
		}
	}

	// determine present mode and swapchain image count
	VK_CHECK(qvkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, NULL));

	present_modes = (VkPresentModeKHR *)ri.Malloc(present_mode_count * sizeof(VkPresentModeKHR));
	VK_CHECK(qvkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, present_modes));

	if (verbose) {
		ri.Printf(PRINT_ALL, "...presentation modes:");
	}
	for (i = 0; i < present_mode_count; i++) {
		if (verbose) {
			ri.Printf(PRINT_ALL, " %s", pmode_to_str(present_modes[i]));
		}
		if (present_modes[i] == VK_PRESENT_MODE_MAILBOX_KHR)
			mailbox_supported = qtrue;
		else if (present_modes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR)
			immediate_supported = qtrue;
		else if (present_modes[i] == VK_PRESENT_MODE_FIFO_RELAXED_KHR)
			fifo_relaxed_supported = qtrue;
	}
	if (verbose) {
		ri.Printf(PRINT_ALL, "\n");
	}

	ri.Free(present_modes);

	if ((v = ri.Cvar_VariableIntegerValue("r_swapInterval")) != 0) {
		if (v == 2 && mailbox_supported)
			present_mode = VK_PRESENT_MODE_MAILBOX_KHR;
		else if (fifo_relaxed_supported)
			present_mode = VK_PRESENT_MODE_FIFO_RELAXED_KHR;
		else
			present_mode = VK_PRESENT_MODE_FIFO_KHR;
		image_count = MAX(MIN_SWAPCHAIN_IMAGES_FIFO, surface_caps.minImageCount);
	} else {
		if (immediate_supported) {
			present_mode = VK_PRESENT_MODE_IMMEDIATE_KHR;
			image_count = MAX(MIN_SWAPCHAIN_IMAGES_IMM, surface_caps.minImageCount);
		} else if (mailbox_supported) {
			present_mode = VK_PRESENT_MODE_MAILBOX_KHR;
			image_count = MAX(MIN_SWAPCHAIN_IMAGES_MAILBOX, surface_caps.minImageCount);
		} else if (fifo_relaxed_supported) {
			present_mode = VK_PRESENT_MODE_FIFO_RELAXED_KHR;
			image_count = MAX(MIN_SWAPCHAIN_IMAGES_FIFO, surface_caps.minImageCount);
		} else {
			present_mode = VK_PRESENT_MODE_FIFO_KHR;
			image_count = MAX(MIN_SWAPCHAIN_IMAGES_FIFO, surface_caps.minImageCount);
		}
	}

	if (image_count < 2) {
		image_count = 2;
	}

	if (surface_caps.maxImageCount == 0 && present_mode == VK_PRESENT_MODE_FIFO_KHR) {
		image_count = MAX(MIN_SWAPCHAIN_IMAGES_FIFO_0, surface_caps.minImageCount);
	} else if (surface_caps.maxImageCount > 0) {
		image_count = MIN(MIN(image_count, surface_caps.maxImageCount), MAX_SWAPCHAIN_IMAGES);
	}

	if (verbose) {
		ri.Printf(PRINT_ALL, "...selected presentation mode: %s, image count: %i\n", pmode_to_str(present_mode),
				  image_count);
	}

	// create swap chain
	desc.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.surface = surface;
	desc.minImageCount = image_count;
	desc.imageFormat = surface_format.format;
	desc.imageColorSpace = surface_format.colorSpace;
	desc.imageExtent = image_extent;
	desc.imageArrayLayers = 1;
	desc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	if (!vk.fboActive) {
		desc.imageUsage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	}
	desc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	desc.queueFamilyIndexCount = 0;
	desc.pQueueFamilyIndices = NULL;
	desc.preTransform = surface_caps.currentTransform;
	// desc.compositeAlpha = get_composite_alpha( surface_caps.supportedCompositeAlpha );
	desc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	desc.presentMode = present_mode;
	desc.clipped = VK_TRUE;
	desc.oldSwapchain = VK_NULL_HANDLE;

	VK_CHECK(qvkCreateSwapchainKHR(device, &desc, NULL, swapchain));

	VK_CHECK(qvkGetSwapchainImagesKHR(vk.device, vk.swapchain, &vk.swapchain_image_count, NULL));
	vk.swapchain_image_count = MIN(vk.swapchain_image_count, MAX_SWAPCHAIN_IMAGES);
	VK_CHECK(qvkGetSwapchainImagesKHR(vk.device, vk.swapchain, &vk.swapchain_image_count, vk.swapchain_images));

	for (i = 0; i < vk.swapchain_image_count; i++) {
		view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		view.pNext = NULL;
		view.flags = 0;
		view.image = vk.swapchain_images[i];
		view.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view.format = vk.present_format.format;
		view.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		view.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		view.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		view.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		view.subresourceRange.baseMipLevel = 0;
		view.subresourceRange.levelCount = 1;
		view.subresourceRange.baseArrayLayer = 0;
		view.subresourceRange.layerCount = 1;

		VK_CHECK(qvkCreateImageView(vk.device, &view, NULL, &vk.swapchain_image_views[i]));

		SET_OBJECT_NAME(vk.swapchain_images[i], va("swapchain image %i", i), VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_EXT);
		SET_OBJECT_NAME(vk.swapchain_image_views[i], va("swapchain image %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);
	}

	for (i = 0; i < vk.swapchain_image_count; i++) {
		VkSemaphoreCreateInfo s;
		s.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		s.pNext = NULL;
		s.flags = 0;
		VK_CHECK(qvkCreateSemaphore(vk.device, &s, NULL, &vk.swapchain_rendering_finished[i]));
		SET_OBJECT_NAME(vk.swapchain_rendering_finished[i], va("swapchain_rendering_finished semaphore %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_SEMAPHORE_EXT);
	}

#if 0
	if (vk.initSwapchainLayout != VK_IMAGE_LAYOUT_UNDEFINED) {
		VkCommandBuffer command_buffer = begin_command_buffer();

		for (i = 0; i < vk.swapchain_image_count; i++) {
			record_image_layout_transition(command_buffer, vk.swapchain_images[i],
				VK_IMAGE_ASPECT_COLOR_BIT,
				VK_IMAGE_LAYOUT_UNDEFINED, vk.initSwapchainLayout, 0, 0);
		}

		end_command_buffer(command_buffer, __func__);
	}
#endif

	for (i = 0; i < vk.swapchain_image_count; i++) {
		if (vk.initSwapchainLayout != VK_IMAGE_LAYOUT_UNDEFINED) {
			// The Vulkan spec states : Use of a presentable image must occur only after the image is returned by
			// vkAcquireNextImageKHR, and before it is released by vkQueuePresentKHR. This includes transitioning the
			// image layout and rendering commands(https
			// ://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainKHR.html#_description)
			vk.swapchain_images_inited[i] = qfalse;
		} else {
			vk.swapchain_images_inited[i] = qtrue; // assume undefined layout
		}
	}
}

static void vk_create_render_passes(void) {
	VkAttachmentDescription attachments[3]; // color | depth | msaa color
	VkAttachmentReference colorResolveRef;
	VkAttachmentReference colorRef0;
	VkAttachmentReference depthRef0;
	VkSubpassDescription subpass;
	VkSubpassDependency deps[3];
	VkRenderPassCreateInfo desc;
	VkFormat depth_format;
	VkDevice device;
	uint32_t i;

	depth_format = vk.depth_format;
	device = vk.device;

	if (r_fbo->integer == 0) {
		// presentation
		attachments[0].flags = 0;
		attachments[0].format = vk.present_format.format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
#ifdef USE_BUFFER_CLEAR
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
#else
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // Assuming this will be completely overwritten
#endif
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // needed for presentation
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = vk.initSwapchainLayout;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	} else {
		// resolve/color buffer
		attachments[0].flags = 0;
		attachments[0].format = vk.color_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;

#ifdef USE_BUFFER_CLEAR
		if (vk.msaaActive)
			attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // Assuming this will be completely overwritten
		else
			attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
#else
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // Assuming this will be completely overwritten
#endif

		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // needed for next render pass
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	}

	// depth buffer
	attachments[1].flags = 0;
	attachments[1].format = depth_format;
	attachments[1].samples = vkSamples;
	attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; // Need empty depth buffer before use
	attachments[1].stencilLoadOp = glConfig.stencilBits ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	if (r_bloom->integer || vk.fboActive) {
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // keep it for post-bloom / load passes
		attachments[1].stencilStoreOp =
			glConfig.stencilBits ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
	} else {
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	}
	attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	colorRef0.attachment = 0;
	colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	depthRef0.attachment = 1;
	depthRef0.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	Com_Memset(&subpass, 0, sizeof(subpass));
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorRef0;
	subpass.pDepthStencilAttachment = &depthRef0;

	Com_Memset(&desc, 0, sizeof(desc));
	desc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.pAttachments = attachments;
	desc.pSubpasses = &subpass;

	desc.subpassCount = 1;
	desc.attachmentCount = 2;

	if (vk.msaaActive) {
		attachments[2].flags = 0;
		attachments[2].format = vk.color_format;
		attachments[2].samples = vkSamples;
#ifdef USE_BUFFER_CLEAR
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
#else
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
#endif
		if (r_bloom->integer || vk.fboActive) {
			attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // keep it for post-bloom / load passes
		} else {
			attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // Intermediate storage (not written)
		}
		attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[2].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		desc.attachmentCount = 3;

		colorRef0.attachment = 2; // msaa image attachment
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		colorResolveRef.attachment = 0; // resolve image attachment
		colorResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		subpass.pResolveAttachments = &colorResolveRef;
	}

	// subpass dependencies

	Com_Memset(&deps, 0, sizeof(deps));

	deps[2].srcSubpass = VK_SUBPASS_EXTERNAL;
	deps[2].dstSubpass = 0;
	deps[2].srcStageMask =
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; // What pipeline stage is waiting on the dependency
	deps[2].dstStageMask =
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;			  // What pipeline stage is waiting on the dependency
	deps[2].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;  // What access scopes are influence the dependency
	deps[2].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; // What access scopes are waiting on the dependency
	deps[2].dependencyFlags = 0;

	if (r_fbo->integer == 0) {
		desc.dependencyCount = 1;
		desc.pDependencies = &deps[2];

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.main));
		SET_OBJECT_NAME(vk.render_pass.main, "render pass - main", VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		return;
	}

	desc.dependencyCount = 2;
	desc.pDependencies = &deps[0];

	deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
	deps[0].dstSubpass = 0;
	deps[0].srcStageMask =
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; // What pipeline stage must have completed for the dependency
	deps[0].dstStageMask =
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; // What pipeline stage is waiting on the dependency
	deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT; // What access scopes are influence the dependency
	deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
							VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; // What access scopes are waiting on the dependency
	deps[0].dependencyFlags =
		VK_DEPENDENCY_BY_REGION_BIT; // Only need the current fragment (or tile) synchronized, not the whole framebuffer

	deps[1].srcSubpass = 0;
	deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; // Fragment data has been written
	deps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;		  // Don't start shading until data is available
	deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;		  // Waiting for color data to be written
	deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT; // Don't read things from the shader before ready
	deps[1].dependencyFlags =
		VK_DEPENDENCY_BY_REGION_BIT; // Only need the current fragment (or tile) synchronized, not the whole framebuffer

	VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.main));
	SET_OBJECT_NAME(vk.render_pass.main, "render pass - main", VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

	if (r_bloom->integer) {

		// post-bloom pass
		// color buffer
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // load from previous pass
															// depth buffer
		attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		if (vk.msaaActive) {
			// msaa render target
			attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
			attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		}
		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.post_bloom));
		SET_OBJECT_NAME(vk.render_pass.post_bloom, "render pass - post_bloom",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// bloom extraction, using resolved/main fbo as a source
		desc.attachmentCount = 1;

		colorRef0.attachment = 0;
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		Com_Memset(&subpass, 0, sizeof(subpass));
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef0;

		attachments[0].flags = 0;
		attachments[0].format = vk.bloom_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // Assuming this will be completely overwritten
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;	 // needed for next render pass
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.bloom_extract));
		SET_OBJECT_NAME(vk.render_pass.bloom_extract, "render pass - bloom_extract",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		for (i = 0; i < ARRAY_LEN(vk.render_pass.blur); i++) {
			VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.blur[i]));
			SET_OBJECT_NAME(vk.render_pass.blur[i], va("render pass - blur %i", i),
							VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);
		}
	}

	// capture render pass
	if (vk.capture.image) {
		Com_Memset(&subpass, 0, sizeof(subpass));

		attachments[0].flags = 0;
		attachments[0].format = vk.capture_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // this will be completely overwritten
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;	 // needed for next render pass
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;

		colorRef0.attachment = 0;
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef0;

		desc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.pAttachments = attachments;
		desc.attachmentCount = 1;
		desc.pSubpasses = &subpass;
		desc.subpassCount = 1;

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.capture));
		SET_OBJECT_NAME(vk.render_pass.capture, "render pass - capture", VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);
	}

	colorRef0.attachment = 0;
	colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	desc.attachmentCount = 1;

	Com_Memset(&subpass, 0, sizeof(subpass));
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorRef0;

	// gamma post-processing
	attachments[0].flags = 0;
	attachments[0].format = vk.present_format.format;
	attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
	attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // needed for presentation
	attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachments[0].initialLayout = vk.initSwapchainLayout;
	attachments[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	desc.dependencyCount = 1;
	desc.pDependencies = &deps[2];

	VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.gamma));
	SET_OBJECT_NAME(vk.render_pass.gamma, "render pass - gamma", VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

	// screenmap
	desc.dependencyCount = 2;
	desc.pDependencies = &deps[0];

	// screenmap resolve/color buffer
	attachments[0].flags = 0;
	attachments[0].format = vk.color_format;
	attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
#ifdef USE_BUFFER_CLEAR
	if (vk.screenMapSamples > VK_SAMPLE_COUNT_1_BIT)
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	else
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
#else
	attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // Assuming this will be completely overwritten
#endif
	attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // needed for next render pass
	attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	// screenmap depth buffer
	attachments[1].flags = 0;
	attachments[1].format = depth_format;
	attachments[1].samples = vk.screenMapSamples;
	attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; // Need empty depth buffer before use
	attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	colorRef0.attachment = 0;
	colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	depthRef0.attachment = 1;
	depthRef0.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	Com_Memset(&subpass, 0, sizeof(subpass));
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorRef0;
	subpass.pDepthStencilAttachment = &depthRef0;

	Com_Memset(&desc, 0, sizeof(desc));
	desc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.pAttachments = attachments;
	desc.pSubpasses = &subpass;
	desc.subpassCount = 1;
	desc.attachmentCount = 2;
	desc.dependencyCount = 2;
	desc.pDependencies = deps;

	if (vk.screenMapSamples > VK_SAMPLE_COUNT_1_BIT) {

		attachments[2].flags = 0;
		attachments[2].format = vk.color_format;
		attachments[2].samples = vk.screenMapSamples;
#ifdef USE_BUFFER_CLEAR
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
#else
		attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
#endif
		attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[2].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		desc.attachmentCount = 3;

		colorRef0.attachment = 2; // screenmap msaa image attachment
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		colorResolveRef.attachment = 0; // screenmap resolve image attachment
		colorResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		subpass.pResolveAttachments = &colorResolveRef;
	}

	VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.screenmap));

	SET_OBJECT_NAME(vk.render_pass.screenmap, "render pass - screenmap", VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

	if (vk.fboActive) {
		// main_load: compatible with vk.render_pass.main, loads existing color and depth from prepass
		attachments[0].flags = 0;
		attachments[0].format = vk.color_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		attachments[1].flags = 0;
		attachments[1].format = depth_format;
		attachments[1].samples = vkSamples;
		attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[1].stencilLoadOp =
			glConfig.stencilBits ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[1].stencilStoreOp =
			glConfig.stencilBits ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
		attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		colorRef0.attachment = 0;
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		depthRef0.attachment = 1;
		depthRef0.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		Com_Memset(&subpass, 0, sizeof(subpass));
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef0;
		subpass.pDepthStencilAttachment = &depthRef0;

		Com_Memset(&desc, 0, sizeof(desc));
		desc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		desc.pAttachments = attachments;
		desc.subpassCount = 1;
		desc.pSubpasses = &subpass;
		desc.attachmentCount = 2;
		desc.dependencyCount = 2;
		desc.pDependencies = &deps[0];

		if (vk.msaaActive) {
			attachments[2].flags = 0;
			attachments[2].format = vk.color_format;
			attachments[2].samples = vkSamples;
			attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
			attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
			attachments[2].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			desc.attachmentCount = 3;
			colorRef0.attachment = 2;
			colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			colorResolveRef.attachment = 0;
			colorResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			subpass.pResolveAttachments = &colorResolveRef;
		}

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.main_load));
		SET_OBJECT_NAME(vk.render_pass.main_load, "render pass - main_load",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// depth_prepass: depth-only pass outputting DEPTH_STENCIL_READ_ONLY_OPTIMAL for sampling
		attachments[0].flags = 0;
		attachments[0].format = depth_format;
		attachments[0].samples = vkSamples;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp =
			glConfig.stencilBits ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp =
			glConfig.stencilBits ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

		depthRef0.attachment = 0;
		depthRef0.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		Com_Memset(&subpass, 0, sizeof(subpass));
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.pDepthStencilAttachment = &depthRef0;

		deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
		deps[0].dstSubpass = 0;
		deps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		deps[0].dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		deps[0].dstAccessMask =
			VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		deps[1].srcSubpass = 0;
		deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
		deps[1].srcStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		deps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		deps[1].srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
		deps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		Com_Memset(&desc, 0, sizeof(desc));
		desc.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		desc.attachmentCount = 1;
		desc.pAttachments = attachments;
		desc.subpassCount = 1;
		desc.pSubpasses = &subpass;
		desc.dependencyCount = 2;
		desc.pDependencies = &deps[0];

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.depth_prepass));
		SET_OBJECT_NAME(vk.render_pass.depth_prepass, "render pass - depth_prepass",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// sun_shadow & pshadow depth render pass
		attachments[0].flags = 0;
		attachments[0].format = vk.shadow_depth_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.sun_shadow));
		SET_OBJECT_NAME(vk.render_pass.sun_shadow, "render pass - sun_shadow",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// screen_shadow fullscreen mask & blur pass
		attachments[0].flags = 0;
		attachments[0].format = VK_FORMAT_R8G8B8A8_UNORM;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		colorRef0.attachment = 0;
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		Com_Memset(&subpass, 0, sizeof(subpass));
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef0;

		deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
		deps[0].dstSubpass = 0;
		deps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
		deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		deps[1].srcSubpass = 0;
		deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
		deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		deps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		deps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.screen_shadow));
		SET_OBJECT_NAME(vk.render_pass.screen_shadow, "render pass - screen_shadow",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		if (vk.msaaActive) {
			attachments[0].format = VK_FORMAT_R32_SFLOAT;
			VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.depth_resolve));
			SET_OBJECT_NAME(vk.render_pass.depth_resolve, "render pass - depth_resolve",
							VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);
		}

		// Phase 4: hdr_post (single color attachment in vk.color_format, SHADER_READ_ONLY -> SHADER_READ_ONLY)
		attachments[0].flags = 0;
		attachments[0].format = vk.color_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.hdr_post));
		SET_OBJECT_NAME(vk.render_pass.hdr_post, "render pass - hdr_post",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// Phase 4: exposure clear & blend passes
		attachments[0].format = vk.exposure.format;
		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.exposure_clear));
		SET_OBJECT_NAME(vk.render_pass.exposure_clear, "render pass - exposure_clear",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.exposure_blend));
		SET_OBJECT_NAME(vk.render_pass.exposure_blend, "render pass - exposure_blend",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);

		// Phase 4: post_resume (compatible with main, preserves depth, overwrites color via post_copy)
		attachments[0].flags = 0;
		attachments[0].format = vk.color_format;
		attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
		attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments[0].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		attachments[1].flags = 0;
		attachments[1].format = depth_format;
		attachments[1].samples = vkSamples;
		attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachments[1].stencilLoadOp =
			glConfig.stencilBits ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachments[1].stencilStoreOp =
			glConfig.stencilBits ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		colorRef0.attachment = 0;
		colorRef0.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		depthRef0.attachment = 1;
		depthRef0.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		Com_Memset(&subpass, 0, sizeof(subpass));
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef0;
		subpass.pDepthStencilAttachment = &depthRef0;

		desc.attachmentCount = 2;
		if (vk.msaaActive) {
			attachments[2].flags = 0;
			attachments[2].format = vk.color_format;
			attachments[2].samples = vkSamples;
			attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
			attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
			attachments[2].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			desc.attachmentCount = 3;
			colorRef0.attachment = 2;
			colorResolveRef.attachment = 0;
			colorResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			subpass.pResolveAttachments = &colorResolveRef;
		}
		VK_CHECK(qvkCreateRenderPass(device, &desc, NULL, &vk.render_pass.post_resume));
		SET_OBJECT_NAME(vk.render_pass.post_resume, "render pass - post_resume",
						VK_DEBUG_REPORT_OBJECT_TYPE_RENDER_PASS_EXT);
	}
}

static void allocate_and_bind_image_memory(VkImage image) {
	VkMemoryRequirements memory_requirements;
	VkDeviceSize alignment;
	ImageChunk *chunk;
	int i;

	qvkGetImageMemoryRequirements(vk.device, image, &memory_requirements);

	if (memory_requirements.size > vk.image_chunk_size) {
		ri.Error(ERR_FATAL, "Vulkan: could not allocate memory, image is too large (%ikbytes).",
				 (int)(memory_requirements.size / 1024));
	}

	chunk = NULL;

	// Try to find an existing chunk of sufficient capacity.
	alignment = memory_requirements.alignment;
	for (i = 0; i < vk_world.num_image_chunks; i++) {
		// ensure that memory region has proper alignment
		VkDeviceSize offset = PAD(vk_world.image_chunks[i].used, alignment);

		if (offset + memory_requirements.size <= vk.image_chunk_size) {
			chunk = &vk_world.image_chunks[i];
			chunk->used = offset + memory_requirements.size;
			break;
		}
	}

	// Allocate a new chunk in case we couldn't find suitable existing chunk.
	if (chunk == NULL) {
		VkMemoryAllocateInfo alloc_info;
		VkDeviceMemory memory;

		if (vk_world.num_image_chunks >= MAX_IMAGE_CHUNKS) {
			ri.Error(ERR_FATAL, "Vulkan: image chunk limit has been reached");
		}

		alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		alloc_info.pNext = NULL;
		alloc_info.allocationSize = vk.image_chunk_size;
		alloc_info.memoryTypeIndex =
			find_memory_type(memory_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &memory));

		chunk = &vk_world.image_chunks[vk_world.num_image_chunks];
		chunk->memory = memory;
		chunk->used = memory_requirements.size;

		SET_OBJECT_NAME(memory, va("image memory chunk %i", vk_world.num_image_chunks),
						VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_MEMORY_EXT);

		vk_world.num_image_chunks++;
	}

	VK_CHECK(qvkBindImageMemory(vk.device, image, chunk->memory, chunk->used - memory_requirements.size));
}

static void vk_clean_staging_buffer(void) {
	if (vk.staging_buffer.handle != VK_NULL_HANDLE) {
		qvkDestroyBuffer(vk.device, vk.staging_buffer.handle, NULL);
		vk.staging_buffer.handle = VK_NULL_HANDLE;
	}

	// if ( vk.staging_buffer.ptr != NULL )
	//	qvkUnmapMemory( vk.device, vk.staging_buffer.memory ) {
	//	vk.staging_buffer.ptr = NULL;
	// }

	if (vk.staging_buffer.memory != VK_NULL_HANDLE) {
		qvkFreeMemory(vk.device, vk.staging_buffer.memory, NULL);
		vk.staging_buffer.memory = VK_NULL_HANDLE;
	}

	vk.staging_buffer.ptr = NULL;
	vk.staging_buffer.size = 0;
#ifdef USE_UPLOAD_QUEUE
	vk.staging_buffer.offset = 0;
#endif
}

#ifdef USE_UPLOAD_QUEUE
static qboolean vk_wait_staging_buffer(void) {
	if (vk.aux_fence_wait) {
		VkResult res = qvkWaitForFences(vk.device, 1, &vk.aux_fence, VK_TRUE, VK_FENCE_TIMEOUT_NS);
		if (res != VK_SUCCESS) {
			ri.Error(ERR_FATAL, "vkWaitForFences() failed with %s at %s", vk_result_string(res), __func__);
		}
		qvkResetFences(vk.device, 1, &vk.aux_fence);
		VK_CHECK(qvkResetCommandBuffer(vk.staging_command_buffer, 0));
		vk.staging_buffer.offset = 0; // FIXME: is this correct?
		vk.aux_fence_wait = qfalse;
		return qtrue;
	} else {
		return qfalse;
	}
}

static void vk_flush_staging_buffer(qboolean final) {
	const VkPipelineStageFlags wait_dst_stage_mask = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
	VkSemaphore waits;
	VkSubmitInfo submit_info;
	VkResult res;

	if (vk.staging_buffer.offset == 0) {
		return;
	}

	// ri.Printf( PRINT_WARNING, S_COLOR_CYAN ">>> flush %i bytes (final=%i)<<<\n", (int)vk_world.staging_buffer_offset,
	// final );

	vk.staging_buffer.offset = 0;

	VK_CHECK(qvkEndCommandBuffer(vk.staging_command_buffer));

	submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submit_info.pNext = NULL;

	if (vk.rendering_finished != VK_NULL_HANDLE) {
		// first call after previous queue submission?
		waits = vk.rendering_finished;
		vk.rendering_finished = VK_NULL_HANDLE;
		submit_info.waitSemaphoreCount = 1;
		submit_info.pWaitSemaphores = &waits;
		submit_info.pWaitDstStageMask = &wait_dst_stage_mask;
	} else {
		submit_info.waitSemaphoreCount = 0;
		submit_info.pWaitSemaphores = NULL;
		submit_info.pWaitDstStageMask = NULL;
	}

	submit_info.commandBufferCount = 1;
	submit_info.pCommandBuffers = &vk.staging_command_buffer;

	if (vk.image_uploaded != VK_NULL_HANDLE) {
		ri.Error(ERR_FATAL, "Vulkan: incorrect state during image upload");
	}
	if (final) {
		// final submission before recording
		submit_info.signalSemaphoreCount = 1;
		submit_info.pSignalSemaphores = &vk.image_uploaded2;
		vk.image_uploaded = vk.image_uploaded2;
		VK_CHECK(qvkQueueSubmit(vk.queue, 1, &submit_info, vk.aux_fence));
		vk.aux_fence_wait = qtrue;
	} else {
		// if submission before another upload then do explicit wait
		submit_info.signalSemaphoreCount = 0;
		submit_info.pSignalSemaphores = NULL;
		VK_CHECK(qvkQueueSubmit(vk.queue, 1, &submit_info, vk.aux_fence));
		res = qvkWaitForFences(vk.device, 1, &vk.aux_fence, VK_TRUE, VK_FENCE_TIMEOUT_NS);
		if (res != VK_SUCCESS) {
			ri.Error(ERR_FATAL, "vkWaitForFences() failed with %s at %s", vk_result_string(res), __func__);
		}
		qvkResetFences(vk.device, 1, &vk.aux_fence);
		VK_CHECK(qvkResetCommandBuffer(vk.staging_command_buffer, 0));
	}
}
#endif // USE_UPLOAD_QUEUE

static void vk_alloc_staging_buffer(VkDeviceSize size) {
	VkBufferCreateInfo buffer_desc;
	VkMemoryRequirements memory_requirements;
	VkMemoryAllocateInfo alloc_info;
	uint32_t memory_type;
	void *data;

	vk_clean_staging_buffer();

	vk.staging_buffer.size = MAX(size, STAGING_BUFFER_SIZE);
	vk.staging_buffer.size = PAD(vk.staging_buffer.size, 1024 * 1024);

	buffer_desc.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	buffer_desc.pNext = NULL;
	buffer_desc.flags = 0;
	buffer_desc.size = vk.staging_buffer.size;
	buffer_desc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	buffer_desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	buffer_desc.queueFamilyIndexCount = 0;
	buffer_desc.pQueueFamilyIndices = NULL;
	VK_CHECK(qvkCreateBuffer(vk.device, &buffer_desc, NULL, &vk.staging_buffer.handle));

	qvkGetBufferMemoryRequirements(vk.device, vk.staging_buffer.handle, &memory_requirements);

	memory_type = find_memory_type(memory_requirements.memoryTypeBits,
								   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = memory_requirements.size;
	alloc_info.memoryTypeIndex = memory_type;

	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &vk.staging_buffer.memory));
	VK_CHECK(qvkBindBufferMemory(vk.device, vk.staging_buffer.handle, vk.staging_buffer.memory, 0));

	VK_CHECK(qvkMapMemory(vk.device, vk.staging_buffer.memory, 0, VK_WHOLE_SIZE, 0, &data));
	vk.staging_buffer.ptr = (byte *)data;
#ifdef USE_UPLOAD_QUEUE
	vk.staging_buffer.offset = 0;
#endif
	SET_OBJECT_NAME(vk.staging_buffer.handle, "staging buffer", VK_DEBUG_REPORT_OBJECT_TYPE_BUFFER_EXT);
	SET_OBJECT_NAME(vk.staging_buffer.memory, "staging buffer memory", VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_MEMORY_EXT);
}

#ifdef USE_VK_VALIDATION
static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugReportFlagsEXT flags,
													 VkDebugReportObjectTypeEXT object_type, uint64_t object,
													 size_t location, int32_t message_code, const char *layer_prefix,
													 const char *message, void *user_data) {
#ifdef _WIN32
	MessageBoxA(0, message, layer_prefix, MB_ICONWARNING);
	OutputDebugString(message);
	OutputDebugString("\n");
	DebugBreak();
#endif
	return VK_FALSE;
}
#endif

static qboolean used_instance_extension(const char *ext) {
	const char *u;

	// allow all VK_*_surface extensions
	u = strrchr(ext, '_');
	if (u && Q_stricmp(u + 1, "surface") == 0)
		return qtrue;

	if (Q_stricmp(ext, VK_KHR_DISPLAY_EXTENSION_NAME) == 0)
		return qtrue; // needed for KMSDRM instances/devices?

	if (Q_stricmp(ext, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0)
		return qtrue;

#ifdef USE_VK_VALIDATION
	if (Q_stricmp(ext, VK_EXT_DEBUG_REPORT_EXTENSION_NAME) == 0)
		return qtrue;
#endif

	if (Q_stricmp(ext, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0)
		return qtrue;

	if (Q_stricmp(ext, VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME) == 0)
		return qtrue;

	if (Q_stricmp(ext, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) == 0)
		return qtrue;

	return qfalse;
}

static void create_instance(void) {
#ifdef USE_VK_VALIDATION
	const char *validation_layer_name = "VK_LAYER_LUNARG_standard_validation";
	const char *validation_layer_name2 = "VK_LAYER_KHRONOS_validation";
#endif
	VkInstanceCreateInfo desc;
	VkInstanceCreateFlags flags;
	VkExtensionProperties *extension_properties;
	VkResult res;
	const char **extension_names;
	uint32_t i, n, count, extension_count;
	VkApplicationInfo appInfo;

	flags = 0;
	count = 0;
	extension_count = 0;
	VK_CHECK(qvkEnumerateInstanceExtensionProperties(NULL, &count, NULL));

	extension_properties = (VkExtensionProperties *)ri.Malloc(sizeof(VkExtensionProperties) * count);
	extension_names = (const char **)ri.Malloc(sizeof(char *) * count);

	VK_CHECK(qvkEnumerateInstanceExtensionProperties(NULL, &count, extension_properties));
	for (i = 0; i < count; i++) {
		const char *ext = extension_properties[i].extensionName;

		if (!used_instance_extension(ext)) {
			continue;
		}

		// search for duplicates
		for (n = 0; n < extension_count; n++) {
			if (Q_stricmp(ext, extension_names[n]) == 0) {
				break;
			}
		}
		if (n != extension_count) {
			continue;
		}

		extension_names[extension_count++] = ext;

		if (Q_stricmp(ext, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) == 0) {
			flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
		}

		ri.Printf(PRINT_DEVELOPER, "instance extension: %s\n", ext);
	}

	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pNext = NULL;
	appInfo.pApplicationName = NULL; // Q3_VERSION;
	appInfo.applicationVersion = 0x0;
	appInfo.pEngineName = NULL;
	appInfo.engineVersion = 0x0;
#ifdef _DEBUG
	appInfo.apiVersion = VK_API_VERSION_1_1;
#else
	appInfo.apiVersion = VK_API_VERSION_1_0;
#endif

	// create instance
	desc.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = flags;
	desc.pApplicationInfo = &appInfo;
	desc.enabledExtensionCount = extension_count;
	desc.ppEnabledExtensionNames = extension_names;

#ifdef USE_VK_VALIDATION
	desc.enabledLayerCount = 1;
	desc.ppEnabledLayerNames = &validation_layer_name;

	res = qvkCreateInstance(&desc, NULL, &vk_instance);

	if (res == VK_ERROR_LAYER_NOT_PRESENT) {

		desc.enabledLayerCount = 1;
		desc.ppEnabledLayerNames = &validation_layer_name2;

		res = qvkCreateInstance(&desc, NULL, &vk_instance);

		if (res == VK_ERROR_LAYER_NOT_PRESENT) {

			ri.Printf(PRINT_WARNING, "...validation layer is not available\n");

			// try without validation layer
			desc.enabledLayerCount = 0;
			desc.ppEnabledLayerNames = NULL;

			res = qvkCreateInstance(&desc, NULL, &vk_instance);
		}
	}
#else
	desc.enabledLayerCount = 0;
	desc.ppEnabledLayerNames = NULL;

	res = qvkCreateInstance(&desc, NULL, &vk_instance);
#endif

	ri.Free((void *)extension_names);
	ri.Free(extension_properties);

	if (res != VK_SUCCESS) {
		ri.Error(ERR_FATAL, "Vulkan: instance creation failed with %s", vk_result_string(res));
	}
}

static VkFormat get_depth_format(VkPhysicalDevice physical_device) {
	VkFormatProperties props;
	VkFormat formats[2];
	int i;

	if (glConfig.stencilBits > 0) {
		formats[0] = glConfig.depthBits == 16 ? VK_FORMAT_D16_UNORM_S8_UINT : VK_FORMAT_D24_UNORM_S8_UINT;
		formats[1] = VK_FORMAT_D32_SFLOAT_S8_UINT;
	} else {
		formats[0] = glConfig.depthBits == 16 ? VK_FORMAT_D16_UNORM : VK_FORMAT_X8_D24_UNORM_PACK32;
		formats[1] = VK_FORMAT_D32_SFLOAT;
	}

	for (i = 0; i < ARRAY_LEN(formats); i++) {
		qvkGetPhysicalDeviceFormatProperties(physical_device, formats[i], &props);
		if ((props.optimalTilingFeatures &
			 (VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) ==
			(VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) {
			return formats[i];
		}
	}

	for (i = 0; i < ARRAY_LEN(formats); i++) {
		qvkGetPhysicalDeviceFormatProperties(physical_device, formats[i], &props);
		if ((props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0) {
			return formats[i];
		}
	}

	ri.Error(ERR_FATAL, "get_depth_format: failed to find depth attachment format");
	return VK_FORMAT_UNDEFINED; // never get here
}

static VkFormat get_shadow_depth_format(VkPhysicalDevice physical_device) {
	static const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM, VK_FORMAT_X8_D24_UNORM_PACK32,
										  VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT};
	VkFormatProperties props;
	const VkFormatFeatureFlags desired = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT |
										 VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
										 VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
	const VkFormatFeatureFlags required =
		VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
	int i;

	for (i = 0; i < ARRAY_LEN(candidates); i++) {
		qvkGetPhysicalDeviceFormatProperties(physical_device, candidates[i], &props);
		if ((props.optimalTilingFeatures & desired) == desired) {
			return candidates[i];
		}
	}

	for (i = 0; i < ARRAY_LEN(candidates); i++) {
		qvkGetPhysicalDeviceFormatProperties(physical_device, candidates[i], &props);
		if ((props.optimalTilingFeatures & required) == required) {
			return candidates[i];
		}
	}

	return vk.depth_format;
}

// Check if we can use vkCmdBlitImage for the given source and destination image formats.
static qboolean vk_blit_enabled(VkPhysicalDevice physical_device, const VkFormat srcFormat, const VkFormat dstFormat) {
	VkFormatProperties formatProps;

	qvkGetPhysicalDeviceFormatProperties(physical_device, srcFormat, &formatProps);
	if ((formatProps.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) == 0) {
		return qfalse;
	}

	qvkGetPhysicalDeviceFormatProperties(physical_device, dstFormat, &formatProps);
	if ((formatProps.linearTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) == 0) {
		return qfalse;
	}

	return qtrue;
}

static VkFormat get_hdr_format(VkPhysicalDevice physical_device, VkFormat base_format) {
	if (r_fbo->integer == 0) {
		return base_format;
	}

	switch (r_hdr->integer) {
	case -1:
		return VK_FORMAT_B4G4R4A4_UNORM_PACK16;
	case 1: {
		VkFormatProperties props;
		const VkFormatFeatureFlags required =
			VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT |
			VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;

		qvkGetPhysicalDeviceFormatProperties(physical_device, VK_FORMAT_R16G16B16A16_SFLOAT, &props);
		if ((props.optimalTilingFeatures & required) == required) {
			return VK_FORMAT_R16G16B16A16_SFLOAT;
		}

		qvkGetPhysicalDeviceFormatProperties(physical_device, VK_FORMAT_R16G16B16A16_UNORM, &props);
		if ((props.optimalTilingFeatures & required) == required) {
			return VK_FORMAT_R16G16B16A16_UNORM;
		}

		return base_format;
	}
	default:
		return base_format;
	}
}

typedef struct {
	int bits;
	VkFormat rgb;
	VkFormat bgr;
} present_format_t;

static const present_format_t present_formats[] = {
	//{12, VK_FORMAT_B4G4R4A4_UNORM_PACK16, VK_FORMAT_R4G4B4A4_UNORM_PACK16},
	//{15, VK_FORMAT_B5G5R5A1_UNORM_PACK16, VK_FORMAT_R5G5B5A1_UNORM_PACK16},
	{16, VK_FORMAT_B5G6R5_UNORM_PACK16, VK_FORMAT_R5G6B5_UNORM_PACK16},
	{24, VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM},
	{30, VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_FORMAT_A2R10G10B10_UNORM_PACK32},
	//{32, VK_FORMAT_B10G11R11_UFLOAT_PACK32, VK_FORMAT_B10G11R11_UFLOAT_PACK32}
};

static void get_present_format(int present_bits, VkFormat *bgr, VkFormat *rgb) {
	const present_format_t *pf, *sel;
	int i;

	sel = NULL;
	pf = present_formats;
	for (i = 0; i < ARRAY_LEN(present_formats); i++, pf++) {
		if (pf->bits <= present_bits) {
			sel = pf;
		}
	}
	if (!sel) {
		*bgr = VK_FORMAT_B8G8R8A8_UNORM;
		*rgb = VK_FORMAT_R8G8B8A8_UNORM;
	} else {
		*bgr = sel->bgr;
		*rgb = sel->rgb;
	}
}

static qboolean vk_select_surface_format(VkPhysicalDevice physical_device, VkSurfaceKHR surface) {
	VkFormat base_bgr, base_rgb;
	VkFormat ext_bgr, ext_rgb;
	VkSurfaceFormatKHR *candidates;
	uint32_t format_count;
	VkResult res;

	res = qvkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, NULL);
	if (res < 0) {
		ri.Printf(PRINT_ERROR, "vkGetPhysicalDeviceSurfaceFormatsKHR returned %s\n", vk_result_string(res));
		return qfalse;
	}

	if (format_count == 0) {
		ri.Printf(PRINT_ERROR, "...no surface formats found\n");
		return qfalse;
	}

	candidates = (VkSurfaceFormatKHR *)ri.Malloc(format_count * sizeof(VkSurfaceFormatKHR));

	VK_CHECK(qvkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, candidates));

	get_present_format(24, &base_bgr, &base_rgb);

	if (r_fbo->integer) {
		get_present_format(r_presentBits->integer, &ext_bgr, &ext_rgb);
	} else {
		ext_bgr = base_bgr;
		ext_rgb = base_rgb;
	}

	if (format_count == 1 && candidates[0].format == VK_FORMAT_UNDEFINED) {
		// special case that means we can choose any format
		vk.base_format.format = base_bgr;
		vk.base_format.colorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
		vk.present_format.format = ext_bgr;
		vk.present_format.colorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
	} else {
		uint32_t i;
		for (i = 0; i < format_count; i++) {
			if ((candidates[i].format == base_bgr || candidates[i].format == base_rgb) &&
				candidates[i].colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR) {
				vk.base_format = candidates[i];
				break;
			}
		}
		if (i == format_count) {
			vk.base_format = candidates[0];
		}
		for (i = 0; i < format_count; i++) {
			if ((candidates[i].format == ext_bgr || candidates[i].format == ext_rgb) &&
				candidates[i].colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR) {
				vk.present_format = candidates[i];
				break;
			}
		}
		if (i == format_count) {
			vk.present_format = vk.base_format;
		}
	}

	if (!r_fbo->integer) {
		vk.present_format = vk.base_format;
	}

	ri.Free(candidates);

	return qtrue;
}

static void setup_surface_formats(VkPhysicalDevice physical_device) {
	vk.depth_format = get_depth_format(physical_device);

	vk.shadow_depth_format = get_shadow_depth_format(physical_device);

	vk.color_format = get_hdr_format(physical_device, vk.base_format.format);

	vk.capture_format = VK_FORMAT_R8G8B8A8_UNORM;

	vk.bloom_format = vk.base_format.format;

	vk.blitEnabled = vk_blit_enabled(physical_device, vk.color_format, vk.capture_format);

	if (!vk.blitEnabled) {
		vk.capture_format = vk.color_format;
	}

	vk.exposure.format = VK_FORMAT_R8G8B8A8_UNORM;
	{
		VkFormatProperties eprops;
		const VkFormatFeatureFlags req = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
										 VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT |
										 VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
		qvkGetPhysicalDeviceFormatProperties(physical_device, VK_FORMAT_R16G16B16A16_SFLOAT, &eprops);
		if ((eprops.optimalTilingFeatures & req) == req) {
			vk.exposure.format = VK_FORMAT_R16G16B16A16_SFLOAT;
		}
	}
	vk.exposure.calc_initialized = qfalse;
}

static const char *renderer_name(const VkPhysicalDeviceProperties *props) {
	static char buf[sizeof(props->deviceName) + 64];
	const char *device_type;

	switch (props->deviceType) {
	case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
		device_type = "Integrated";
		break;
	case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
		device_type = "Discrete";
		break;
	case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
		device_type = "Virtual";
		break;
	case VK_PHYSICAL_DEVICE_TYPE_CPU:
		device_type = "CPU";
		break;
	default:
		device_type = "OTHER";
		break;
	}

	Com_sprintf(buf, sizeof(buf), "%s %s, 0x%04x", device_type, props->deviceName, props->deviceID);

	return buf;
}

static qboolean vk_create_device(VkPhysicalDevice physical_device, int device_index) {

#ifdef _DEBUG
	VkPhysicalDeviceTimelineSemaphoreFeatures timeline_semaphore;
	VkPhysicalDeviceVulkanMemoryModelFeatures memory_model;
	VkPhysicalDeviceBufferDeviceAddressFeatures devaddr_features;
	VkPhysicalDevice8BitStorageFeatures storage_8bit_features;
#endif

	ri.Printf(PRINT_ALL, "...selected physical device: %i\n", device_index);

	// select surface format
	if (!vk_select_surface_format(physical_device, vk_surface)) {
		return qfalse;
	}

	setup_surface_formats(physical_device);

	// select queue family
	{
		VkQueueFamilyProperties *queue_families;
		uint32_t queue_family_count;
		uint32_t i;

		qvkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queue_family_count, NULL);
		queue_families = (VkQueueFamilyProperties *)ri.Malloc(queue_family_count * sizeof(VkQueueFamilyProperties));
		qvkGetPhysicalDeviceQueueFamilyProperties(physical_device, &queue_family_count, queue_families);

		// select queue family with presentation and graphics support
		vk.queue_family_index = ~0U;
		for (i = 0; i < queue_family_count; i++) {
			VkBool32 presentation_supported;
			VK_CHECK(qvkGetPhysicalDeviceSurfaceSupportKHR(physical_device, i, vk_surface, &presentation_supported));

			if (presentation_supported && (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
				vk.queue_family_index = i;
				break;
			}
		}

		ri.Free(queue_families);

		if (vk.queue_family_index == ~0U) {
			ri.Printf(PRINT_ERROR, "...failed to find graphics queue family\n");

			return qfalse;
		}
	}

	// create VkDevice
	{
		const char *device_extension_list[8];
		uint32_t device_extension_count;
		const char *ext, *end;
		char *str;
		const float priority = 1.0;
		VkExtensionProperties *extension_properties;
		VkDeviceQueueCreateInfo queue_desc;
		VkPhysicalDeviceFeatures device_features;
		VkPhysicalDeviceFeatures features;
		VkDeviceCreateInfo device_desc;
		VkResult res;
		qboolean swapchainSupported = qfalse;
		qboolean dedicatedAllocation = qfalse;
		qboolean memoryRequirements2 = qfalse;
		qboolean debugMarker = qfalse;
#ifdef _DEBUG
		qboolean timelineSemaphore = qfalse;
		qboolean memoryModel = qfalse;
		qboolean devAddrFeat = qfalse;
		qboolean storage8bit = qfalse;
		const void **pNextPtr;
#endif
		uint32_t i, len, count = 0;

		VK_CHECK(qvkEnumerateDeviceExtensionProperties(physical_device, NULL, &count, NULL));
		extension_properties = (VkExtensionProperties *)ri.Malloc(count * sizeof(VkExtensionProperties));
		VK_CHECK(qvkEnumerateDeviceExtensionProperties(physical_device, NULL, &count, extension_properties));

		// fill glConfig.extensions_string
		str = glConfig.extensions_string;
		*str = '\0';
		end = &glConfig.extensions_string[sizeof(glConfig.extensions_string) - 1];

		for (i = 0; i < count; i++) {
			ext = extension_properties[i].extensionName;
			if (strcmp(ext, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
				swapchainSupported = qtrue;
			} else if (strcmp(ext, VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME) == 0) {
				dedicatedAllocation = qtrue;
			} else if (strcmp(ext, VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME) == 0) {
				memoryRequirements2 = qtrue;
			} else if (strcmp(ext, VK_EXT_DEBUG_MARKER_EXTENSION_NAME) == 0) {
				debugMarker = qtrue;
#ifdef _DEBUG
			} else if (strcmp(ext, VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME) == 0) {
				timelineSemaphore = qtrue;
			} else if (strcmp(ext, VK_KHR_VULKAN_MEMORY_MODEL_EXTENSION_NAME) == 0) {
				memoryModel = qtrue;
			} else if (strcmp(ext, VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME) == 0) {
				devAddrFeat = qtrue;
			} else if (strcmp(ext, VK_KHR_8BIT_STORAGE_EXTENSION_NAME) == 0) {
				storage8bit = qtrue;
#endif
			}
			// add this device extension to glConfig
			if (i != 0) {
				if (str + 1 >= end)
					continue;
				str = Q_stradd(str, " ");
			}
			len = (uint32_t)strlen(ext);
			if (str + len >= end)
				continue;
			str = Q_stradd(str, ext);
		}

		ri.Free(extension_properties);

		device_extension_count = 0;

		if (!swapchainSupported) {
			ri.Printf(PRINT_ERROR, "...required device extension is not available: %s\n",
					  VK_KHR_SWAPCHAIN_EXTENSION_NAME);
			return qfalse;
		}

		if (!memoryRequirements2)
			dedicatedAllocation = qfalse;
		else
			vk.dedicatedAllocation = dedicatedAllocation;

#ifndef USE_DEDICATED_ALLOCATION
		vk.dedicatedAllocation = qfalse;
#endif

		device_extension_list[device_extension_count++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

		if (vk.dedicatedAllocation) {
			device_extension_list[device_extension_count++] = VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME;
			device_extension_list[device_extension_count++] = VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME;
		}

		if (debugMarker) {
			device_extension_list[device_extension_count++] = VK_EXT_DEBUG_MARKER_EXTENSION_NAME;
			vk.debugMarkers = qtrue;
		}
#ifdef _DEBUG
		if (timelineSemaphore) {
			device_extension_list[device_extension_count++] = VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME;
		}

		if (memoryModel) {
			device_extension_list[device_extension_count++] = VK_KHR_VULKAN_MEMORY_MODEL_EXTENSION_NAME;
		}

		if (devAddrFeat) {
			device_extension_list[device_extension_count++] = VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME;
		}

		if (storage8bit) {
			device_extension_list[device_extension_count++] = VK_KHR_8BIT_STORAGE_EXTENSION_NAME;
		}
#endif // _DEBUG
		qvkGetPhysicalDeviceFeatures(physical_device, &device_features);

		queue_desc.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queue_desc.pNext = NULL;
		queue_desc.flags = 0;
		queue_desc.queueFamilyIndex = vk.queue_family_index;
		queue_desc.queueCount = 1;
		queue_desc.pQueuePriorities = &priority;

		Com_Memset(&features, 0, sizeof(features));
		features.fillModeNonSolid = device_features.fillModeNonSolid;
		vk.fillModeNonSolid = device_features.fillModeNonSolid != VK_FALSE;
		if (!vk.fillModeNonSolid) {
			ri.Printf(PRINT_ALL, "...triangle wireframe debug rendering disabled\n");
		}

#ifdef _DEBUG
		if (device_features.shaderInt64) {
			features.shaderInt64 = VK_TRUE;
		}
#endif
		if (device_features.wideLines) { // needed for RB_SurfaceAxis
			features.wideLines = VK_TRUE;
			vk.wideLines = qtrue;
		}

		if (device_features.fragmentStoresAndAtomics && device_features.vertexPipelineStoresAndAtomics) {
			features.vertexPipelineStoresAndAtomics = VK_TRUE;
			features.fragmentStoresAndAtomics = VK_TRUE;
			vk.fragmentStores = qtrue;
		}

		if (r_ext_texture_filter_anisotropic->integer && device_features.samplerAnisotropy) {
			features.samplerAnisotropy = VK_TRUE;
			vk.samplerAnisotropy = qtrue;
		}

		if (device_features.textureCompressionBC) {
			features.textureCompressionBC = VK_TRUE;
			vk.textureCompressionBC = qtrue;
		}

		if (device_features.depthClamp) {
			features.depthClamp = VK_TRUE;
			vk.depthClamp = qtrue;
		}

		device_desc.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		device_desc.pNext = NULL;
		device_desc.flags = 0;
		device_desc.queueCreateInfoCount = 1;
		device_desc.pQueueCreateInfos = &queue_desc;
		device_desc.enabledLayerCount = 0;
		device_desc.ppEnabledLayerNames = NULL;
		device_desc.enabledExtensionCount = device_extension_count;
		device_desc.ppEnabledExtensionNames = device_extension_list;
		device_desc.pEnabledFeatures = &features;

#ifdef _DEBUG
		pNextPtr = (const void **)&device_desc.pNext;

		if (timelineSemaphore) {
			*pNextPtr = &timeline_semaphore;
			timeline_semaphore.pNext = NULL;
			timeline_semaphore.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES;
			timeline_semaphore.timelineSemaphore = VK_TRUE;
			pNextPtr = (const void **)&timeline_semaphore.pNext;
		}

		if (memoryModel) {
			*pNextPtr = &memory_model;
			memory_model.pNext = NULL;
			memory_model.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES;
			memory_model.vulkanMemoryModel = VK_TRUE;
			memory_model.vulkanMemoryModelAvailabilityVisibilityChains = VK_FALSE;
			memory_model.vulkanMemoryModelDeviceScope = VK_TRUE;
			pNextPtr = (const void **)&memory_model.pNext;
		}

		if (devAddrFeat) {
			*pNextPtr = &devaddr_features;
			devaddr_features.pNext = NULL;
			devaddr_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
			devaddr_features.bufferDeviceAddress = VK_TRUE;
			devaddr_features.bufferDeviceAddressCaptureReplay = VK_FALSE;
			devaddr_features.bufferDeviceAddressMultiDevice = VK_FALSE;
			pNextPtr = (const void **)&devaddr_features.pNext;
		}

		if (storage8bit) {
			*pNextPtr = &storage_8bit_features;
			storage_8bit_features.pNext = NULL;
			storage_8bit_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES;
			storage_8bit_features.storageBuffer8BitAccess = VK_TRUE;
			storage_8bit_features.storagePushConstant8 = VK_FALSE;
			storage_8bit_features.uniformAndStorageBuffer8BitAccess = VK_TRUE;
			pNextPtr = (const void **)&storage_8bit_features.pNext;
		}
#endif
		res = qvkCreateDevice(physical_device, &device_desc, NULL, &vk.device);
		if (res < 0) {
			ri.Printf(PRINT_ERROR, "vkCreateDevice returned %s\n", vk_result_string(res));
			return qfalse;
		}
	}

	return qtrue;
}

#define INIT_INSTANCE_FUNCTION(func)                                                                                   \
	q##func = (PFN_##func)VKimp_GetInstanceProcAddr(vk_instance, #func);                                               \
	if (q##func == NULL) {                                                                                             \
		ri.Error(ERR_FATAL, "Failed to find entrypoint %s", #func);                                                    \
	}

#define INIT_INSTANCE_FUNCTION_EXT(func) q##func = (PFN_##func)VKimp_GetInstanceProcAddr(vk_instance, #func);

#define INIT_DEVICE_FUNCTION(func)                                                                                     \
	q##func = (PFN_##func)qvkGetDeviceProcAddr(vk.device, #func);                                                      \
	if (q##func == NULL) {                                                                                             \
		ri.Error(ERR_FATAL, "Failed to find entrypoint %s", #func);                                                    \
	}

#define INIT_DEVICE_FUNCTION_EXT(func) q##func = (PFN_##func)qvkGetDeviceProcAddr(vk.device, #func);

static void vk_destroy_instance(void) {
	if (vk_surface != VK_NULL_HANDLE) {
		if (qvkDestroySurfaceKHR != NULL) {
			qvkDestroySurfaceKHR(vk_instance, vk_surface, NULL);
		}
		vk_surface = VK_NULL_HANDLE;
	}

#ifdef USE_VK_VALIDATION
	if (vk_debug_callback) {
		if (qvkDestroyDebugReportCallbackEXT != NULL) {
			qvkDestroyDebugReportCallbackEXT(vk_instance, vk_debug_callback, NULL);
		}
		vk_debug_callback = VK_NULL_HANDLE;
	}
#endif

	if (vk_instance != VK_NULL_HANDLE) {
		if (qvkDestroyInstance) {
			qvkDestroyInstance(vk_instance, NULL);
		}
		vk_instance = VK_NULL_HANDLE;
	}
}

static void init_vulkan_library(void) {
	VkPhysicalDeviceProperties props;
	VkPhysicalDevice *physical_devices;
	uint32_t device_count;
	int device_index, i;
	VkResult res;

	Com_Memset(&vk, 0, sizeof(vk));

	if (vk_instance == VK_NULL_HANDLE) {

		// force cleanup
		vk_destroy_instance();

		// Get functions that do not depend on VkInstance (vk_instance == nullptr at this point).
		INIT_INSTANCE_FUNCTION(vkCreateInstance)
		INIT_INSTANCE_FUNCTION(vkEnumerateInstanceExtensionProperties)

		// Get instance level functions.
		create_instance();

		INIT_INSTANCE_FUNCTION(vkCreateDevice)
		INIT_INSTANCE_FUNCTION(vkDestroyInstance)
		INIT_INSTANCE_FUNCTION(vkEnumerateDeviceExtensionProperties)
		INIT_INSTANCE_FUNCTION(vkEnumeratePhysicalDevices)
		INIT_INSTANCE_FUNCTION(vkGetDeviceProcAddr)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceFeatures)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceFormatProperties)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceMemoryProperties)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceProperties)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceQueueFamilyProperties)
		INIT_INSTANCE_FUNCTION(vkDestroySurfaceKHR)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceSurfaceFormatsKHR)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceSurfacePresentModesKHR)
		INIT_INSTANCE_FUNCTION(vkGetPhysicalDeviceSurfaceSupportKHR)

#ifdef USE_VK_VALIDATION
		INIT_INSTANCE_FUNCTION_EXT(vkCreateDebugReportCallbackEXT)
		INIT_INSTANCE_FUNCTION_EXT(vkDestroyDebugReportCallbackEXT)

		// Create debug callback.
		if (qvkCreateDebugReportCallbackEXT && qvkDestroyDebugReportCallbackEXT) {
			VkDebugReportCallbackCreateInfoEXT desc;
			desc.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT;
			desc.pNext = NULL;
			desc.flags = VK_DEBUG_REPORT_WARNING_BIT_EXT | VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT |
						 VK_DEBUG_REPORT_ERROR_BIT_EXT;
			desc.pfnCallback = &debug_callback;
			desc.pUserData = NULL;

			VK_CHECK(qvkCreateDebugReportCallbackEXT(vk_instance, &desc, NULL, &vk_debug_callback));
		}
#endif

		// create surface
		if (!VKimp_CreateSurface(vk_instance, &vk_surface)) {
			ri.Error(ERR_FATAL, "Error creating Vulkan surface");
			return;
		}
	} // vk_instance == VK_NULL_HANDLE

	res = qvkEnumeratePhysicalDevices(vk_instance, &device_count, NULL);
	if (device_count == 0) {
		ri.Error(ERR_FATAL, "Vulkan: no physical devices found");
		return;
	} else if (res < 0) {
		ri.Error(ERR_FATAL, "vkEnumeratePhysicalDevices returned %s", vk_result_string(res));
		return;
	}

	physical_devices = (VkPhysicalDevice *)ri.Malloc(device_count * sizeof(VkPhysicalDevice));
	VK_CHECK(qvkEnumeratePhysicalDevices(vk_instance, &device_count, physical_devices));

	// initial physical device index
	device_index = r_device->integer;

	ri.Printf(PRINT_ALL, ".......................\nAvailable physical devices:\n");
	for (i = 0; i < device_count; i++) {
		qvkGetPhysicalDeviceProperties(physical_devices[i], &props);
		ri.Printf(PRINT_ALL, " %i: %s\n", i, renderer_name(&props));
		if (device_index == -1 && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
			device_index = i;
		} else if (device_index == -2 && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
			device_index = i;
		}
	}
	ri.Printf(PRINT_ALL, ".......................\n");

	vk.physical_device = VK_NULL_HANDLE;
	for (i = 0; i < device_count; i++, device_index++) {
		if (device_index >= device_count || device_index < 0) {
			device_index = 0;
		}
		if (vk_create_device(physical_devices[device_index], device_index)) {
			vk.physical_device = physical_devices[device_index];
			break;
		}
	}

	ri.Free(physical_devices);

	if (vk.physical_device == VK_NULL_HANDLE) {
		ri.Error(ERR_FATAL, "Vulkan: unable to find any suitable physical device");
		return;
	}

	//
	// Get device level functions.
	//
	INIT_DEVICE_FUNCTION(vkAllocateCommandBuffers)
	INIT_DEVICE_FUNCTION(vkAllocateDescriptorSets)
	INIT_DEVICE_FUNCTION(vkAllocateMemory)
	INIT_DEVICE_FUNCTION(vkBeginCommandBuffer)
	INIT_DEVICE_FUNCTION(vkBindBufferMemory)
	INIT_DEVICE_FUNCTION(vkBindImageMemory)
	INIT_DEVICE_FUNCTION(vkCmdBeginRenderPass)
	INIT_DEVICE_FUNCTION(vkCmdBindDescriptorSets)
	INIT_DEVICE_FUNCTION(vkCmdBindIndexBuffer)
	INIT_DEVICE_FUNCTION(vkCmdBindPipeline)
	INIT_DEVICE_FUNCTION(vkCmdBindVertexBuffers)
	INIT_DEVICE_FUNCTION(vkCmdBlitImage)
	INIT_DEVICE_FUNCTION(vkCmdClearAttachments)
	INIT_DEVICE_FUNCTION(vkCmdCopyBuffer)
	INIT_DEVICE_FUNCTION(vkCmdCopyBufferToImage)
	INIT_DEVICE_FUNCTION(vkCmdCopyImage)
	INIT_DEVICE_FUNCTION(vkCmdDraw)
	INIT_DEVICE_FUNCTION(vkCmdDrawIndexed)
	INIT_DEVICE_FUNCTION(vkCmdEndRenderPass)
	INIT_DEVICE_FUNCTION(vkCmdNextSubpass)
	INIT_DEVICE_FUNCTION(vkCmdPipelineBarrier)
	INIT_DEVICE_FUNCTION(vkCmdPushConstants)
	INIT_DEVICE_FUNCTION(vkCmdSetDepthBias)
	INIT_DEVICE_FUNCTION(vkCmdSetScissor)
	INIT_DEVICE_FUNCTION(vkCmdSetViewport)
	INIT_DEVICE_FUNCTION(vkCreateBuffer)
	INIT_DEVICE_FUNCTION(vkCreateCommandPool)
	INIT_DEVICE_FUNCTION(vkCreateDescriptorPool)
	INIT_DEVICE_FUNCTION(vkCreateDescriptorSetLayout)
	INIT_DEVICE_FUNCTION(vkCreateFence)
	INIT_DEVICE_FUNCTION(vkCreateFramebuffer)
	INIT_DEVICE_FUNCTION(vkCreateGraphicsPipelines)
	INIT_DEVICE_FUNCTION(vkCreateImage)
	INIT_DEVICE_FUNCTION(vkCreateImageView)
	INIT_DEVICE_FUNCTION(vkCreatePipelineCache)
	INIT_DEVICE_FUNCTION(vkCreatePipelineLayout)
	INIT_DEVICE_FUNCTION(vkCreateRenderPass)
	INIT_DEVICE_FUNCTION(vkCreateSampler)
	INIT_DEVICE_FUNCTION(vkCreateSemaphore)
	INIT_DEVICE_FUNCTION(vkCreateShaderModule)
	INIT_DEVICE_FUNCTION(vkDestroyBuffer)
	INIT_DEVICE_FUNCTION(vkDestroyCommandPool)
	INIT_DEVICE_FUNCTION(vkDestroyDescriptorPool)
	INIT_DEVICE_FUNCTION(vkDestroyDescriptorSetLayout)
	INIT_DEVICE_FUNCTION(vkDestroyDevice)
	INIT_DEVICE_FUNCTION(vkDestroyFence)
	INIT_DEVICE_FUNCTION(vkDestroyFramebuffer)
	INIT_DEVICE_FUNCTION(vkDestroyImage)
	INIT_DEVICE_FUNCTION(vkDestroyImageView)
	INIT_DEVICE_FUNCTION(vkDestroyPipeline)
	INIT_DEVICE_FUNCTION(vkDestroyPipelineCache)
	INIT_DEVICE_FUNCTION(vkDestroyPipelineLayout)
	INIT_DEVICE_FUNCTION(vkDestroyRenderPass)
	INIT_DEVICE_FUNCTION(vkDestroySampler)
	INIT_DEVICE_FUNCTION(vkDestroySemaphore)
	INIT_DEVICE_FUNCTION(vkDestroyShaderModule)
	INIT_DEVICE_FUNCTION(vkDeviceWaitIdle)
	INIT_DEVICE_FUNCTION(vkEndCommandBuffer)
	INIT_DEVICE_FUNCTION(vkFlushMappedMemoryRanges)
	INIT_DEVICE_FUNCTION(vkFreeCommandBuffers)
	INIT_DEVICE_FUNCTION(vkFreeDescriptorSets)
	INIT_DEVICE_FUNCTION(vkFreeMemory)
	INIT_DEVICE_FUNCTION(vkGetBufferMemoryRequirements)
	INIT_DEVICE_FUNCTION(vkGetDeviceQueue)
	INIT_DEVICE_FUNCTION(vkGetImageMemoryRequirements)
	INIT_DEVICE_FUNCTION(vkGetImageSubresourceLayout)
	INIT_DEVICE_FUNCTION(vkInvalidateMappedMemoryRanges)
	INIT_DEVICE_FUNCTION(vkMapMemory)
	INIT_DEVICE_FUNCTION(vkQueueSubmit)
	INIT_DEVICE_FUNCTION(vkQueueWaitIdle)
	INIT_DEVICE_FUNCTION(vkResetCommandBuffer)
	INIT_DEVICE_FUNCTION(vkResetDescriptorPool)
	INIT_DEVICE_FUNCTION(vkResetFences)
	INIT_DEVICE_FUNCTION(vkUnmapMemory)
	INIT_DEVICE_FUNCTION(vkUpdateDescriptorSets)
	INIT_DEVICE_FUNCTION(vkWaitForFences)
	INIT_DEVICE_FUNCTION(vkAcquireNextImageKHR)
	INIT_DEVICE_FUNCTION(vkCreateSwapchainKHR)
	INIT_DEVICE_FUNCTION(vkDestroySwapchainKHR)
	INIT_DEVICE_FUNCTION(vkGetSwapchainImagesKHR)
	INIT_DEVICE_FUNCTION(vkQueuePresentKHR)

	if (vk.dedicatedAllocation) {
		INIT_DEVICE_FUNCTION_EXT(vkGetBufferMemoryRequirements2KHR);
		INIT_DEVICE_FUNCTION_EXT(vkGetImageMemoryRequirements2KHR);
		if (!qvkGetBufferMemoryRequirements2KHR || !qvkGetImageMemoryRequirements2KHR) {
			vk.dedicatedAllocation = qfalse;
		}
	}

	if (vk.debugMarkers) {
		INIT_DEVICE_FUNCTION_EXT(vkDebugMarkerSetObjectNameEXT)
	}
}

#undef INIT_INSTANCE_FUNCTION
#undef INIT_DEVICE_FUNCTION
#undef INIT_DEVICE_FUNCTION_EXT

static void deinit_instance_functions(void) {
	qvkCreateInstance = NULL;
	qvkEnumerateInstanceExtensionProperties = NULL;

	// instance functions:
	qvkCreateDevice = NULL;
	qvkDestroyInstance = NULL;
	qvkEnumerateDeviceExtensionProperties = NULL;
	qvkEnumeratePhysicalDevices = NULL;
	qvkGetDeviceProcAddr = NULL;
	qvkGetPhysicalDeviceFeatures = NULL;
	qvkGetPhysicalDeviceFormatProperties = NULL;
	qvkGetPhysicalDeviceMemoryProperties = NULL;
	qvkGetPhysicalDeviceProperties = NULL;
	qvkGetPhysicalDeviceQueueFamilyProperties = NULL;
	qvkDestroySurfaceKHR = NULL;
	qvkGetPhysicalDeviceSurfaceCapabilitiesKHR = NULL;
	qvkGetPhysicalDeviceSurfaceFormatsKHR = NULL;
	qvkGetPhysicalDeviceSurfacePresentModesKHR = NULL;
	qvkGetPhysicalDeviceSurfaceSupportKHR = NULL;
#ifdef USE_VK_VALIDATION
	qvkCreateDebugReportCallbackEXT = NULL;
	qvkDestroyDebugReportCallbackEXT = NULL;
#endif
}

static void deinit_device_functions(void) {
	// device functions:
	qvkAllocateCommandBuffers = NULL;
	qvkAllocateDescriptorSets = NULL;
	qvkAllocateMemory = NULL;
	qvkBeginCommandBuffer = NULL;
	qvkBindBufferMemory = NULL;
	qvkBindImageMemory = NULL;
	qvkCmdBeginRenderPass = NULL;
	qvkCmdBindDescriptorSets = NULL;
	qvkCmdBindIndexBuffer = NULL;
	qvkCmdBindPipeline = NULL;
	qvkCmdBindVertexBuffers = NULL;
	qvkCmdBlitImage = NULL;
	qvkCmdClearAttachments = NULL;
	qvkCmdCopyBuffer = NULL;
	qvkCmdCopyBufferToImage = NULL;
	qvkCmdCopyImage = NULL;
	qvkCmdDraw = NULL;
	qvkCmdDrawIndexed = NULL;
	qvkCmdEndRenderPass = NULL;
	qvkCmdNextSubpass = NULL;
	qvkCmdPipelineBarrier = NULL;
	qvkCmdPushConstants = NULL;
	qvkCmdSetDepthBias = NULL;
	qvkCmdSetScissor = NULL;
	qvkCmdSetViewport = NULL;
	qvkCreateBuffer = NULL;
	qvkCreateCommandPool = NULL;
	qvkCreateDescriptorPool = NULL;
	qvkCreateDescriptorSetLayout = NULL;
	qvkCreateFence = NULL;
	qvkCreateFramebuffer = NULL;
	qvkCreateGraphicsPipelines = NULL;
	qvkCreateImage = NULL;
	qvkCreateImageView = NULL;
	qvkCreatePipelineCache = NULL;
	qvkCreatePipelineLayout = NULL;
	qvkCreateRenderPass = NULL;
	qvkCreateSampler = NULL;
	qvkCreateSemaphore = NULL;
	qvkCreateShaderModule = NULL;
	qvkDestroyBuffer = NULL;
	qvkDestroyCommandPool = NULL;
	qvkDestroyDescriptorPool = NULL;
	qvkDestroyDescriptorSetLayout = NULL;
	qvkDestroyDevice = NULL;
	qvkDestroyFence = NULL;
	qvkDestroyFramebuffer = NULL;
	qvkDestroyImage = NULL;
	qvkDestroyImageView = NULL;
	qvkDestroyPipeline = NULL;
	qvkDestroyPipelineCache = NULL;
	qvkDestroyPipelineLayout = NULL;
	qvkDestroyRenderPass = NULL;
	qvkDestroySampler = NULL;
	qvkDestroySemaphore = NULL;
	qvkDestroyShaderModule = NULL;
	qvkDeviceWaitIdle = NULL;
	qvkEndCommandBuffer = NULL;
	qvkFlushMappedMemoryRanges = NULL;
	qvkFreeCommandBuffers = NULL;
	qvkFreeDescriptorSets = NULL;
	qvkFreeMemory = NULL;
	qvkGetBufferMemoryRequirements = NULL;
	qvkGetDeviceQueue = NULL;
	qvkGetImageMemoryRequirements = NULL;
	qvkGetImageSubresourceLayout = NULL;
	qvkInvalidateMappedMemoryRanges = NULL;
	qvkMapMemory = NULL;
	qvkQueueSubmit = NULL;
	qvkQueueWaitIdle = NULL;
	qvkResetCommandBuffer = NULL;
	qvkResetDescriptorPool = NULL;
	qvkResetFences = NULL;
	qvkUnmapMemory = NULL;
	qvkUpdateDescriptorSets = NULL;
	qvkWaitForFences = NULL;
	qvkAcquireNextImageKHR = NULL;
	qvkCreateSwapchainKHR = NULL;
	qvkDestroySwapchainKHR = NULL;
	qvkGetSwapchainImagesKHR = NULL;
	qvkQueuePresentKHR = NULL;

	qvkGetBufferMemoryRequirements2KHR = NULL;
	qvkGetImageMemoryRequirements2KHR = NULL;

	qvkDebugMarkerSetObjectNameEXT = NULL;
}

static VkShaderModule SHADER_MODULE(const uint32_t *words, size_t count) {
	VkShaderModuleCreateInfo desc;
	VkShaderModule module;

	if (count % 4 != 0) {
		ri.Error(ERR_FATAL, "Vulkan: SPIR-V binary buffer size is not a multiple of 4");
	}

	desc.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.codeSize = count;
	desc.pCode = words;

	VK_CHECK(qvkCreateShaderModule(vk.device, &desc, NULL, &module));

	return module;
}

static void vk_create_layout_binding(int binding, VkDescriptorType type, VkShaderStageFlags flags,
									 VkDescriptorSetLayout *layout) {
	VkDescriptorSetLayoutBinding bind;
	VkDescriptorSetLayoutCreateInfo desc;

	bind.binding = binding;
	bind.descriptorType = type;
	bind.descriptorCount = 1;
	bind.stageFlags = flags;
	bind.pImmutableSamplers = NULL;

	desc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.bindingCount = 1;
	desc.pBindings = &bind;

	VK_CHECK(qvkCreateDescriptorSetLayout(vk.device, &desc, NULL, layout));
}

static void vk_update_uniform_descriptor_range(VkDescriptorSet descriptor, VkBuffer buffer, VkDeviceSize range) {
	VkDescriptorBufferInfo info;
	VkWriteDescriptorSet desc;

	info.buffer = buffer;
	info.offset = 0;
	info.range = range;

	desc.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	desc.dstSet = descriptor;
	desc.dstBinding = 0;
	desc.dstArrayElement = 0;
	desc.descriptorCount = 1;
	desc.pNext = NULL;
	desc.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
	desc.pImageInfo = NULL;
	desc.pBufferInfo = &info;
	desc.pTexelBufferView = NULL;

	qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
}

static void vk_update_uniform_descriptor(VkDescriptorSet descriptor, VkBuffer buffer) {
	vk_update_uniform_descriptor_range(descriptor, buffer, sizeof(vkUniform_t));
}

static VkSampler vk_find_sampler(const Vk_Sampler_Def *def) {
	VkSamplerAddressMode address_mode;
	VkSamplerCreateInfo desc;
	VkSampler sampler;
	VkFilter mag_filter;
	VkFilter min_filter;
	VkSamplerMipmapMode mipmap_mode;
	float maxLod;
	int i;

	// Look for sampler among existing samplers.
	for (i = 0; i < vk.samplers.count; i++) {
		const Vk_Sampler_Def *cur_def = &vk.samplers.def[i];
		if (memcmp(cur_def, def, sizeof(*def)) == 0) {
			return vk.samplers.handle[i];
		}
	}

	// Create new sampler.
	if (vk.samplers.count >= MAX_VK_SAMPLERS) {
		ri.Error(ERR_DROP, "vk_find_sampler: MAX_VK_SAMPLERS hit\n");
		// return VK_NULL_HANDLE;
	}

	address_mode = def->address_mode;

	if (def->gl_mag_filter == GL_NEAREST) {
		mag_filter = VK_FILTER_NEAREST;
	} else if (def->gl_mag_filter == GL_LINEAR) {
		mag_filter = VK_FILTER_LINEAR;
	} else {
		ri.Error(ERR_FATAL, "vk_find_sampler: invalid gl_mag_filter");
		return VK_NULL_HANDLE;
	}

	maxLod = vk.maxLod;

	if (def->gl_min_filter == GL_NEAREST) {
		min_filter = VK_FILTER_NEAREST;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		maxLod = 0.25f; // used to emulate OpenGL's GL_LINEAR/GL_NEAREST minification filter
	} else if (def->gl_min_filter == GL_LINEAR) {
		min_filter = VK_FILTER_LINEAR;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		maxLod = 0.25f; // used to emulate OpenGL's GL_LINEAR/GL_NEAREST minification filter
	} else if (def->gl_min_filter == GL_NEAREST_MIPMAP_NEAREST) {
		min_filter = VK_FILTER_NEAREST;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
	} else if (def->gl_min_filter == GL_LINEAR_MIPMAP_NEAREST) {
		min_filter = VK_FILTER_LINEAR;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
	} else if (def->gl_min_filter == GL_NEAREST_MIPMAP_LINEAR) {
		min_filter = VK_FILTER_NEAREST;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	} else if (def->gl_min_filter == GL_LINEAR_MIPMAP_LINEAR) {
		min_filter = VK_FILTER_LINEAR;
		mipmap_mode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	} else {
		ri.Error(ERR_FATAL, "vk_find_sampler: invalid gl_min_filter");
		return VK_NULL_HANDLE;
	}

	if (def->max_lod_1_0) {
		maxLod = 1.0f;
	}

	desc.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.magFilter = mag_filter;
	desc.minFilter = min_filter;
	desc.mipmapMode = mipmap_mode;
	desc.addressModeU = address_mode;
	desc.addressModeV = address_mode;
	desc.addressModeW = address_mode;
	desc.mipLodBias = 0.0f;

	if (def->noAnisotropy || mipmap_mode == VK_SAMPLER_MIPMAP_MODE_NEAREST || mag_filter == VK_FILTER_NEAREST) {
		desc.anisotropyEnable = VK_FALSE;
		desc.maxAnisotropy = 1.0f;
	} else {
		desc.anisotropyEnable =
			(r_ext_texture_filter_anisotropic->integer && vk.samplerAnisotropy) ? VK_TRUE : VK_FALSE;
		if (desc.anisotropyEnable) {
			desc.maxAnisotropy = MIN(r_ext_max_anisotropy->integer, vk.maxAnisotropy);
		}
	}

	desc.compareEnable = VK_FALSE;
	desc.compareOp = VK_COMPARE_OP_ALWAYS;
	desc.minLod = 0.0f;
	desc.maxLod = (maxLod == vk.maxLod) ? VK_LOD_CLAMP_NONE : maxLod;
	desc.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
	desc.unnormalizedCoordinates = VK_FALSE;

	VK_CHECK(qvkCreateSampler(vk.device, &desc, NULL, &sampler));

	SET_OBJECT_NAME(sampler, va("image sampler %i", vk.samplers.count), VK_DEBUG_REPORT_OBJECT_TYPE_SAMPLER_EXT);

	vk.samplers.def[vk.samplers.count] = *def;
	vk.samplers.handle[vk.samplers.count] = sampler;
	vk.samplers.count++;

	return sampler;
}

void vk_destroy_samplers(void) {
	int i;

	for (i = 0; i < vk.samplers.count; i++) {
		qvkDestroySampler(vk.device, vk.samplers.handle[i], NULL);
		memset(&vk.samplers.def[i], 0x0, sizeof(vk.samplers.def[i]));
		vk.samplers.handle[i] = VK_NULL_HANDLE;
	}

	vk.samplers.count = 0;
}

void vk_update_attachment_descriptors(void) {

	if (vk.color_image_view) {
		VkDescriptorImageInfo info;
		VkWriteDescriptorSet desc;
		Vk_Sampler_Def sd;

		Com_Memset(&sd, 0, sizeof(sd));
		sd.gl_mag_filter = sd.gl_min_filter = vk.blitFilter;
		sd.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sd.max_lod_1_0 = qtrue;
		sd.noAnisotropy = qtrue;

		info.sampler = vk_find_sampler(&sd);
		info.imageView = vk.color_image_view;
		info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		desc.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		desc.dstSet = vk.color_descriptor;
		desc.dstBinding = 0;
		desc.dstArrayElement = 0;
		desc.descriptorCount = 1;
		desc.pNext = NULL;
		desc.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		desc.pImageInfo = &info;
		desc.pBufferInfo = NULL;
		desc.pTexelBufferView = NULL;

		qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);

		// screenmap
		sd.gl_mag_filter = sd.gl_min_filter = GL_LINEAR;
		sd.max_lod_1_0 = qfalse;
		sd.noAnisotropy = qtrue;

		info.sampler = vk_find_sampler(&sd);

		info.imageView = vk.screenMap.color_image_view;
		desc.dstSet = vk.screenMap.color_descriptor;

		qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);

		// bloom images
		if (r_bloom->integer) {
			uint32_t i;
			for (i = 0; i < ARRAY_LEN(vk.bloom_image_descriptor); i++) {
				info.imageView = vk.bloom_image_view[i];
				desc.dstSet = vk.bloom_image_descriptor[i];

				qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
			}
		}

		// Phase 3 shadow / depth-prepass descriptors
		{
			VkSampler nearest_sampler;
			VkDescriptorImageInfo sm_infos[5];
			VkWriteDescriptorSet sm_writes[5];
			VkDescriptorImageInfo blur_infos[2];
			VkWriteDescriptorSet blur_writes[2];
			uint32_t i;
			VkImageView scene_depth_view = vk.msaaActive ? vk.depth_resolve_view : vk.depth_sampler_view;
			VkImageLayout scene_depth_layout =
				vk.msaaActive ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

			sd.gl_mag_filter = sd.gl_min_filter = GL_NEAREST;
			sd.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			sd.max_lod_1_0 = qtrue;
			sd.noAnisotropy = qtrue;
			nearest_sampler = vk_find_sampler(&sd);

			if (vk.msaaActive && vk.depth_resolve_descriptor && vk.depth_sampler_view) {
				info.sampler = nearest_sampler;
				info.imageView = vk.depth_sampler_view;
				info.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
				desc.dstSet = vk.depth_resolve_descriptor;
				qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
			}

			if (vk.shadowmask_descriptor && scene_depth_view && vk.sun_shadow.view[0]) {
				sm_infos[0].sampler = nearest_sampler;
				sm_infos[0].imageView = scene_depth_view;
				sm_infos[0].imageLayout = scene_depth_layout;
				for (i = 0; i < MAX_SHADOW_CASCADES; i++) {
					sm_infos[1 + i].sampler = vk.shadow_sampler;
					sm_infos[1 + i].imageView = vk.sun_shadow.view[i];
					sm_infos[1 + i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				}
				for (i = 0; i < 5; i++) {
					sm_writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
					sm_writes[i].pNext = NULL;
					sm_writes[i].dstSet = vk.shadowmask_descriptor;
					sm_writes[i].dstBinding = i;
					sm_writes[i].dstArrayElement = 0;
					sm_writes[i].descriptorCount = 1;
					sm_writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					sm_writes[i].pImageInfo = &sm_infos[i];
					sm_writes[i].pBufferInfo = NULL;
					sm_writes[i].pTexelBufferView = NULL;
				}
				qvkUpdateDescriptorSets(vk.device, 5, sm_writes, 0, NULL);
			}

			if (scene_depth_view && vk.screen_shadow.view[0] && vk.screen_shadow.view[1]) {
				for (i = 0; i < 2; i++) {
					blur_infos[0].sampler = nearest_sampler;
					blur_infos[0].imageView = vk.screen_shadow.view[i];
					blur_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					blur_infos[1].sampler = nearest_sampler;
					blur_infos[1].imageView = scene_depth_view;
					blur_infos[1].imageLayout = scene_depth_layout;

					blur_writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
					blur_writes[0].pNext = NULL;
					blur_writes[0].dstSet = vk.depthblur_descriptor[i];
					blur_writes[0].dstBinding = 0;
					blur_writes[0].dstArrayElement = 0;
					blur_writes[0].descriptorCount = 1;
					blur_writes[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					blur_writes[0].pImageInfo = &blur_infos[0];
					blur_writes[0].pBufferInfo = NULL;
					blur_writes[0].pTexelBufferView = NULL;

					blur_writes[1] = blur_writes[0];
					blur_writes[1].dstBinding = 1;
					blur_writes[1].pImageInfo = &blur_infos[1];

					qvkUpdateDescriptorSets(vk.device, 2, blur_writes, 0, NULL);
				}
			}

			for (i = 0; i < MAX_DRAWN_PSHADOWS; i++) {
				if (vk.pshadow.descriptor[i] && vk.pshadow.view[i]) {
					info.sampler = nearest_sampler;
					info.imageView = vk.pshadow.view[i];
					info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					desc.dstSet = vk.pshadow.descriptor[i];
					qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
				}
			}

			// Phase 4 descriptors
			{
				VkSampler linear_sampler;
				VkDescriptorImageInfo tm_infos[4];
				VkWriteDescriptorSet tm_writes[4];

				sd.gl_mag_filter = sd.gl_min_filter = GL_LINEAR;
				linear_sampler = vk_find_sampler(&sd);

				if (vk.post_scratch_descriptor && vk.post_scratch_view) {
					info.sampler = linear_sampler;
					info.imageView = vk.post_scratch_view;
					info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					desc.dstSet = vk.post_scratch_descriptor;
					qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
				}

				if (vk.ssao.descriptor && scene_depth_view) {
					info.sampler = nearest_sampler;
					info.imageView = scene_depth_view;
					info.imageLayout = scene_depth_layout;
					desc.dstSet = vk.ssao.descriptor;
					qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
				}

				if (scene_depth_view && vk.ssao.view[0] && vk.ssao.view[1]) {
					for (i = 0; i < 2; i++) {
						blur_infos[0].sampler = nearest_sampler;
						blur_infos[0].imageView = vk.ssao.view[i];
						blur_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						blur_infos[1].sampler = nearest_sampler;
						blur_infos[1].imageView = scene_depth_view;
						blur_infos[1].imageLayout = scene_depth_layout;

						blur_writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						blur_writes[0].pNext = NULL;
						blur_writes[0].dstSet = vk.ssao.blur_descriptor[i];
						blur_writes[0].dstBinding = 0;
						blur_writes[0].dstArrayElement = 0;
						blur_writes[0].descriptorCount = 1;
						blur_writes[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
						blur_writes[0].pImageInfo = &blur_infos[0];
						blur_writes[0].pBufferInfo = NULL;
						blur_writes[0].pTexelBufferView = NULL;

						blur_writes[1] = blur_writes[0];
						blur_writes[1].dstBinding = 1;
						blur_writes[1].pImageInfo = &blur_infos[1];
						qvkUpdateDescriptorSets(vk.device, 2, blur_writes, 0, NULL);
					}
				}

				if (vk.sunrays.extract_descriptor && scene_depth_view) {
					blur_infos[0].sampler = linear_sampler;
					blur_infos[0].imageView = vk.color_image_view;
					blur_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					blur_infos[1].sampler = nearest_sampler;
					blur_infos[1].imageView = scene_depth_view;
					blur_infos[1].imageLayout = scene_depth_layout;

					blur_writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
					blur_writes[0].pNext = NULL;
					blur_writes[0].dstSet = vk.sunrays.extract_descriptor;
					blur_writes[0].dstBinding = 0;
					blur_writes[0].dstArrayElement = 0;
					blur_writes[0].descriptorCount = 1;
					blur_writes[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					blur_writes[0].pImageInfo = &blur_infos[0];
					blur_writes[0].pBufferInfo = NULL;
					blur_writes[0].pTexelBufferView = NULL;

					blur_writes[1] = blur_writes[0];
					blur_writes[1].dstBinding = 1;
					blur_writes[1].pImageInfo = &blur_infos[1];
					qvkUpdateDescriptorSets(vk.device, 2, blur_writes, 0, NULL);
				}

				for (i = 0; i < 2; i++) {
					if (vk.sunrays.blur_descriptor[i] && vk.sunrays.view[i]) {
						info.sampler = linear_sampler;
						info.imageView = vk.sunrays.view[i];
						info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						desc.dstSet = vk.sunrays.blur_descriptor[i];
						qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
					}
				}

				for (i = 0; i < 4; i++) {
					if (vk.exposure.mip_descriptor[i] && vk.exposure.mip_view[i]) {
						info.sampler = linear_sampler;
						info.imageView = vk.exposure.mip_view[i];
						info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
						desc.dstSet = vk.exposure.mip_descriptor[i];
						qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
					}
				}
				if (vk.exposure.mip_descriptor[4] && vk.exposure.target_view) {
					info.sampler = nearest_sampler;
					info.imageView = vk.exposure.target_view;
					info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					desc.dstSet = vk.exposure.mip_descriptor[4];
					qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);
				}

				if (vk.tonemap_descriptor && vk.exposure.calc_view && vk.ssao.view[0] && vk.sunrays.view[0]) {
					tm_infos[0].sampler = linear_sampler;
					tm_infos[0].imageView = vk.color_image_view;
					tm_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					tm_infos[1].sampler = nearest_sampler;
					tm_infos[1].imageView = vk.exposure.calc_view;
					tm_infos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					tm_infos[2].sampler = linear_sampler;
					tm_infos[2].imageView = vk.ssao.view[0];
					tm_infos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					tm_infos[3].sampler = linear_sampler;
					tm_infos[3].imageView = vk.sunrays.view[0];
					tm_infos[3].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

					for (i = 0; i < 4; i++) {
						tm_writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
						tm_writes[i].pNext = NULL;
						tm_writes[i].dstSet = vk.tonemap_descriptor;
						tm_writes[i].dstBinding = i;
						tm_writes[i].dstArrayElement = 0;
						tm_writes[i].descriptorCount = 1;
						tm_writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
						tm_writes[i].pImageInfo = &tm_infos[i];
						tm_writes[i].pBufferInfo = NULL;
						tm_writes[i].pTexelBufferView = NULL;
					}
					qvkUpdateDescriptorSets(vk.device, 4, tm_writes, 0, NULL);
				}
			}
		}
	}
}

void vk_init_descriptors(void) {
	VkDescriptorSetAllocateInfo alloc;
	VkDescriptorBufferInfo info;
	VkWriteDescriptorSet desc;
	uint32_t i;

	alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	alloc.pNext = NULL;
	alloc.descriptorPool = vk.descriptor_pool;
	alloc.descriptorSetCount = 1;
	alloc.pSetLayouts = &vk.set_layout_storage;

	VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.storage.descriptor));

	info.buffer = vk.storage.buffer;
	info.offset = 0;
	info.range = sizeof(uint32_t);

	desc.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	desc.dstSet = vk.storage.descriptor;
	desc.dstBinding = 0;
	desc.dstArrayElement = 0;
	desc.descriptorCount = 1;
	desc.pNext = NULL;
	desc.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
	desc.pImageInfo = NULL;
	desc.pBufferInfo = &info;
	desc.pTexelBufferView = NULL;

	qvkUpdateDescriptorSets(vk.device, 1, &desc, 0, NULL);

	// allocated and update descriptor set
	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		alloc.pNext = NULL;
		alloc.descriptorPool = vk.descriptor_pool;
		alloc.descriptorSetCount = 1;
		alloc.pSetLayouts = &vk.set_layout_uniform;

		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.tess[i].uniform_descriptor));

		vk_update_uniform_descriptor(vk.tess[i].uniform_descriptor, vk.tess[i].vertex_buffer);

		SET_OBJECT_NAME(vk.tess[i].uniform_descriptor, va("uniform descriptor %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_DESCRIPTOR_SET_EXT);

		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.tess[i].shadow_uniform_descriptor));

		vk_update_uniform_descriptor_range(vk.tess[i].shadow_uniform_descriptor, vk.tess[i].vertex_buffer, 352);

		SET_OBJECT_NAME(vk.tess[i].shadow_uniform_descriptor, va("shadow uniform descriptor %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_DESCRIPTOR_SET_EXT);
	}

	if (vk.color_image_view) {
		alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		alloc.pNext = NULL;
		alloc.descriptorPool = vk.descriptor_pool;
		alloc.descriptorSetCount = 1;
		alloc.pSetLayouts = &vk.set_layout_sampler;

		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.color_descriptor));

		if (r_bloom->integer) {
			for (i = 0; i < ARRAY_LEN(vk.bloom_image_descriptor); i++) {
				VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.bloom_image_descriptor[i]));
			}
		}

		alloc.descriptorSetCount = 1;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.screenMap.color_descriptor)); // screenmap

		if (vk.msaaActive) {
			VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.depth_resolve_descriptor));
		}

		for (i = 0; i < MAX_DRAWN_PSHADOWS; i++) {
			VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.pshadow.descriptor[i]));
		}

		alloc.pSetLayouts = &vk.set_layout_shadowmask;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.shadowmask_descriptor));

		alloc.pSetLayouts = &vk.set_layout_depthblur;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.depthblur_descriptor[0]));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.depthblur_descriptor[1]));

		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.ssao.blur_descriptor[0]));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.ssao.blur_descriptor[1]));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.sunrays.extract_descriptor));

		alloc.pSetLayouts = &vk.set_layout_sampler;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.post_scratch_descriptor));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.ssao.descriptor));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.sunrays.blur_descriptor[0]));
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.sunrays.blur_descriptor[1]));
		for (i = 0; i < 5; i++) {
			VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.exposure.mip_descriptor[i]));
		}

		alloc.pSetLayouts = &vk.set_layout_tonemap;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc, &vk.tonemap_descriptor));

		vk_update_attachment_descriptors();
	}
}

static void vk_release_geometry_buffers(void) {
	int i;

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		qvkDestroyBuffer(vk.device, vk.tess[i].vertex_buffer, NULL);
		vk.tess[i].vertex_buffer = VK_NULL_HANDLE;
	}

	qvkFreeMemory(vk.device, vk.geometry_buffer_memory, NULL);
	vk.geometry_buffer_memory = VK_NULL_HANDLE;
}

static void vk_create_geometry_buffers(VkDeviceSize size) {
	VkMemoryRequirements vb_memory_requirements;
	VkMemoryAllocateInfo alloc_info;
	VkBufferCreateInfo desc;
	VkDeviceSize vertex_buffer_offset;
	uint32_t memory_type_bits;
	uint32_t memory_type;
	void *data;
	int i;

	desc.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	desc.queueFamilyIndexCount = 0;
	desc.pQueueFamilyIndices = NULL;

	Com_Memset(&vb_memory_requirements, 0, sizeof(vb_memory_requirements));

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		desc.size = size;
		desc.usage =
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		VK_CHECK(qvkCreateBuffer(vk.device, &desc, NULL, &vk.tess[i].vertex_buffer));

		qvkGetBufferMemoryRequirements(vk.device, vk.tess[i].vertex_buffer, &vb_memory_requirements);
	}

	memory_type_bits = vb_memory_requirements.memoryTypeBits;
	memory_type =
		find_memory_type(memory_type_bits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = vb_memory_requirements.size * NUM_COMMAND_BUFFERS;
	alloc_info.memoryTypeIndex = memory_type;

	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &vk.geometry_buffer_memory));
	VK_CHECK(qvkMapMemory(vk.device, vk.geometry_buffer_memory, 0, VK_WHOLE_SIZE, 0, &data));

	vertex_buffer_offset = 0;

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		qvkBindBufferMemory(vk.device, vk.tess[i].vertex_buffer, vk.geometry_buffer_memory, vertex_buffer_offset);
		vk.tess[i].vertex_buffer_ptr = (byte *)data + vertex_buffer_offset;
		vk.tess[i].vertex_buffer_offset = 0;
		vertex_buffer_offset += vb_memory_requirements.size;

		SET_OBJECT_NAME(vk.tess[i].vertex_buffer, va("geometry buffer %i", i), VK_DEBUG_REPORT_OBJECT_TYPE_BUFFER_EXT);
	}

	SET_OBJECT_NAME(vk.geometry_buffer_memory, "geometry buffer memory", VK_DEBUG_REPORT_OBJECT_TYPE_BUFFER_EXT);

	vk.geometry_buffer_size = vb_memory_requirements.size;

	Com_Memset(&vk.stats, 0, sizeof(vk.stats));
}

static void vk_create_storage_buffer(uint32_t size) {
	VkMemoryRequirements memory_requirements;
	VkMemoryAllocateInfo alloc_info;
	VkBufferCreateInfo desc;
	uint32_t memory_type_bits;
	uint32_t memory_type;

	desc.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	desc.queueFamilyIndexCount = 0;
	desc.pQueueFamilyIndices = NULL;

	Com_Memset(&memory_requirements, 0, sizeof(memory_requirements));

	desc.size = size;
	desc.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	VK_CHECK(qvkCreateBuffer(vk.device, &desc, NULL, &vk.storage.buffer));

	qvkGetBufferMemoryRequirements(vk.device, vk.storage.buffer, &memory_requirements);

	memory_type_bits = memory_requirements.memoryTypeBits;
	memory_type =
		find_memory_type(memory_type_bits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = memory_requirements.size;
	alloc_info.memoryTypeIndex = memory_type;

	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &vk.storage.memory));
	VK_CHECK(qvkMapMemory(vk.device, vk.storage.memory, 0, VK_WHOLE_SIZE, 0, (void **)&vk.storage.buffer_ptr));

	Com_Memset(vk.storage.buffer_ptr, 0, memory_requirements.size);

	qvkBindBufferMemory(vk.device, vk.storage.buffer, vk.storage.memory, 0);

	SET_OBJECT_NAME(vk.storage.buffer, "storage buffer", VK_DEBUG_REPORT_OBJECT_TYPE_BUFFER_EXT);
	SET_OBJECT_NAME(vk.storage.descriptor, "storage buffer", VK_DEBUG_REPORT_OBJECT_TYPE_DESCRIPTOR_SET_EXT);
	SET_OBJECT_NAME(vk.storage.memory, "storage buffer memory", VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_MEMORY_EXT);
}

#ifdef USE_VBO
static void vk_release_vbo(void) {
	if (vk.vbo.vertex_buffer)
		qvkDestroyBuffer(vk.device, vk.vbo.vertex_buffer, NULL);
	vk.vbo.vertex_buffer = VK_NULL_HANDLE;

	if (vk.vbo.buffer_memory)
		qvkFreeMemory(vk.device, vk.vbo.buffer_memory, NULL);
	vk.vbo.buffer_memory = VK_NULL_HANDLE;
}

qboolean vk_alloc_vbo(const byte *vbo_data, int vbo_size) {
	VkMemoryRequirements vb_mem_reqs;
	VkMemoryAllocateInfo alloc_info;
	VkBufferCreateInfo desc;
	VkDeviceSize vertex_buffer_offset;
	VkDeviceSize allocationSize;
	uint32_t memory_type_bits;
	VkCommandBuffer command_buffer;
	VkBufferCopy copyRegion[1];
	VkDeviceSize uploadDone;

	vk_release_vbo();

	desc.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	desc.queueFamilyIndexCount = 0;
	desc.pQueueFamilyIndices = NULL;

	// device-local buffer
	desc.size = vbo_size;
	desc.usage =
		VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
	VK_CHECK(qvkCreateBuffer(vk.device, &desc, NULL, &vk.vbo.vertex_buffer));

	// memory requirements
	qvkGetBufferMemoryRequirements(vk.device, vk.vbo.vertex_buffer, &vb_mem_reqs);
	vertex_buffer_offset = 0;
	allocationSize = vertex_buffer_offset + vb_mem_reqs.size;
	memory_type_bits = vb_mem_reqs.memoryTypeBits;

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = allocationSize;
	alloc_info.memoryTypeIndex = find_memory_type(memory_type_bits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &vk.vbo.buffer_memory));
	qvkBindBufferMemory(vk.device, vk.vbo.vertex_buffer, vk.vbo.buffer_memory, vertex_buffer_offset);

	// staging buffers

#ifdef USE_UPLOAD_QUEUE
	vk_flush_staging_buffer(qfalse);
#endif
	// utilize existing staging buffer
	uploadDone = 0;
	while (uploadDone < vbo_size) {
		VkDeviceSize uploadSize = vk.staging_buffer.size;
		if (uploadDone + uploadSize > vbo_size) {
			uploadSize = vbo_size - uploadDone;
		}
		memcpy(vk.staging_buffer.ptr + 0, vbo_data + uploadDone, uploadSize);
		command_buffer = begin_command_buffer();
		copyRegion[0].srcOffset = 0;
		copyRegion[0].dstOffset = uploadDone;
		copyRegion[0].size = uploadSize;
		qvkCmdCopyBuffer(command_buffer, vk.staging_buffer.handle, vk.vbo.vertex_buffer, 1, &copyRegion[0]);
		end_command_buffer(command_buffer, __func__);
		uploadDone += uploadSize;
	}

	SET_OBJECT_NAME(vk.vbo.vertex_buffer, "static VBO", VK_DEBUG_REPORT_OBJECT_TYPE_BUFFER_EXT);
	SET_OBJECT_NAME(vk.vbo.buffer_memory, "static VBO memory", VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_MEMORY_EXT);

	return qtrue;
}
#endif

#include "shader_data.h"
#define SHADER_MODULE(name) SHADER_MODULE(name, sizeof(name))

static void vk_create_shader_modules(void) {
	int i, j, k, l;

	vk.modules.vert.gen[0][0][0][0] = SHADER_MODULE(vert_tx0);
	vk.modules.vert.gen[0][0][0][1] = SHADER_MODULE(vert_tx0_fog);
	vk.modules.vert.gen[0][0][1][0] = SHADER_MODULE(vert_tx0_env);
	vk.modules.vert.gen[0][0][1][1] = SHADER_MODULE(vert_tx0_env_fog);

	vk.modules.vert.gen[1][0][0][0] = SHADER_MODULE(vert_tx1);
	vk.modules.vert.gen[1][0][0][1] = SHADER_MODULE(vert_tx1_fog);
	vk.modules.vert.gen[1][0][1][0] = SHADER_MODULE(vert_tx1_env);
	vk.modules.vert.gen[1][0][1][1] = SHADER_MODULE(vert_tx1_env_fog);

	vk.modules.vert.gen[1][1][0][0] = SHADER_MODULE(vert_tx1_cl);
	vk.modules.vert.gen[1][1][0][1] = SHADER_MODULE(vert_tx1_cl_fog);
	vk.modules.vert.gen[1][1][1][0] = SHADER_MODULE(vert_tx1_cl_env);
	vk.modules.vert.gen[1][1][1][1] = SHADER_MODULE(vert_tx1_cl_env_fog);

	vk.modules.vert.gen[2][0][0][0] = SHADER_MODULE(vert_tx2);
	vk.modules.vert.gen[2][0][0][1] = SHADER_MODULE(vert_tx2_fog);
	vk.modules.vert.gen[2][0][1][0] = SHADER_MODULE(vert_tx2_env);
	vk.modules.vert.gen[2][0][1][1] = SHADER_MODULE(vert_tx2_env_fog);

	vk.modules.vert.gen[2][1][0][0] = SHADER_MODULE(vert_tx2_cl);
	vk.modules.vert.gen[2][1][0][1] = SHADER_MODULE(vert_tx2_cl_fog);
	vk.modules.vert.gen[2][1][1][0] = SHADER_MODULE(vert_tx2_cl_env);
	vk.modules.vert.gen[2][1][1][1] = SHADER_MODULE(vert_tx2_cl_env_fog);

	for (i = 0; i < 3; i++) {
		const char *tx[] = {"single", "double", "triple"};
		const char *cl[] = {"", "+cl"};
		const char *env[] = {"", "+env"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				for (l = 0; l < 2; l++) {
					const char *s = va("%s-texture%s%s%s vertex module", tx[i], cl[j], env[k], fog[l]);
					SET_OBJECT_NAME(vk.modules.vert.gen[i][j][k][l], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
				}
			}
		}
	}

	// specialized depth-fragment shader
	vk.modules.frag.gen0_df = SHADER_MODULE(frag_tx0_df);
	SET_OBJECT_NAME(vk.modules.frag.gen0_df, "single-texture df fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	// fixed-color (1.0) shader modules
	vk.modules.vert.ident1[0][0][0] = SHADER_MODULE(vert_tx0_ident1);
	vk.modules.vert.ident1[0][0][1] = SHADER_MODULE(vert_tx0_ident1_fog);
	vk.modules.vert.ident1[0][1][0] = SHADER_MODULE(vert_tx0_ident1_env);
	vk.modules.vert.ident1[0][1][1] = SHADER_MODULE(vert_tx0_ident1_env_fog);
	vk.modules.vert.ident1[1][0][0] = SHADER_MODULE(vert_tx1_ident1);
	vk.modules.vert.ident1[1][0][1] = SHADER_MODULE(vert_tx1_ident1_fog);
	vk.modules.vert.ident1[1][1][0] = SHADER_MODULE(vert_tx1_ident1_env);
	vk.modules.vert.ident1[1][1][1] = SHADER_MODULE(vert_tx1_ident1_env_fog);
	for (i = 0; i < 2; i++) {
		const char *tx[] = {"single", "double"};
		const char *env[] = {"", "+env"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				const char *s = va("%s-texture identity%s%s vertex module", tx[i], env[j], fog[k]);
				SET_OBJECT_NAME(vk.modules.vert.ident1[i][j][k], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
			}
		}
	}

	vk.modules.frag.ident1[0][0] = SHADER_MODULE(frag_tx0_ident1);
	vk.modules.frag.ident1[0][1] = SHADER_MODULE(frag_tx0_ident1_fog);
	vk.modules.frag.ident1[1][0] = SHADER_MODULE(frag_tx1_ident1);
	vk.modules.frag.ident1[1][1] = SHADER_MODULE(frag_tx1_ident1_fog);
	for (i = 0; i < 2; i++) {
		const char *tx[] = {"single", "double"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			const char *s = va("%s-texture identity%s fragment module", tx[i], fog[j]);
			SET_OBJECT_NAME(vk.modules.frag.ident1[i][j], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
		}
	}

	vk.modules.vert.fixed[0][0][0] = SHADER_MODULE(vert_tx0_fixed);
	vk.modules.vert.fixed[0][0][1] = SHADER_MODULE(vert_tx0_fixed_fog);
	vk.modules.vert.fixed[0][1][0] = SHADER_MODULE(vert_tx0_fixed_env);
	vk.modules.vert.fixed[0][1][1] = SHADER_MODULE(vert_tx0_fixed_env_fog);
	vk.modules.vert.fixed[1][0][0] = SHADER_MODULE(vert_tx1_fixed);
	vk.modules.vert.fixed[1][0][1] = SHADER_MODULE(vert_tx1_fixed_fog);
	vk.modules.vert.fixed[1][1][0] = SHADER_MODULE(vert_tx1_fixed_env);
	vk.modules.vert.fixed[1][1][1] = SHADER_MODULE(vert_tx1_fixed_env_fog);
	for (i = 0; i < 2; i++) {
		const char *tx[] = {"single", "double"};
		const char *env[] = {"", "+env"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				const char *s = va("%s-texture fixed-color%s%s vertex module", tx[i], env[j], fog[k]);
				SET_OBJECT_NAME(vk.modules.vert.fixed[i][j][k], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
			}
		}
	}

	vk.modules.frag.fixed[0][0] = SHADER_MODULE(frag_tx0_fixed);
	vk.modules.frag.fixed[0][1] = SHADER_MODULE(frag_tx0_fixed_fog);
	vk.modules.frag.fixed[1][0] = SHADER_MODULE(frag_tx1_fixed);
	vk.modules.frag.fixed[1][1] = SHADER_MODULE(frag_tx1_fixed_fog);
	for (i = 0; i < 2; i++) {
		const char *tx[] = {"single", "double"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			const char *s = va("%s-texture fixed-color%s fragment module", tx[i], fog[j]);
			SET_OBJECT_NAME(vk.modules.frag.fixed[i][j], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
		}
	}

	vk.modules.frag.ent[0][0] = SHADER_MODULE(frag_tx0_ent);
	vk.modules.frag.ent[0][1] = SHADER_MODULE(frag_tx0_ent_fog);
	// vk.modules.frag.ent[1][0] = SHADER_MODULE( frag_tx1_ent );
	// vk.modules.frag.ent[1][1] = SHADER_MODULE( frag_tx1_ent_fog );
	for (i = 0; i < 1; i++) {
		const char *tx[] = {"single" /*, "double" */};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			const char *s = va("%s-texture entity-color%s fragment module", tx[i], fog[j]);
			SET_OBJECT_NAME(vk.modules.frag.ent[i][j], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
		}
	}

	vk.modules.frag.gen[0][0][0] = SHADER_MODULE(frag_tx0);
	vk.modules.frag.gen[0][0][1] = SHADER_MODULE(frag_tx0_fog);

	vk.modules.frag.gen[1][0][0] = SHADER_MODULE(frag_tx1);
	vk.modules.frag.gen[1][0][1] = SHADER_MODULE(frag_tx1_fog);

	vk.modules.frag.gen[1][1][0] = SHADER_MODULE(frag_tx1_cl);
	vk.modules.frag.gen[1][1][1] = SHADER_MODULE(frag_tx1_cl_fog);

	vk.modules.frag.gen[2][0][0] = SHADER_MODULE(frag_tx2);
	vk.modules.frag.gen[2][0][1] = SHADER_MODULE(frag_tx2_fog);

	vk.modules.frag.gen[2][1][0] = SHADER_MODULE(frag_tx2_cl);
	vk.modules.frag.gen[2][1][1] = SHADER_MODULE(frag_tx2_cl_fog);

	for (i = 0; i < 3; i++) {
		const char *tx[] = {"single", "double", "triple"};
		const char *cl[] = {"", "+cl"};
		const char *fog[] = {"", "+fog"};
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				const char *s = va("%s-texture%s%s fragment module", tx[i], cl[j], fog[k]);
				SET_OBJECT_NAME(vk.modules.frag.gen[i][j][k], s, VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
			}
		}
	}

	vk.modules.vert.light[0] = SHADER_MODULE(vert_light);
	vk.modules.vert.light[1] = SHADER_MODULE(vert_light_fog);
	SET_OBJECT_NAME(vk.modules.vert.light[0], "light vertex module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.vert.light[1], "light fog vertex module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.frag.light[0][0] = SHADER_MODULE(frag_light);
	vk.modules.frag.light[0][1] = SHADER_MODULE(frag_light_fog);
	vk.modules.frag.light[1][0] = SHADER_MODULE(frag_light_line);
	vk.modules.frag.light[1][1] = SHADER_MODULE(frag_light_line_fog);
	SET_OBJECT_NAME(vk.modules.frag.light[0][0], "light fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light[0][1], "light fog fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light[1][0], "linear light fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light[1][1], "linear light fog fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.vert.lightall[0] = SHADER_MODULE(vert_lightall);
	vk.modules.vert.lightall[1] = SHADER_MODULE(vert_lightall_fog);
	vk.modules.frag.lightall[0] = SHADER_MODULE(frag_lightall);
	vk.modules.frag.lightall[1] = SHADER_MODULE(frag_lightall_fog);
	vk.modules.vert.light_mat[0] = SHADER_MODULE(vert_light_mat);
	vk.modules.vert.light_mat[1] = SHADER_MODULE(vert_light_mat_fog);
	vk.modules.frag.light_mat[0][0] = SHADER_MODULE(frag_light_mat);
	vk.modules.frag.light_mat[0][1] = SHADER_MODULE(frag_light_mat_fog);
	vk.modules.frag.light_mat[1][0] = SHADER_MODULE(frag_light_mat_line);
	vk.modules.frag.light_mat[1][1] = SHADER_MODULE(frag_light_mat_line_fog);
	SET_OBJECT_NAME(vk.modules.vert.lightall[0], "lightall vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.vert.lightall[1], "lightall fog vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.lightall[0], "lightall fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.lightall[1], "lightall fog fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.vert.light_mat[0], "light material vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.vert.light_mat[1], "light material fog vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light_mat[0][0], "light material fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light_mat[0][1], "light material fog fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light_mat[1][0], "linear light material fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.frag.light_mat[1][1], "linear light material fog fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.color_fs = SHADER_MODULE(color_frag_spv);
	vk.modules.color_vs = SHADER_MODULE(color_vert_spv);

	SET_OBJECT_NAME(vk.modules.color_vs, "single-color vertex module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.color_fs, "single-color fragment module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.fog_vs = SHADER_MODULE(fog_vert_spv);
	vk.modules.fog_fs = SHADER_MODULE(fog_frag_spv);

	SET_OBJECT_NAME(vk.modules.fog_vs, "fog-only vertex module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.fog_fs, "fog-only fragment module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.dot_vs = SHADER_MODULE(dot_vert_spv);
	vk.modules.dot_fs = SHADER_MODULE(dot_frag_spv);

	SET_OBJECT_NAME(vk.modules.dot_vs, "dot vertex module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.dot_fs, "dot fragment module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.bloom_fs = SHADER_MODULE(bloom_frag_spv);
	vk.modules.blur_fs = SHADER_MODULE(blur_frag_spv);
	vk.modules.blend_fs = SHADER_MODULE(blend_frag_spv);

	SET_OBJECT_NAME(vk.modules.bloom_fs, "bloom extraction fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.blur_fs, "gaussian blur fragment module", VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.blend_fs, "final bloom blend fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.gamma_fs = SHADER_MODULE(gamma_frag_spv);
	vk.modules.gamma_vs = SHADER_MODULE(gamma_vert_spv);

	SET_OBJECT_NAME(vk.modules.gamma_fs, "gamma post-processing fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.gamma_vs, "gamma post-processing vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.shadowfill_vs = SHADER_MODULE(vert_shadowfill);
	vk.modules.shadowfill_fs = SHADER_MODULE(frag_shadowfill);
	vk.modules.shadowfill_atest_vs = SHADER_MODULE(vert_shadowfill_atest);
	vk.modules.shadowfill_atest_fs = SHADER_MODULE(frag_shadowfill_atest);
	vk.modules.depth_resolve_fs = SHADER_MODULE(frag_depth_resolve);
	vk.modules.shadowmask_fs = SHADER_MODULE(frag_shadowmask);
	vk.modules.depthblur_h_fs = SHADER_MODULE(frag_depthblur_h);
	vk.modules.depthblur_v_fs = SHADER_MODULE(frag_depthblur_v);
	vk.modules.pshadow_vs = SHADER_MODULE(vert_pshadow);
	vk.modules.pshadow_fs = SHADER_MODULE(frag_pshadow);

	SET_OBJECT_NAME(vk.modules.shadowfill_vs, "shadowfill vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.shadowfill_fs, "shadowfill fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.shadowfill_atest_vs, "shadowfill atest vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.shadowfill_atest_fs, "shadowfill atest fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.depth_resolve_fs, "depth resolve fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.shadowmask_fs, "shadowmask fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.depthblur_h_fs, "depthblur horizontal fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.depthblur_v_fs, "depthblur vertical fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.pshadow_vs, "pshadow vertex module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);
	SET_OBJECT_NAME(vk.modules.pshadow_fs, "pshadow fragment module",
					VK_DEBUG_REPORT_OBJECT_TYPE_SHADER_MODULE_EXT);

	vk.modules.ssao_fs = SHADER_MODULE(frag_ssao);
	vk.modules.sunrays_extract_fs = SHADER_MODULE(frag_sunrays_extract);
	vk.modules.sunrays_blur_fs = SHADER_MODULE(frag_sunrays_blur);
	vk.modules.calclevels_first_fs = SHADER_MODULE(frag_calclevels_first);
	vk.modules.calclevels_down_fs = SHADER_MODULE(frag_calclevels_down);
	vk.modules.tonemap_fs = SHADER_MODULE(frag_tonemap);
	vk.modules.post_copy_fs = SHADER_MODULE(frag_post_copy);
}

static void vk_alloc_persistent_pipelines(void) {
	unsigned int state_bits;
	Vk_Pipeline_Def def;

	// skybox
	{
		Com_Memset(&def, 0, sizeof(def));
		def.shader_type = TYPE_SIGNLE_TEXTURE_FIXED_COLOR;
		def.color.rgb = tr.identityLightByte;
		def.color.alpha = tr.identityLightByte;
		def.face_culling = CT_FRONT_SIDED;
		def.polygon_offset = qfalse;
		def.mirror = qfalse;
		vk.skybox_pipeline = vk_find_pipeline_ext(0, &def, qtrue);
	}

	// stencil shadows
	{
		cullType_t cull_types[2] = {CT_FRONT_SIDED, CT_BACK_SIDED};
		qboolean mirror_flags[2] = {qfalse, qtrue};
		int i, j;

		Com_Memset(&def, 0, sizeof(def));
		def.polygon_offset = qfalse;
		def.state_bits = 0;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.shadow_phase = SHADOW_EDGES;

		for (i = 0; i < 2; i++) {
			def.face_culling = cull_types[i];
			for (j = 0; j < 2; j++) {
				def.mirror = mirror_flags[j];
				vk.shadow_volume_pipelines[i][j] = vk_find_pipeline_ext(0, &def, r_shadows->integer ? qtrue : qfalse);
			}
		}
	}
	{
		Com_Memset(&def, 0, sizeof(def));
		def.face_culling = CT_FRONT_SIDED;
		def.polygon_offset = qfalse;
		def.state_bits = GLS_DEPTHMASK_TRUE | GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.mirror = qfalse;
		def.shadow_phase = SHADOW_FS_QUAD;
		def.primitives = TRIANGLE_STRIP;
		vk.shadow_finish_pipeline = vk_find_pipeline_ext(0, &def, r_shadows->integer ? qtrue : qfalse);
	}

	// fog and dlights
	{
		unsigned int fog_state_bits[2] = {
			GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA | GLS_DEPTHFUNC_EQUAL, // fogPass == FP_EQUAL
			GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA						 // fogPass == FP_LE
		};
		unsigned int dlight_state_bits[2] = {
			GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ONE | GLS_DEPTHFUNC_EQUAL, // modulated
			GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE | GLS_DEPTHFUNC_EQUAL		 // additive
		};
		qboolean polygon_offset[2] = {qfalse, qtrue};
		int i, j, k;
#ifdef USE_PMLIGHT
		int l;
#endif

		Com_Memset(&def, 0, sizeof(def));
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.mirror = qfalse;

		for (i = 0; i < 2; i++) {
			unsigned fog_state = fog_state_bits[i];
			unsigned dlight_state = dlight_state_bits[i];

			for (j = 0; j < 3; j++) {
				def.face_culling = j; // cullType_t value

				for (k = 0; k < 2; k++) {
					def.polygon_offset = polygon_offset[k];
#ifdef USE_FOG_ONLY
					def.shader_type = TYPE_FOG_ONLY;
#else
					def.shader_type = TYPE_SIGNLE_TEXTURE;
#endif
					def.state_bits = fog_state;
					vk.fog_pipelines[i][j][k] = vk_find_pipeline_ext(0, &def, qtrue);

					def.shader_type = TYPE_SIGNLE_TEXTURE;
					def.state_bits = dlight_state;
#ifdef USE_LEGACY_DLIGHTS
#ifdef USE_PMLIGHT
					vk.dlight_pipelines[i][j][k] =
						vk_find_pipeline_ext(0, &def, r_dlightMode->integer == 0 ? qtrue : qfalse);
#else
					vk.dlight_pipelines[i][j][k] = vk_find_pipeline_ext(0, &def, qtrue);
#endif
#endif
				}
			}
		}

#ifdef USE_PMLIGHT
		def.state_bits = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE | GLS_DEPTHFUNC_EQUAL;
		// def.shader_type = TYPE_SIGNLE_TEXTURE_LIGHTING;
		for (i = 0; i < 3; i++) { // cullType
			def.face_culling = i;
			for (j = 0; j < 2; j++) { // polygonOffset
				def.polygon_offset = polygon_offset[j];
				for (k = 0; k < 2; k++) {
					def.fog_stage = k; // fogStage
					for (l = 0; l < 2; l++) {
						def.abs_light = l;
						def.shader_type = TYPE_SIGNLE_TEXTURE_LIGHTING;
						vk.dlight_pipelines_x[i][j][k][l] = vk_find_pipeline_ext(0, &def, qfalse);
						def.shader_type = TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR;
						vk.dlight1_pipelines_x[i][j][k][l] = vk_find_pipeline_ext(0, &def, qfalse);
					}
				}
			}
		}
#endif // USE_PMLIGHT
	}

	// RT_BEAM surface
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE;
		def.face_culling = CT_FRONT_SIDED;
		def.primitives = TRIANGLE_STRIP;
		vk.surface_beam_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
	}

	// axis for missing models
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_DEFAULT;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.face_culling = CT_TWO_SIDED;
		def.primitives = LINE_LIST;
		if (vk.wideLines)
			def.line_width = 3;
		vk.surface_axis_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
	}

	// flare visibility test dot
	if (vk.fragmentStores) {
		Com_Memset(&def, 0, sizeof(def));
		// def.state_bits = GLS_DEFAULT;
		def.face_culling = CT_TWO_SIDED;
		def.shader_type = TYPE_DOT;
		def.primitives = POINT_LIST;
		vk.dot_pipeline = vk_find_pipeline_ext(0, &def, qtrue);
	}

	// DrawTris()
	if (vk.fillModeNonSolid) {
		state_bits = GLS_POLYMODE_LINE | GLS_DEPTHMASK_TRUE;
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_WHITE;
			def.face_culling = CT_FRONT_SIDED;
			vk.tris_debug_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_WHITE;
			def.face_culling = CT_BACK_SIDED;
			vk.tris_mirror_debug_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_GREEN;
			def.face_culling = CT_FRONT_SIDED;
			vk.tris_debug_green_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_GREEN;
			def.face_culling = CT_BACK_SIDED;
			vk.tris_mirror_debug_green_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_RED;
			def.face_culling = CT_FRONT_SIDED;
			vk.tris_debug_red_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
		{
			Com_Memset(&def, 0, sizeof(def));
			def.state_bits = state_bits;
			def.shader_type = TYPE_COLOR_RED;
			def.face_culling = CT_BACK_SIDED;
			vk.tris_mirror_debug_red_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
	}

	// DrawNormals()
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_DEPTHMASK_TRUE;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.primitives = LINE_LIST;
		vk.normals_debug_pipeline = vk_find_pipeline_ext(0, &def, qfalse);
	}

	// RB_DebugPolygon()
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_DEPTHMASK_TRUE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		vk.surface_debug_pipeline_solid = vk_find_pipeline_ext(0, &def, qfalse);
	}
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_POLYMODE_LINE | GLS_DEPTHMASK_TRUE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.primitives = LINE_LIST;
		vk.surface_debug_pipeline_outline = vk_find_pipeline_ext(0, &def, qfalse);
	}

	// RB_ShowImages
	{
		Com_Memset(&def, 0, sizeof(def));
		def.state_bits = GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA;
		def.shader_type = TYPE_SIGNLE_TEXTURE;
		def.primitives = TRIANGLE_STRIP;
		vk.images_debug_pipeline = vk_find_pipeline_ext(0, &def, qfalse);

		def.state_bits = GLS_DEPTHTEST_DISABLE;
		def.shader_type = TYPE_COLOR_BLACK;
		def.primitives = TRIANGLE_STRIP;
		vk.images_debug_pipeline2 = vk_find_pipeline_ext(0, &def, qfalse);
	}
}

void vk_create_blur_pipeline(uint32_t index, uint32_t width, uint32_t height, qboolean horizontal_pass);
static void vk_create_shadow_pipelines(void);
static void vk_create_phase4_pipelines(void);

void vk_update_post_process_pipelines(void) {
	if (vk.fboActive) {
		// update gamma shader
		vk_create_post_process_pipeline(0, 0, 0);
		if (vk.capture.image) {
			// update capture pipeline
			vk_create_post_process_pipeline(3, gls.captureWidth, gls.captureHeight);
		}
		if (r_bloom->integer) {
			// update bloom shaders
			uint32_t width = gls.captureWidth;
			uint32_t height = gls.captureHeight;
			uint32_t i;

			vk_create_post_process_pipeline(1, width, height); // bloom extraction

			for (i = 0; i < ARRAY_LEN(vk.blur_pipeline); i += 2) {
				width /= 2;
				height /= 2;
				vk_create_blur_pipeline(i + 0, width, height, qtrue);  // horizontal
				vk_create_blur_pipeline(i + 1, width, height, qfalse); // vertical
			}

			vk_create_post_process_pipeline(2, glConfig.vidWidth, glConfig.vidHeight); // bloom blending
		}
		vk_create_shadow_pipelines();
		vk_create_phase4_pipelines();
	}
}

typedef struct vk_attach_desc_s {
	VkImage descriptor;
	VkImageView *image_view;
	VkImageUsageFlags usage;
	VkMemoryRequirements reqs;
	uint32_t memoryTypeIndex;
	VkDeviceSize memory_offset;
	// for layout transition:
	VkImageAspectFlags aspect_flags;
	VkImageLayout image_layout;
	VkFormat image_format;
} vk_attach_desc_t;

static vk_attach_desc_t attachments[MAX_ATTACHMENTS_IN_POOL];
static uint32_t num_attachments = 0;

static void vk_clear_attachment_pool(void) {
	num_attachments = 0;
}

static void vk_alloc_attachments(void) {
	VkImageViewCreateInfo view_desc;
	VkMemoryDedicatedAllocateInfoKHR alloc_info2;
	VkMemoryAllocateInfo alloc_info;
	VkCommandBuffer command_buffer;
	VkDeviceMemory memory;
	VkDeviceSize offset;
	uint32_t memoryTypeBits;
	uint32_t memoryTypeIndex;
	uint32_t i;

	if (num_attachments == 0) {
		return;
	}

	if (vk.image_memory_count >= ARRAY_LEN(vk.image_memory)) {
		ri.Error(ERR_DROP, "vk.image_memory_count == %i", (int)ARRAY_LEN(vk.image_memory));
	}

	memoryTypeBits = ~0U;
	offset = 0;

	for (i = 0; i < num_attachments; i++) {
#ifdef MIN_IMAGE_ALIGN
		VkDeviceSize alignment = MAX(attachments[i].reqs.alignment, MIN_IMAGE_ALIGN);
#else
		VkDeviceSize alignment = attachments[i].reqs.alignment;
#endif
		memoryTypeBits &= attachments[i].reqs.memoryTypeBits;
		offset = PAD(offset, alignment);
		attachments[i].memory_offset = offset;
		offset += attachments[i].reqs.size;
#ifdef _DEBUG
		ri.Printf(PRINT_ALL, S_COLOR_CYAN "[%i] type %i, size %i, align %i\n", i, attachments[i].reqs.memoryTypeBits,
				  (int)attachments[i].reqs.size, (int)attachments[i].reqs.alignment);
#endif
	}

	if (num_attachments == 1 && attachments[0].usage & VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT) {
		// try lazy memory
		memoryTypeIndex = find_memory_type2(
			memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT, NULL);
		if (memoryTypeIndex == ~0U) {
			memoryTypeIndex = find_memory_type(memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		}
	} else {
		memoryTypeIndex = find_memory_type(memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	}

#ifdef _DEBUG
	ri.Printf(PRINT_ALL, "memory type bits: %04x\n", memoryTypeBits);
	ri.Printf(PRINT_ALL, "memory type index: %04x\n", memoryTypeIndex);
	ri.Printf(PRINT_ALL, "total size: %i\n", (int)offset);
#endif

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = offset;
	alloc_info.memoryTypeIndex = memoryTypeIndex;

	if (num_attachments == 1) {
		if (vk.dedicatedAllocation) {
			Com_Memset(&alloc_info2, 0, sizeof(alloc_info2));
			alloc_info2.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO_KHR;
			alloc_info2.image = attachments[0].descriptor;
			alloc_info.pNext = &alloc_info2;
		}
	}

	// allocate and bind memory
	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &memory));

	vk.image_memory[vk.image_memory_count++] = memory;

	for (i = 0; i < num_attachments; i++) {

		VK_CHECK(qvkBindImageMemory(vk.device, attachments[i].descriptor, memory, attachments[i].memory_offset));

		// create color image view
		view_desc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		view_desc.pNext = NULL;
		view_desc.flags = 0;
		view_desc.image = attachments[i].descriptor;
		view_desc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view_desc.format = attachments[i].image_format;
		view_desc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.subresourceRange.aspectMask = attachments[i].aspect_flags;
		view_desc.subresourceRange.baseMipLevel = 0;
		view_desc.subresourceRange.levelCount = 1;
		view_desc.subresourceRange.baseArrayLayer = 0;
		view_desc.subresourceRange.layerCount = 1;

		VK_CHECK(qvkCreateImageView(vk.device, &view_desc, NULL, attachments[i].image_view));
	}

	// perform layout transition
	command_buffer = begin_command_buffer();
	for (i = 0; i < num_attachments; i++) {
		record_image_layout_transition(command_buffer, attachments[i].descriptor, attachments[i].aspect_flags,
									   VK_IMAGE_LAYOUT_UNDEFINED, // old_layout
									   attachments[i].image_layout, 0, 0);
	}
	end_command_buffer(command_buffer, __func__);

	num_attachments = 0;
}

static void vk_add_attachment_desc(VkImage desc, VkImageView *image_view, VkImageUsageFlags usage,
								   VkMemoryRequirements *reqs, VkFormat image_format, VkImageAspectFlags aspect_flags,
								   VkImageLayout image_layout) {
	if (num_attachments >= ARRAY_LEN(attachments)) {
		ri.Error(ERR_FATAL, "Attachments array overflow");
	} else {
		attachments[num_attachments].descriptor = desc;
		attachments[num_attachments].image_view = image_view;
		attachments[num_attachments].usage = usage;
		attachments[num_attachments].reqs = *reqs;
		attachments[num_attachments].aspect_flags = aspect_flags;
		attachments[num_attachments].image_layout = image_layout;
		attachments[num_attachments].image_format = image_format;
		attachments[num_attachments].memory_offset = 0;
		num_attachments++;
	}
}

static void vk_get_image_memory_erquirements(VkImage image, VkMemoryRequirements *memory_requirements) {
	if (vk.dedicatedAllocation) {
		VkMemoryRequirements2KHR memory_requirements2;
		VkImageMemoryRequirementsInfo2KHR image_requirements2;
		VkMemoryDedicatedRequirementsKHR mem_req2;

		Com_Memset(&mem_req2, 0, sizeof(mem_req2));
		mem_req2.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS_KHR;

		image_requirements2.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2_KHR;
		image_requirements2.image = image;
		image_requirements2.pNext = NULL;

		Com_Memset(&memory_requirements2, 0, sizeof(memory_requirements2));
		memory_requirements2.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2_KHR;
		memory_requirements2.pNext = &mem_req2;

		qvkGetImageMemoryRequirements2KHR(vk.device, &image_requirements2, &memory_requirements2);

		*memory_requirements = memory_requirements2.memoryRequirements;
	} else {
		qvkGetImageMemoryRequirements(vk.device, image, memory_requirements);
	}
}

static void create_color_attachment(uint32_t width, uint32_t height, VkSampleCountFlagBits samples, VkFormat format,
									VkImageUsageFlags usage, VkImage *image, VkImageView *image_view,
									VkImageLayout image_layout, qboolean multisample) {
	VkImageCreateInfo create_desc;
	VkMemoryRequirements memory_requirements;

	if (multisample && !(usage & VK_IMAGE_USAGE_SAMPLED_BIT))
		usage |= VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;

	// create color image
	create_desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	create_desc.pNext = NULL;
	create_desc.flags = 0;
	create_desc.imageType = VK_IMAGE_TYPE_2D;
	create_desc.format = format;
	create_desc.extent.width = width;
	create_desc.extent.height = height;
	create_desc.extent.depth = 1;
	create_desc.mipLevels = 1;
	create_desc.arrayLayers = 1;
	create_desc.samples = samples;
	create_desc.tiling = VK_IMAGE_TILING_OPTIMAL;
	create_desc.usage = usage;
	create_desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	create_desc.queueFamilyIndexCount = 0;
	create_desc.pQueueFamilyIndices = NULL;
	create_desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VK_CHECK(qvkCreateImage(vk.device, &create_desc, NULL, image));

	vk_get_image_memory_erquirements(*image, &memory_requirements);

	vk_add_attachment_desc(*image, image_view, usage, &memory_requirements, format, VK_IMAGE_ASPECT_COLOR_BIT,
						   image_layout);
}

static void create_depth_attachment_ex(uint32_t width, uint32_t height, VkSampleCountFlagBits samples, VkFormat format,
									   VkImageLayout initial_layout, VkImage *image, VkImageView *image_view,
									   qboolean allowTransient, qboolean allowSampled, qboolean depthOnlyAspect) {
	VkImageCreateInfo create_desc;
	VkMemoryRequirements memory_requirements;
	VkImageAspectFlags image_aspect_flags;

	// create depth image
	create_desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	create_desc.pNext = NULL;
	create_desc.flags = 0;
	create_desc.imageType = VK_IMAGE_TYPE_2D;
	create_desc.format = format;
	create_desc.extent.width = width;
	create_desc.extent.height = height;
	create_desc.extent.depth = 1;
	create_desc.mipLevels = 1;
	create_desc.arrayLayers = 1;
	create_desc.samples = samples;
	create_desc.tiling = VK_IMAGE_TILING_OPTIMAL;
	create_desc.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	if (allowSampled) {
		create_desc.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
	} else if (allowTransient) {
		create_desc.usage |= VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
	}
	create_desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	create_desc.queueFamilyIndexCount = 0;
	create_desc.pQueueFamilyIndices = NULL;
	create_desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	image_aspect_flags = VK_IMAGE_ASPECT_DEPTH_BIT;
	if (!depthOnlyAspect && glConfig.stencilBits > 0)
		image_aspect_flags |= VK_IMAGE_ASPECT_STENCIL_BIT;

	VK_CHECK(qvkCreateImage(vk.device, &create_desc, NULL, image));

	vk_get_image_memory_erquirements(*image, &memory_requirements);

	vk_add_attachment_desc(*image, image_view, create_desc.usage, &memory_requirements, format, image_aspect_flags,
						   initial_layout);
}

static void create_depth_attachment(uint32_t width, uint32_t height, VkSampleCountFlagBits samples, VkImage *image,
									VkImageView *image_view, qboolean allowTransient) {
	create_depth_attachment_ex(width, height, samples, vk.depth_format, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
							   image, image_view, allowTransient, qfalse, qfalse);
}

static void vk_create_attachments(void) {
	uint32_t i;

	vk_clear_attachment_pool();

	// It looks like resulting performance depends from order you're creating/allocating
	// memory for attachments in vulkan i.e. similar images grouped together will provide best results
	// so [resolve0][resolve1][msaa0][msaa1][depth0][depth1] is most optimal
	// while cases like [resolve0][depth0][color0][...] is the worst

	// TODO: preallocate first image chunk in attachment' memory pool?
	if (vk.fboActive) {

		VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

		// bloom
		if (r_bloom->integer) {
			uint32_t width = gls.captureWidth;
			uint32_t height = gls.captureHeight;

			create_color_attachment(width, height, VK_SAMPLE_COUNT_1_BIT, vk.bloom_format, usage, &vk.bloom_image[0],
									&vk.bloom_image_view[0], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);

			for (i = 1; i < ARRAY_LEN(vk.bloom_image); i += 2) {
				width /= 2;
				height /= 2;
				create_color_attachment(width, height, VK_SAMPLE_COUNT_1_BIT, vk.bloom_format, usage,
										&vk.bloom_image[i + 0], &vk.bloom_image_view[i + 0],
										VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);

				create_color_attachment(width, height, VK_SAMPLE_COUNT_1_BIT, vk.bloom_format, usage,
										&vk.bloom_image[i + 1], &vk.bloom_image_view[i + 1],
										VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
			}
		}

		// post-processing/msaa-resolve
		create_color_attachment(glConfig.vidWidth, glConfig.vidHeight, VK_SAMPLE_COUNT_1_BIT, vk.color_format,
								usage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, &vk.color_image, &vk.color_image_view,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);

		// screenmap-msaa
		if (vk.screenMapSamples > VK_SAMPLE_COUNT_1_BIT) {
			create_color_attachment(vk.screenMapWidth, vk.screenMapHeight, vk.screenMapSamples, vk.color_format,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &vk.screenMap.color_image_msaa,
									&vk.screenMap.color_image_view_msaa, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
									qtrue);
		}

		// screenmap/msaa-resolve
		create_color_attachment(vk.screenMapWidth, vk.screenMapHeight, VK_SAMPLE_COUNT_1_BIT, vk.color_format, usage,
								&vk.screenMap.color_image, &vk.screenMap.color_image_view,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);

		// screenmap depth
		create_depth_attachment(vk.screenMapWidth, vk.screenMapHeight, vk.screenMapSamples, &vk.screenMap.depth_image,
								&vk.screenMap.depth_image_view, qtrue);

		if (vk.msaaActive) {
			create_color_attachment(glConfig.vidWidth, glConfig.vidHeight, vkSamples, vk.color_format,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &vk.msaa_image, &vk.msaa_image_view,
									VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, qtrue);
		}

		if (r_ext_supersample->integer) {
			// capture buffer
			usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
			create_color_attachment(gls.captureWidth, gls.captureHeight, VK_SAMPLE_COUNT_1_BIT, vk.capture_format,
									usage, &vk.capture.image, &vk.capture.image_view,
									VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, qfalse);
		}

		// screen-space sun shadow mask (ping-pong [0..1])
		for (i = 0; i < 2; i++) {
			create_color_attachment(glConfig.vidWidth, glConfig.vidHeight, VK_SAMPLE_COUNT_1_BIT,
									VK_FORMAT_R8G8B8A8_UNORM,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
									&vk.screen_shadow.image[i], &vk.screen_shadow.view[i],
									VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
		}

		if (vk.msaaActive) {
			create_color_attachment(glConfig.vidWidth, glConfig.vidHeight, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R32_SFLOAT,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
									&vk.depth_resolve_image, &vk.depth_resolve_view,
									VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
		}

		// Phase 4 attachments: post_scratch, ssao[2], sunrays[2], exposure mip[4]/target/calc
		create_color_attachment(glConfig.vidWidth, glConfig.vidHeight, VK_SAMPLE_COUNT_1_BIT, vk.color_format,
								VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
								&vk.post_scratch_image, &vk.post_scratch_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
								qfalse);

		vk.ssao.width = MAX(glConfig.vidWidth / 2, 1);
		vk.ssao.height = MAX(glConfig.vidHeight / 2, 1);
		for (i = 0; i < 2; i++) {
			create_color_attachment(vk.ssao.width, vk.ssao.height, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R8G8B8A8_UNORM,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
									&vk.ssao.image[i], &vk.ssao.view[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
									qfalse);
		}

		vk.sunrays.width = MAX(glConfig.vidWidth / 4, 1);
		vk.sunrays.height = MAX(glConfig.vidHeight / 4, 1);
		for (i = 0; i < 2; i++) {
			create_color_attachment(vk.sunrays.width, vk.sunrays.height, VK_SAMPLE_COUNT_1_BIT, vk.color_format,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
									&vk.sunrays.image[i], &vk.sunrays.view[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
									qfalse);
		}

		for (i = 0; i < 4; i++) {
			uint32_t dim = 256u >> (i * 2);
			create_color_attachment(dim, dim, VK_SAMPLE_COUNT_1_BIT, vk.exposure.format,
									VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
									&vk.exposure.mip_image[i], &vk.exposure.mip_view[i],
									VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
		}
		create_color_attachment(1, 1, VK_SAMPLE_COUNT_1_BIT, vk.exposure.format,
								VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
								&vk.exposure.target_image, &vk.exposure.target_view,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
		create_color_attachment(1, 1, VK_SAMPLE_COUNT_1_BIT, vk.exposure.format,
								VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
								&vk.exposure.calc_image, &vk.exposure.calc_view,
								VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, qfalse);
		vk.exposure.calc_initialized = qfalse;
	} // if ( vk.fboActive )

	vk_alloc_attachments();

	create_depth_attachment_ex(glConfig.vidWidth, glConfig.vidHeight, vkSamples, vk.depth_format,
							   VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, &vk.depth_image, &vk.depth_image_view,
							   !vk.fboActive, vk.fboActive, qfalse);

	if (vk.fboActive) {
		for (i = 0; i < MAX_SHADOW_CASCADES; i++) {
			create_depth_attachment_ex(vk.shadow_map_size, vk.shadow_map_size, VK_SAMPLE_COUNT_1_BIT,
									   vk.shadow_depth_format, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
									   &vk.sun_shadow.image[i], &vk.sun_shadow.view[i], qfalse, qtrue, qtrue);
		}
		for (i = 0; i < MAX_DRAWN_PSHADOWS; i++) {
			create_depth_attachment_ex(256, 256, VK_SAMPLE_COUNT_1_BIT, vk.shadow_depth_format,
									   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, &vk.pshadow.image[i],
									   &vk.pshadow.view[i], qfalse, qtrue, qtrue);
		}
	}

	vk_alloc_attachments();

	if (vk.fboActive && vk.depth_image != VK_NULL_HANDLE) {
		VkImageViewCreateInfo view_desc;
		Com_Memset(&view_desc, 0, sizeof(view_desc));
		view_desc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		view_desc.image = vk.depth_image;
		view_desc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view_desc.format = vk.depth_format;
		view_desc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		view_desc.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		view_desc.subresourceRange.baseMipLevel = 0;
		view_desc.subresourceRange.levelCount = 1;
		view_desc.subresourceRange.baseArrayLayer = 0;
		view_desc.subresourceRange.layerCount = 1;
		VK_CHECK(qvkCreateImageView(vk.device, &view_desc, NULL, &vk.depth_sampler_view));
		SET_OBJECT_NAME(vk.depth_sampler_view, "depth sampler view", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);
	}

	for (i = 0; i < vk.image_memory_count; i++) {
		SET_OBJECT_NAME(vk.image_memory[i], va("framebuffer memory chunk %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_MEMORY_EXT);
	}

	SET_OBJECT_NAME(vk.depth_image, "depth attachment", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_EXT);
	SET_OBJECT_NAME(vk.depth_image_view, "depth attachment", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);

	SET_OBJECT_NAME(vk.color_image, "color attachment", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_EXT);
	SET_OBJECT_NAME(vk.color_image_view, "color attachment", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);

	SET_OBJECT_NAME(vk.capture.image, "capture image", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);
	SET_OBJECT_NAME(vk.capture.image_view, "capture image view", VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);

	for (i = 0; i < ARRAY_LEN(vk.bloom_image); i++) {
		SET_OBJECT_NAME(vk.bloom_image[i], va("bloom attachment %i", i), VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_EXT);
		SET_OBJECT_NAME(vk.bloom_image_view[i], va("bloom attachment %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);
	}
}

static void vk_create_framebuffers(void) {
	VkImageView attachments[3];
	VkFramebufferCreateInfo desc;
	uint32_t n;

	desc.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.pAttachments = attachments;
	desc.layers = 1;

	for (n = 0; n < vk.swapchain_image_count; n++) {
		desc.renderPass = vk.render_pass.main;
		desc.attachmentCount = 2;
		if (r_fbo->integer == 0) {
			desc.width = gls.windowWidth;
			desc.height = gls.windowHeight;
			attachments[0] = vk.swapchain_image_views[n];
			attachments[1] = vk.depth_image_view;
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.main[n]));

			SET_OBJECT_NAME(vk.framebuffers.main[n], va("framebuffer - main %i", n),
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		} else {
			// same framebuffer configuration for main and post-bloom render passes
			if (n == 0) {
				desc.width = glConfig.vidWidth;
				desc.height = glConfig.vidHeight;
				attachments[0] = vk.color_image_view;
				attachments[1] = vk.depth_image_view;
				if (vk.msaaActive) {
					desc.attachmentCount = 3;
					attachments[2] = vk.msaa_image_view;
				}
				VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.main[n]));
				SET_OBJECT_NAME(vk.framebuffers.main[n], "framebuffer - main",
								VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
			} else {
				vk.framebuffers.main[n] = vk.framebuffers.main[0];
			}

			// gamma correction
			desc.renderPass = vk.render_pass.gamma;
			desc.attachmentCount = 1;
			desc.width = gls.windowWidth;
			desc.height = gls.windowHeight;
			attachments[0] = vk.swapchain_image_views[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.gamma[n]));

			SET_OBJECT_NAME(vk.framebuffers.gamma[n], "framebuffer - gamma-correction",
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}
	}

	if (vk.fboActive) {
		// screenmap
		desc.renderPass = vk.render_pass.screenmap;
		desc.attachmentCount = 2;
		desc.width = vk.screenMapWidth;
		desc.height = vk.screenMapHeight;
		attachments[0] = vk.screenMap.color_image_view;
		attachments[1] = vk.screenMap.depth_image_view;
		if (vk.screenMapSamples > VK_SAMPLE_COUNT_1_BIT) {
			desc.attachmentCount = 3;
			attachments[2] = vk.screenMap.color_image_view_msaa;
		}
		VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.screenmap));
		SET_OBJECT_NAME(vk.framebuffers.screenmap, "framebuffer - screenmap",
						VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);

		if (vk.capture.image != VK_NULL_HANDLE) {
			attachments[0] = vk.capture.image_view;

			desc.renderPass = vk.render_pass.capture;
			desc.pAttachments = attachments;
			desc.attachmentCount = 1;
			desc.width = gls.captureWidth;
			desc.height = gls.captureHeight;

			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.capture));
			SET_OBJECT_NAME(vk.framebuffers.capture, "framebuffer - capture",
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}

		if (r_bloom->integer) {
			uint32_t width = gls.captureWidth;
			uint32_t height = gls.captureHeight;

			// bloom color extraction
			desc.renderPass = vk.render_pass.bloom_extract;
			desc.width = width;
			desc.height = height;

			desc.attachmentCount = 1;
			attachments[0] = vk.bloom_image_view[0];

			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.bloom_extract));

			SET_OBJECT_NAME(vk.framebuffers.bloom_extract, "framebuffer - bloom extraction",
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);

			for (n = 0; n < ARRAY_LEN(vk.framebuffers.blur); n += 2) {
				width /= 2;
				height /= 2;

				desc.renderPass = vk.render_pass.blur[n];
				desc.width = width;
				desc.height = height;

				desc.attachmentCount = 1;

				attachments[0] = vk.bloom_image_view[n + 0 + 1];
				VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.blur[n + 0]));

				attachments[0] = vk.bloom_image_view[n + 1 + 1];
				VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.blur[n + 1]));

				SET_OBJECT_NAME(vk.framebuffers.blur[n + 0], va("framebuffer - blur %i", n + 0),
								VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
				SET_OBJECT_NAME(vk.framebuffers.blur[n + 1], va("framebuffer - blur %i", n + 1),
								VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
			}
		}

		// Phase 3 framebuffers: depth_prepass, depth_resolve, sun_shadow, screen_shadow, pshadow
		desc.renderPass = vk.render_pass.depth_prepass;
		desc.attachmentCount = 1;
		desc.width = glConfig.vidWidth;
		desc.height = glConfig.vidHeight;
		attachments[0] = vk.depth_image_view;
		VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.depth_prepass));
		SET_OBJECT_NAME(vk.framebuffers.depth_prepass, "framebuffer - depth_prepass",
						VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);

		if (vk.msaaActive && vk.render_pass.depth_resolve != VK_NULL_HANDLE) {
			desc.renderPass = vk.render_pass.depth_resolve;
			desc.attachmentCount = 1;
			desc.width = glConfig.vidWidth;
			desc.height = glConfig.vidHeight;
			attachments[0] = vk.depth_resolve_view;
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.depth_resolve));
			SET_OBJECT_NAME(vk.framebuffers.depth_resolve, "framebuffer - depth_resolve",
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}

		for (n = 0; n < MAX_SHADOW_CASCADES; n++) {
			desc.renderPass = vk.render_pass.sun_shadow;
			desc.attachmentCount = 1;
			desc.width = vk.shadow_map_size;
			desc.height = vk.shadow_map_size;
			attachments[0] = vk.sun_shadow.view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.sun_shadow[n]));
			SET_OBJECT_NAME(vk.framebuffers.sun_shadow[n], va("framebuffer - sun_shadow %i", n),
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}

		for (n = 0; n < 2; n++) {
			desc.renderPass = vk.render_pass.screen_shadow;
			desc.attachmentCount = 1;
			desc.width = glConfig.vidWidth;
			desc.height = glConfig.vidHeight;
			attachments[0] = vk.screen_shadow.view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.screen_shadow[n]));
			SET_OBJECT_NAME(vk.framebuffers.screen_shadow[n], va("framebuffer - screen_shadow %i", n),
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}

		for (n = 0; n < MAX_DRAWN_PSHADOWS; n++) {
			desc.renderPass = vk.render_pass.sun_shadow;
			desc.attachmentCount = 1;
			desc.width = 256;
			desc.height = 256;
			attachments[0] = vk.pshadow.view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.pshadow[n]));
			SET_OBJECT_NAME(vk.framebuffers.pshadow[n], va("framebuffer - pshadow %i", n),
							VK_DEBUG_REPORT_OBJECT_TYPE_FRAMEBUFFER_EXT);
		}

		// Phase 4 framebuffers
		desc.renderPass = vk.render_pass.hdr_post;
		desc.attachmentCount = 1;
		desc.width = glConfig.vidWidth;
		desc.height = glConfig.vidHeight;
		attachments[0] = vk.post_scratch_view;
		VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.post_scratch));

		desc.renderPass = vk.render_pass.screen_shadow;
		desc.width = vk.ssao.width;
		desc.height = vk.ssao.height;
		for (n = 0; n < 2; n++) {
			attachments[0] = vk.ssao.view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.ssao[n]));
		}

		desc.renderPass = vk.render_pass.hdr_post;
		desc.width = vk.sunrays.width;
		desc.height = vk.sunrays.height;
		for (n = 0; n < 2; n++) {
			attachments[0] = vk.sunrays.view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.sunrays[n]));
		}

		desc.renderPass = vk.render_pass.exposure_clear;
		for (n = 0; n < 4; n++) {
			uint32_t dim = 256u >> (n * 2);
			desc.width = dim;
			desc.height = dim;
			attachments[0] = vk.exposure.mip_view[n];
			VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.exposure_mip[n]));
		}
		desc.width = 1;
		desc.height = 1;
		attachments[0] = vk.exposure.target_view;
		VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.exposure_target));

		desc.renderPass = vk.render_pass.exposure_blend;
		attachments[0] = vk.exposure.calc_view;
		VK_CHECK(qvkCreateFramebuffer(vk.device, &desc, NULL, &vk.framebuffers.exposure_calc));
	}
}

static void vk_create_sync_primitives(void) {
	VkSemaphoreCreateInfo desc;
	VkFenceCreateInfo fence_desc;
	uint32_t i;

	desc.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;

#ifdef USE_UPLOAD_QUEUE
	VK_CHECK(qvkCreateSemaphore(vk.device, &desc, NULL, &vk.image_uploaded2));
#endif

	// all commands submitted
	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		desc.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;

		// swapchain image acquired
		VK_CHECK(qvkCreateSemaphore(vk.device, &desc, NULL, &vk.tess[i].image_acquired));

#ifdef USE_UPLOAD_QUEUE
		// second semaphore to synchronize additional tasks (e.g. image upload)
		VK_CHECK(qvkCreateSemaphore(vk.device, &desc, NULL, &vk.tess[i].rendering_finished2));
#endif
		fence_desc.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fence_desc.pNext = NULL;
		// fence_desc.flags = VK_FENCE_CREATE_SIGNALED_BIT; // so it can be used to start rendering
		fence_desc.flags = 0; // non-signalled state

		VK_CHECK(qvkCreateFence(vk.device, &fence_desc, NULL, &vk.tess[i].rendering_finished_fence));
		vk.tess[i].waitForFence = qfalse;

		SET_OBJECT_NAME(vk.tess[i].image_acquired, va("image_acquired semaphore %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_SEMAPHORE_EXT);
#ifdef USE_UPLOAD_QUEUE
		SET_OBJECT_NAME(vk.tess[i].rendering_finished2, va("rendering_finished2 semaphore %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_SEMAPHORE_EXT);
#endif
		SET_OBJECT_NAME(vk.tess[i].rendering_finished_fence, va("rendering_finished fence %i", i),
						VK_DEBUG_REPORT_OBJECT_TYPE_FENCE_EXT);
	}

	fence_desc.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fence_desc.pNext = NULL;
	fence_desc.flags = 0;

#ifdef USE_UPLOAD_QUEUE
	VK_CHECK(qvkCreateFence(vk.device, &fence_desc, NULL, &vk.aux_fence));
	SET_OBJECT_NAME(vk.aux_fence, "aux fence", VK_DEBUG_REPORT_OBJECT_TYPE_FENCE_EXT);

	vk.rendering_finished = VK_NULL_HANDLE;
	vk.image_uploaded = VK_NULL_HANDLE;
	vk.aux_fence_wait = qfalse;
#endif
}

static void vk_destroy_sync_primitives(void) {
	uint32_t i;

#ifdef USE_UPLOAD_QUEUE
	qvkDestroySemaphore(vk.device, vk.image_uploaded2, NULL);
#endif

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		qvkDestroySemaphore(vk.device, vk.tess[i].image_acquired, NULL);
#ifdef USE_UPLOAD_QUEUE
		qvkDestroySemaphore(vk.device, vk.tess[i].rendering_finished2, NULL);
#endif
		qvkDestroyFence(vk.device, vk.tess[i].rendering_finished_fence, NULL);
		vk.tess[i].waitForFence = qfalse;
		vk.tess[i].swapchain_image_acquired = qfalse;
	}

#ifdef USE_UPLOAD_QUEUE
	qvkDestroyFence(vk.device, vk.aux_fence, NULL);

	vk.rendering_finished = VK_NULL_HANDLE;
	vk.image_uploaded = VK_NULL_HANDLE;
#endif
}

static void vk_destroy_framebuffers(void) {
	uint32_t n;

	for (n = 0; n < vk.swapchain_image_count; n++) {
		if (vk.framebuffers.main[n] != VK_NULL_HANDLE) {
			if (!vk.fboActive || n == 0) {
				qvkDestroyFramebuffer(vk.device, vk.framebuffers.main[n], NULL);
			}
			vk.framebuffers.main[n] = VK_NULL_HANDLE;
		}
		if (vk.framebuffers.gamma[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.gamma[n], NULL);
			vk.framebuffers.gamma[n] = VK_NULL_HANDLE;
		}
	}

	if (vk.framebuffers.bloom_extract != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.bloom_extract, NULL);
		vk.framebuffers.bloom_extract = VK_NULL_HANDLE;
	}

	if (vk.framebuffers.screenmap != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.screenmap, NULL);
		vk.framebuffers.screenmap = VK_NULL_HANDLE;
	}

	if (vk.framebuffers.capture != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.capture, NULL);
		vk.framebuffers.capture = VK_NULL_HANDLE;
	}

	for (n = 0; n < ARRAY_LEN(vk.framebuffers.blur); n++) {
		if (vk.framebuffers.blur[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.blur[n], NULL);
			vk.framebuffers.blur[n] = VK_NULL_HANDLE;
		}
	}

	if (vk.framebuffers.depth_prepass != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.depth_prepass, NULL);
		vk.framebuffers.depth_prepass = VK_NULL_HANDLE;
	}

	if (vk.framebuffers.depth_resolve != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.depth_resolve, NULL);
		vk.framebuffers.depth_resolve = VK_NULL_HANDLE;
	}

	for (n = 0; n < ARRAY_LEN(vk.framebuffers.sun_shadow); n++) {
		if (vk.framebuffers.sun_shadow[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.sun_shadow[n], NULL);
			vk.framebuffers.sun_shadow[n] = VK_NULL_HANDLE;
		}
	}

	for (n = 0; n < ARRAY_LEN(vk.framebuffers.screen_shadow); n++) {
		if (vk.framebuffers.screen_shadow[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.screen_shadow[n], NULL);
			vk.framebuffers.screen_shadow[n] = VK_NULL_HANDLE;
		}
	}

	for (n = 0; n < ARRAY_LEN(vk.framebuffers.pshadow); n++) {
		if (vk.framebuffers.pshadow[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.pshadow[n], NULL);
			vk.framebuffers.pshadow[n] = VK_NULL_HANDLE;
		}
	}

	if (vk.framebuffers.post_scratch != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.post_scratch, NULL);
		vk.framebuffers.post_scratch = VK_NULL_HANDLE;
	}
	for (n = 0; n < 2; n++) {
		if (vk.framebuffers.ssao[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.ssao[n], NULL);
			vk.framebuffers.ssao[n] = VK_NULL_HANDLE;
		}
		if (vk.framebuffers.sunrays[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.sunrays[n], NULL);
			vk.framebuffers.sunrays[n] = VK_NULL_HANDLE;
		}
	}
	for (n = 0; n < 4; n++) {
		if (vk.framebuffers.exposure_mip[n] != VK_NULL_HANDLE) {
			qvkDestroyFramebuffer(vk.device, vk.framebuffers.exposure_mip[n], NULL);
			vk.framebuffers.exposure_mip[n] = VK_NULL_HANDLE;
		}
	}
	if (vk.framebuffers.exposure_target != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.exposure_target, NULL);
		vk.framebuffers.exposure_target = VK_NULL_HANDLE;
	}
	if (vk.framebuffers.exposure_calc != VK_NULL_HANDLE) {
		qvkDestroyFramebuffer(vk.device, vk.framebuffers.exposure_calc, NULL);
		vk.framebuffers.exposure_calc = VK_NULL_HANDLE;
	}
}

static void vk_destroy_swapchain(void) {
	uint32_t i;

	for (i = 0; i < vk.swapchain_image_count; i++) {
		if (vk.swapchain_image_views[i] != VK_NULL_HANDLE) {
			qvkDestroyImageView(vk.device, vk.swapchain_image_views[i], NULL);
			vk.swapchain_image_views[i] = VK_NULL_HANDLE;
		}
		if (vk.swapchain_rendering_finished[i] != VK_NULL_HANDLE) {
			qvkDestroySemaphore(vk.device, vk.swapchain_rendering_finished[i], NULL);
			vk.swapchain_rendering_finished[i] = VK_NULL_HANDLE;
		}
	}

	qvkDestroySwapchainKHR(vk.device, vk.swapchain, NULL);
}

static void vk_destroy_attachments(void);
static void vk_destroy_render_passes(void);
static void vk_destroy_pipelines(qboolean resetCount);

static void vk_restart_swapchain(const char *funcname, VkResult res) {
	uint32_t i;

#ifdef _DEBUG
	ri.Printf(PRINT_WARNING, "%s(%s): restarting swapchain...\n", funcname, vk_result_string(res));
#else
	ri.Printf(PRINT_WARNING, "%s(): restarting swapchain...\n", funcname);
#endif

	vk_wait_idle();

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		qvkResetCommandBuffer(vk.tess[i].command_buffer, 0);
	}

#ifdef USE_UPLOAD_QUEUE
	qvkResetCommandBuffer(vk.staging_command_buffer, 0);
#endif

	vk_destroy_pipelines(qfalse);
	vk_destroy_framebuffers();
	vk_destroy_render_passes();
	vk_destroy_attachments();
	vk_destroy_swapchain();
	vk_destroy_sync_primitives();

	vk_select_surface_format(vk.physical_device, vk_surface);
	setup_surface_formats(vk.physical_device);

	vk_create_sync_primitives();
	vk_create_swapchain(vk.physical_device, vk.device, vk_surface, vk.present_format, &vk.swapchain, qfalse);
	vk_create_attachments();
	vk_create_render_passes();
	vk_create_framebuffers();

	vk_update_attachment_descriptors();
	vk_sync_screen_shadow_image();

	vk_update_post_process_pipelines();
}

static void vk_set_render_scale(void) {
	if (gls.windowWidth != glConfig.vidWidth || gls.windowHeight != glConfig.vidHeight) {
		if (r_renderScale->integer > 0) {
			int scaleMode = r_renderScale->integer - 1;
			if (scaleMode & 1) {
				// preserve aspect ratio (black bars on sides)
				float windowAspect = (float)gls.windowWidth / (float)gls.windowHeight;
				float renderAspect = (float)glConfig.vidWidth / (float)glConfig.vidHeight;
				if (windowAspect >= renderAspect) {
					float scale = (float)gls.windowHeight / (float)glConfig.vidHeight;
					int bias = (gls.windowWidth - scale * (float)glConfig.vidWidth) / 2;
					vk.blitX0 += bias;
				} else {
					float scale = (float)gls.windowWidth / (float)glConfig.vidWidth;
					int bias = (gls.windowHeight - scale * (float)glConfig.vidHeight) / 2;
					vk.blitY0 += bias;
				}
			}
			// linear filtering
			if (scaleMode & 2)
				vk.blitFilter = GL_LINEAR;
			else
				vk.blitFilter = GL_NEAREST;
		}

		vk.windowAdjusted = qtrue;
	}

	if (r_fbo->integer && r_ext_supersample->integer && !r_renderScale->integer) {
		vk.blitFilter = GL_LINEAR;
	}
}

void vk_initialize(void) {
	char buf[64], driver_version[64];
	const char *vendor_name;
	VkPhysicalDeviceProperties props;
	uint32_t major;
	uint32_t minor;
	uint32_t patch;
	uint32_t maxSize;
	uint32_t i;

	init_vulkan_library();

	qvkGetDeviceQueue(vk.device, vk.queue_family_index, 0, &vk.queue);

	qvkGetPhysicalDeviceProperties(vk.physical_device, &props);

	vk.cmd = vk.tess + 0;
	vk.uniform_alignment = props.limits.minUniformBufferOffsetAlignment;
	vk.uniform_item_size = PAD((uint32_t)sizeof(vkUniform_t), vk.uniform_alignment);

	// for flare visibility tests
	vk.storage_alignment = MAX(props.limits.minStorageBufferOffsetAlignment, sizeof(uint32_t));

	vk.maxAnisotropy = props.limits.maxSamplerAnisotropy;

	{
		int sm_size = r_shadowMapSize ? r_shadowMapSize->integer : 1024;
		if (sm_size < 256)
			sm_size = 256;
		if (sm_size > 4096)
			sm_size = 4096;
		sm_size = log2pad(sm_size, 0);
		if ((uint32_t)sm_size > props.limits.maxImageDimension2D)
			sm_size = log2pad(props.limits.maxImageDimension2D, 0);
		vk.shadow_map_size = (uint32_t)sm_size;
	}

	vk.blitFilter = GL_NEAREST;
	vk.windowAdjusted = qfalse;
	vk.blitX0 = vk.blitY0 = 0;

	vk.color_write_mask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	vk_set_render_scale();

	{
		const int msaa = r_ext_multisample->integer ? r_ext_multisample->integer : r_ext_framebuffer_multisample->integer;

		if (r_fbo->integer) {
			vk.fboActive = qtrue;
			if (msaa) {
				vk.msaaActive = qtrue;
			}
		} else {
			vk.fboActive = qfalse;
		}

		// multisampling

		vkMaxSamples = MIN(props.limits.sampledImageColorSampleCounts, props.limits.sampledImageDepthSampleCounts);

		if (/*vk.fboActive &&*/ vk.msaaActive) {
			VkSampleCountFlags mask = vkMaxSamples;
			vkSamples = MAX(log2pad(msaa, 1), VK_SAMPLE_COUNT_2_BIT);
			while (vkSamples > mask)
				vkSamples >>= 1;
			ri.Printf(PRINT_ALL, "...using %ix MSAA\n", vkSamples);
		} else {
			vkSamples = VK_SAMPLE_COUNT_1_BIT;
		}
	}

	vk.screenMapSamples = MIN(vkMaxSamples, VK_SAMPLE_COUNT_4_BIT);

	vk.screenMapWidth = (float)glConfig.vidWidth / 16.0;
	if (vk.screenMapWidth < 4)
		vk.screenMapWidth = 4;

	vk.screenMapHeight = (float)glConfig.vidHeight / 16.0;
	if (vk.screenMapHeight < 4)
		vk.screenMapHeight = 4;

	vk.defaults.geometry_size = VERTEX_BUFFER_SIZE;
	vk.defaults.staging_size = STAGING_BUFFER_SIZE;

	// get memory size & defaults
	{
		VkPhysicalDeviceMemoryProperties props;
		VkDeviceSize maxDedicatedSize = 0;
		VkDeviceSize maxBARSize = 0;
		qvkGetPhysicalDeviceMemoryProperties(vk.physical_device, &props);
		for (i = 0; i < props.memoryTypeCount; i++) {
			if (props.memoryTypes[i].propertyFlags == VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
				maxDedicatedSize = props.memoryHeaps[props.memoryTypes[i].heapIndex].size;
			} else if (props.memoryTypes[i].propertyFlags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
				if (maxDedicatedSize == 0 ||
					props.memoryHeaps[props.memoryTypes[i].heapIndex].size > maxDedicatedSize) {
					maxDedicatedSize = props.memoryHeaps[props.memoryTypes[i].heapIndex].size;
				}
			}
			if (props.memoryTypes[i].propertyFlags ==
				(VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
				maxBARSize = props.memoryHeaps[props.memoryTypes[i].heapIndex].size;
			} else if ((props.memoryTypes[i].propertyFlags &
						(VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) ==
					   (VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
				if (maxBARSize == 0) {
					maxBARSize = props.memoryHeaps[props.memoryTypes[i].heapIndex].size;
				}
			}
		}

		if (maxDedicatedSize != 0) {
			ri.Printf(PRINT_ALL, "...device memory size: %iMB\n",
					  (int)((maxDedicatedSize + (1024 * 1024) - 1) / (1024 * 1024)));
		}
		if (maxBARSize != 0) {
			if (maxBARSize >= 128 * 1024 * 1024) {
				// user larger buffers to avoid potential reallocations
				vk.defaults.geometry_size = VERTEX_BUFFER_SIZE_HI;
				vk.defaults.staging_size = STAGING_BUFFER_SIZE_HI;
			}
#ifdef _DEBUG
			ri.Printf(PRINT_ALL, "...BAR memory size: %iMB\n", (int)((maxBARSize + (1024 * 1024) - 1) / (1024 * 1024)));
#endif
		}
	}

	// fill glConfig information

	// maxTextureSize must not exceed IMAGE_CHUNK_SIZE
	maxSize = sqrtf(IMAGE_CHUNK_SIZE / 4);
	// round down to next power of 2
	glConfig.maxTextureSize = MIN(props.limits.maxImageDimension2D, log2pad(maxSize, 0));

	if (glConfig.maxTextureSize > MAX_TEXTURE_SIZE)
		glConfig.maxTextureSize = MAX_TEXTURE_SIZE; // ResampleTexture() relies on that maximum

	// default chunk size, may be doubled on demand
	vk.image_chunk_size = IMAGE_CHUNK_SIZE;

	vk.maxLod = 1 + Q_log2(glConfig.maxTextureSize);

	if (props.limits.maxPerStageDescriptorSamplers != 0xFFFFFFFF)
		glConfig.numTextureUnits = props.limits.maxPerStageDescriptorSamplers;
	else
		glConfig.numTextureUnits = props.limits.maxBoundDescriptorSets;
	if (glConfig.numTextureUnits > MAX_TEXTURE_UNITS)
		glConfig.numTextureUnits = MAX_TEXTURE_UNITS;

	vk.maxBoundDescriptorSets = props.limits.maxBoundDescriptorSets;

	if (r_ext_texture_env_add->integer != 0)
		glConfig.textureEnvAddAvailable = qtrue;
	else
		glConfig.textureEnvAddAvailable = qfalse;

	if (vk.textureCompressionBC && r_ext_compressed_textures->integer)
		glConfig.textureCompression = TC_S3TC_ARB;
	else
		glConfig.textureCompression = TC_NONE;
	glConfig.haveClampToEdge = qtrue;
	glConfig.textureFilterAnisotropic = vk.samplerAnisotropy;
	glConfig.maxAnisotropy = (int)vk.maxAnisotropy;

	major = VK_VERSION_MAJOR(props.apiVersion);
	minor = VK_VERSION_MINOR(props.apiVersion);
	patch = VK_VERSION_PATCH(props.apiVersion);

	// decode driver version
	switch (props.vendorID) {
	case 0x10DE: // NVidia
		Com_sprintf(driver_version, sizeof(driver_version), "%i.%i.%i.%i", (props.driverVersion >> 22) & 0x3FF,
					(props.driverVersion >> 14) & 0x0FF, (props.driverVersion >> 6) & 0x0FF,
					(props.driverVersion >> 0) & 0x03F);
		break;
#ifdef _WIN32
	case 0x8086: // Intel
		Com_sprintf(driver_version, sizeof(driver_version), "%i.%i", (props.driverVersion >> 14),
					(props.driverVersion >> 0) & 0x3FFF);
		break;
#endif
	default:
		Com_sprintf(driver_version, sizeof(driver_version), "%i.%i.%i", (props.driverVersion >> 22),
					(props.driverVersion >> 12) & 0x3FF, (props.driverVersion >> 0) & 0xFFF);
	}

	Com_sprintf(glConfig.version_string, sizeof(glConfig.version_string), "API: %i.%i.%i, Driver: %s", major, minor,
				patch, driver_version);

#ifdef _WIN32
	// Intel iGPU drivers from 101.5333 to 101.6737 have a known bug that causes
	// VK_ERROR_DEVICE_LOST during vkQueueSubmit, see https://github.com/ec-/Quake3e/issues/312
	if (props.vendorID == 0x8086) {
		uint32_t drvMajor = props.driverVersion >> 14;
		uint32_t drvMinor = props.driverVersion & 0x3FFF;
		if (drvMajor == 101 && drvMinor >= 5333 && drvMinor <= 6737) {
			Com_sprintf(vk.driverNote, sizeof(vk.driverNote),
						S_COLOR_WARNING "\nWARNING: Intel driver %i.%i is known to cause Vulkan crashes.\n"
										"Consider updating to driver >= 101.6790 or downgrading to <= 101.5186.\n",
						drvMajor, drvMinor);
		}
	}
#endif

	vk.offscreenRender = qtrue;

	if (props.vendorID == 0x1002) {
		vendor_name = "Advanced Micro Devices, Inc.";
	} else if (props.vendorID == 0x106B) {
		vendor_name = "Apple Inc.";
	} else if (props.vendorID == 0x10DE) {
		// https://github.com/SaschaWillems/Vulkan/issues/493
		// we can't render to offscreen presentation surfaces on nvidia
		vk.offscreenRender = qfalse;
		vendor_name = "NVIDIA";
	} else if (props.vendorID == 0x14E4) {
		vendor_name = "Broadcom Inc.";
	} else if (props.vendorID == 0x1AE0) {
		vendor_name = "Google Inc.";
	} else if (props.vendorID == 0x8086) {
		vendor_name = "Intel Corporation";
	} else if (props.vendorID == VK_VENDOR_ID_MESA) {
		vendor_name = "MESA";
	} else {
		Com_sprintf(buf, sizeof(buf), "VendorID: %04x", props.vendorID);
		vendor_name = buf;
	}

	Q_strncpyz(glConfig.vendor_string, vendor_name, sizeof(glConfig.vendor_string));
	Q_strncpyz(glConfig.renderer_string, renderer_name(&props), sizeof(glConfig.renderer_string));

	SET_OBJECT_NAME((intptr_t)vk.device, glConfig.renderer_string, VK_DEBUG_REPORT_OBJECT_TYPE_DEVICE_EXT);

	// do early texture mode setup to avoid redundant descriptor updates in GL_SetDefaultState()
	vk.samplers.filter_min = -1;
	vk.samplers.filter_max = -1;
	GL_TextureMode(r_textureMode->string);
	r_textureMode->modified = qfalse;

	//
	// Sync primitives.
	//
	vk_create_sync_primitives();

	//
	// Command pool.
	//
	{
		VkCommandPoolCreateInfo desc;

		desc.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		desc.queueFamilyIndex = vk.queue_family_index;

		VK_CHECK(qvkCreateCommandPool(vk.device, &desc, NULL, &vk.command_pool));

		SET_OBJECT_NAME(vk.command_pool, "command pool", VK_DEBUG_REPORT_OBJECT_TYPE_COMMAND_POOL_EXT);
	}

#ifdef USE_UPLOAD_QUEUE
	{
		VkCommandBufferAllocateInfo alloc_info;

		alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		alloc_info.pNext = NULL;
		alloc_info.commandPool = vk.command_pool;
		alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		alloc_info.commandBufferCount = 1;

		VK_CHECK(qvkAllocateCommandBuffers(vk.device, &alloc_info, &vk.staging_command_buffer));
	}
#endif

	//
	// Command buffers and color attachments.
	//
	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		VkCommandBufferAllocateInfo alloc_info;

		alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		alloc_info.pNext = NULL;
		alloc_info.commandPool = vk.command_pool;
		alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		alloc_info.commandBufferCount = 1;

		VK_CHECK(qvkAllocateCommandBuffers(vk.device, &alloc_info, &vk.tess[i].command_buffer));

		// SET_OBJECT_NAME( vk.tess[i].command_buffer, va( "command buffer %i", i ),
		// VK_DEBUG_REPORT_OBJECT_TYPE_COMMAND_BUFFER_EXT );
	}

	//
	// Descriptor pool.
	//
	{
		VkDescriptorPoolSize pool_size[3];
		VkDescriptorPoolCreateInfo desc;
		uint32_t i, maxSets;

		pool_size[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		pool_size[0].descriptorCount = MAX_DRAWIMAGES + 1 + 1 + 1 + VK_NUM_BLOOM_PASSES * 2 +
									   MAX_VK_MATERIAL_SETS * 8 + 128;

		pool_size[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
		pool_size[1].descriptorCount = NUM_COMMAND_BUFFERS * 2;

		// pool_size[2].type = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
		// pool_size[2].descriptorCount = NUM_COMMAND_BUFFERS;

		pool_size[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
		pool_size[2].descriptorCount = 1;

		maxSets = MAX_DRAWIMAGES + 1 + 1 + 1 + VK_NUM_BLOOM_PASSES * 2 + MAX_VK_MATERIAL_SETS +
				  NUM_COMMAND_BUFFERS * 2 + 1 + 32 + MAX_DRAWN_PSHADOWS;

		desc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.maxSets = maxSets;
		desc.poolSizeCount = ARRAY_LEN(pool_size);
		desc.pPoolSizes = pool_size;

		VK_CHECK(qvkCreateDescriptorPool(vk.device, &desc, NULL, &vk.descriptor_pool));
	}

	//
	// Descriptor set layout.
	//
	vk_create_layout_binding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT,
							 &vk.set_layout_sampler);
	vk_create_layout_binding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
							 VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, &vk.set_layout_uniform);
	vk_create_layout_binding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC,
							 VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT, &vk.set_layout_storage);
	{
		VkDescriptorSetLayoutBinding mat_bindings[8];
		VkDescriptorSetLayoutCreateInfo mat_desc;
		uint32_t b;

		for (b = 0; b < ARRAY_LEN(mat_bindings); b++) {
			mat_bindings[b].binding = b;
			mat_bindings[b].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			mat_bindings[b].descriptorCount = 1;
			mat_bindings[b].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
			mat_bindings[b].pImmutableSamplers = NULL;
		}
		mat_desc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		mat_desc.pNext = NULL;
		mat_desc.flags = 0;
		mat_desc.bindingCount = ARRAY_LEN(mat_bindings);
		mat_desc.pBindings = mat_bindings;

		VK_CHECK(qvkCreateDescriptorSetLayout(vk.device, &mat_desc, NULL, &vk.set_layout_material));

		for (b = 0; b < 5; b++) {
			mat_bindings[b].binding = b;
			mat_bindings[b].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			mat_bindings[b].descriptorCount = 1;
			mat_bindings[b].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
			mat_bindings[b].pImmutableSamplers = NULL;
		}
		mat_desc.bindingCount = 5;
		VK_CHECK(qvkCreateDescriptorSetLayout(vk.device, &mat_desc, NULL, &vk.set_layout_shadowmask));

		mat_desc.bindingCount = 2;
		VK_CHECK(qvkCreateDescriptorSetLayout(vk.device, &mat_desc, NULL, &vk.set_layout_depthblur));

		mat_desc.bindingCount = 4;
		VK_CHECK(qvkCreateDescriptorSetLayout(vk.device, &mat_desc, NULL, &vk.set_layout_tonemap));
	}
	// shadow comparison sampler
	{
		VkFormatProperties shadow_props;
		VkSamplerCreateInfo sdesc;
		VkFilter shadow_filter = VK_FILTER_NEAREST;

		qvkGetPhysicalDeviceFormatProperties(vk.physical_device, vk.shadow_depth_format, &shadow_props);
		if (shadow_props.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) {
			shadow_filter = VK_FILTER_LINEAR;
		}

		Com_Memset(&sdesc, 0, sizeof(sdesc));
		sdesc.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		sdesc.magFilter = shadow_filter;
		sdesc.minFilter = shadow_filter;
		sdesc.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		sdesc.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sdesc.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sdesc.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sdesc.compareEnable = VK_TRUE;
		sdesc.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
		sdesc.maxLod = 1.0f;
		sdesc.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
		VK_CHECK(qvkCreateSampler(vk.device, &sdesc, NULL, &vk.shadow_sampler));
		SET_OBJECT_NAME(vk.shadow_sampler, "shadow comparison sampler", VK_DEBUG_REPORT_OBJECT_TYPE_SAMPLER_EXT);
	}
	// vk_create_layout_binding( 0, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_SHADER_STAGE_FRAGMENT_BIT,
	// &vk.set_layout_input );

	//
	// Pipeline layouts.
	//
	{
		VkDescriptorSetLayout set_layouts[6];
		VkPipelineLayoutCreateInfo desc;
		VkPushConstantRange push_range;

		push_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		push_range.offset = 0;
		push_range.size = 64; // 16 floats

		// standard pipelines
		set_layouts[0] = vk.set_layout_uniform; // fog/dlight parameters
		set_layouts[1] = vk.set_layout_sampler; // diffuse
		set_layouts[2] = vk.set_layout_sampler; // lightmap / fog-only
		set_layouts[3] = vk.set_layout_sampler; // blend
		set_layouts[4] = vk.set_layout_sampler; // collapsed fog texture
		desc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.setLayoutCount = (vk.maxBoundDescriptorSets >= VK_DESC_COUNT) ? VK_DESC_COUNT : 4;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;

		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout));

		// lightall material pipeline layout (set 0: dynamic uniform, set 1: material textures 0..6)
		set_layouts[0] = vk.set_layout_uniform;
		set_layouts[1] = vk.set_layout_material;
		desc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.setLayoutCount = 2;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;

		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_lightall));

		// flare test pipeline
		set_layouts[0] = vk.set_layout_storage; // dynamic storage buffer

		desc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.setLayoutCount = 1;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;

		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_storage));

		// post-processing pipeline
		set_layouts[0] = vk.set_layout_sampler; // sampler
		set_layouts[1] = vk.set_layout_sampler; // sampler
		set_layouts[2] = vk.set_layout_sampler; // sampler
		set_layouts[3] = vk.set_layout_sampler; // sampler

		desc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.setLayoutCount = 1;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 0;
		desc.pPushConstantRanges = NULL;

		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_post_process));

		desc.setLayoutCount = VK_NUM_BLOOM_PASSES;

		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_blend));

		SET_OBJECT_NAME(vk.pipeline_layout, "pipeline layout - main", VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_LAYOUT_EXT);
		SET_OBJECT_NAME(vk.pipeline_layout_post_process, "pipeline layout - post-processing",
						VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_LAYOUT_EXT);
		SET_OBJECT_NAME(vk.pipeline_layout_blend, "pipeline layout - blend",
						VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_LAYOUT_EXT);
		SET_OBJECT_NAME(vk.pipeline_layout_lightall, "pipeline layout - lightall",
						VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_LAYOUT_EXT);

		// shadowmask pipeline layout (set 0: shadow UBO, set 1: sceneDepth + 4 shadow maps)
		set_layouts[0] = vk.set_layout_uniform;
		set_layouts[1] = vk.set_layout_shadowmask;
		desc.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.setLayoutCount = 2;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 0;
		desc.pPushConstantRanges = NULL;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_shadowmask));

		// depthblur pipeline layout (set 0: image + depth sampler, fragment push constant vec4 viewInfo)
		set_layouts[0] = vk.set_layout_depthblur;
		push_range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		push_range.offset = 0;
		push_range.size = 16;
		desc.setLayoutCount = 1;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_depthblur));

		// pshadow pipeline layout (set 0: dynamic UBO, set 1: pshadow depth map, vertex push constant mat4 mvp)
		set_layouts[0] = vk.set_layout_uniform;
		set_layouts[1] = vk.set_layout_sampler;
		push_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		push_range.offset = 0;
		push_range.size = 64;
		desc.setLayoutCount = 2;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_pshadow));

		// Phase 4 pipeline layouts
		push_range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		push_range.offset = 0;
		push_range.size = 16;

		set_layouts[0] = vk.set_layout_sampler;
		desc.setLayoutCount = 1;
		desc.pSetLayouts = set_layouts;
		desc.pushConstantRangeCount = 1;
		desc.pPushConstantRanges = &push_range;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_ssao));
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_sunrays_blur));
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_calclevels));

		set_layouts[0] = vk.set_layout_depthblur;
		push_range.size = 32;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_sunrays_extract));

		set_layouts[0] = vk.set_layout_tonemap;
		push_range.size = 48;
		VK_CHECK(qvkCreatePipelineLayout(vk.device, &desc, NULL, &vk.pipeline_layout_tonemap));
	}

	vk.geometry_buffer_size_new = vk.defaults.geometry_size;
	vk_create_geometry_buffers(vk.geometry_buffer_size_new);
	vk.geometry_buffer_size_new = 0;

	vk_create_storage_buffer(MAX_FLARES * vk.storage_alignment);

	vk_create_shader_modules();

	{
		VkPipelineCacheCreateInfo ci;
		Com_Memset(&ci, 0, sizeof(ci));
		ci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
		VK_CHECK(qvkCreatePipelineCache(vk.device, &ci, NULL, &vk.pipelineCache));
	}

	vk.renderPassIndex = RENDER_PASS_MAIN; // default render pass

	// swapchain
	vk.initSwapchainLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	// vk.initSwapchainLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	vk_create_swapchain(vk.physical_device, vk.device, vk_surface, vk.present_format, &vk.swapchain, qtrue);

	// color/depth attachments
	vk_create_attachments();

	// renderpasses
	vk_create_render_passes();

	// framebuffers for each swapchain image
	vk_create_framebuffers();

	// preallocate staging buffer
	if (vk.defaults.staging_size == STAGING_BUFFER_SIZE_HI) {
		vk_alloc_staging_buffer(vk.defaults.staging_size);
	}

	vk.active = qtrue;
}

void vk_create_pipelines(void) {
	vk_alloc_persistent_pipelines();

	vk.pipelines_world_base = vk.pipelines_count;
}

static void vk_destroy_attachments(void) {
	uint32_t i;

	if (vk.bloom_image[0]) {
		for (i = 0; i < ARRAY_LEN(vk.bloom_image); i++) {
			qvkDestroyImage(vk.device, vk.bloom_image[i], NULL);
			qvkDestroyImageView(vk.device, vk.bloom_image_view[i], NULL);
			vk.bloom_image[i] = VK_NULL_HANDLE;
			vk.bloom_image_view[i] = VK_NULL_HANDLE;
		}
	}

	if (vk.color_image) {
		qvkDestroyImage(vk.device, vk.color_image, NULL);
		qvkDestroyImageView(vk.device, vk.color_image_view, NULL);
		vk.color_image = VK_NULL_HANDLE;
		vk.color_image_view = VK_NULL_HANDLE;
	}

	if (vk.msaa_image) {
		qvkDestroyImage(vk.device, vk.msaa_image, NULL);
		qvkDestroyImageView(vk.device, vk.msaa_image_view, NULL);
		vk.msaa_image = VK_NULL_HANDLE;
		vk.msaa_image_view = VK_NULL_HANDLE;
	}

	if (vk.depth_sampler_view) {
		qvkDestroyImageView(vk.device, vk.depth_sampler_view, NULL);
		vk.depth_sampler_view = VK_NULL_HANDLE;
	}

	if (vk.depth_resolve_image) {
		qvkDestroyImage(vk.device, vk.depth_resolve_image, NULL);
		qvkDestroyImageView(vk.device, vk.depth_resolve_view, NULL);
		vk.depth_resolve_image = VK_NULL_HANDLE;
		vk.depth_resolve_view = VK_NULL_HANDLE;
	}

	for (i = 0; i < ARRAY_LEN(vk.sun_shadow.image); i++) {
		if (vk.sun_shadow.image[i]) {
			qvkDestroyImage(vk.device, vk.sun_shadow.image[i], NULL);
			qvkDestroyImageView(vk.device, vk.sun_shadow.view[i], NULL);
			vk.sun_shadow.image[i] = VK_NULL_HANDLE;
			vk.sun_shadow.view[i] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < ARRAY_LEN(vk.screen_shadow.image); i++) {
		if (vk.screen_shadow.image[i]) {
			qvkDestroyImage(vk.device, vk.screen_shadow.image[i], NULL);
			qvkDestroyImageView(vk.device, vk.screen_shadow.view[i], NULL);
			vk.screen_shadow.image[i] = VK_NULL_HANDLE;
			vk.screen_shadow.view[i] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < ARRAY_LEN(vk.pshadow.image); i++) {
		if (vk.pshadow.image[i]) {
			qvkDestroyImage(vk.device, vk.pshadow.image[i], NULL);
			qvkDestroyImageView(vk.device, vk.pshadow.view[i], NULL);
			vk.pshadow.image[i] = VK_NULL_HANDLE;
			vk.pshadow.view[i] = VK_NULL_HANDLE;
		}
	}

	qvkDestroyImage(vk.device, vk.depth_image, NULL);
	qvkDestroyImageView(vk.device, vk.depth_image_view, NULL);
	vk.depth_image = VK_NULL_HANDLE;
	vk.depth_image_view = VK_NULL_HANDLE;

	if (vk.screenMap.color_image) {
		qvkDestroyImage(vk.device, vk.screenMap.color_image, NULL);
		qvkDestroyImageView(vk.device, vk.screenMap.color_image_view, NULL);
		vk.screenMap.color_image = VK_NULL_HANDLE;
		vk.screenMap.color_image_view = VK_NULL_HANDLE;
	}

	if (vk.screenMap.color_image_msaa) {
		qvkDestroyImage(vk.device, vk.screenMap.color_image_msaa, NULL);
		qvkDestroyImageView(vk.device, vk.screenMap.color_image_view_msaa, NULL);
		vk.screenMap.color_image_msaa = VK_NULL_HANDLE;
		vk.screenMap.color_image_view_msaa = VK_NULL_HANDLE;
	}

	if (vk.screenMap.depth_image) {
		qvkDestroyImage(vk.device, vk.screenMap.depth_image, NULL);
		qvkDestroyImageView(vk.device, vk.screenMap.depth_image_view, NULL);
		vk.screenMap.depth_image = VK_NULL_HANDLE;
		vk.screenMap.depth_image_view = VK_NULL_HANDLE;
	}

	if (vk.capture.image) {
		qvkDestroyImage(vk.device, vk.capture.image, NULL);
		qvkDestroyImageView(vk.device, vk.capture.image_view, NULL);
		vk.capture.image = VK_NULL_HANDLE;
		vk.capture.image_view = VK_NULL_HANDLE;
	}

	if (vk.post_scratch_image) {
		qvkDestroyImage(vk.device, vk.post_scratch_image, NULL);
		qvkDestroyImageView(vk.device, vk.post_scratch_view, NULL);
		vk.post_scratch_image = VK_NULL_HANDLE;
		vk.post_scratch_view = VK_NULL_HANDLE;
	}
	for (i = 0; i < 2; i++) {
		if (vk.ssao.image[i]) {
			qvkDestroyImage(vk.device, vk.ssao.image[i], NULL);
			qvkDestroyImageView(vk.device, vk.ssao.view[i], NULL);
			vk.ssao.image[i] = VK_NULL_HANDLE;
			vk.ssao.view[i] = VK_NULL_HANDLE;
		}
		if (vk.sunrays.image[i]) {
			qvkDestroyImage(vk.device, vk.sunrays.image[i], NULL);
			qvkDestroyImageView(vk.device, vk.sunrays.view[i], NULL);
			vk.sunrays.image[i] = VK_NULL_HANDLE;
			vk.sunrays.view[i] = VK_NULL_HANDLE;
		}
	}
	for (i = 0; i < 4; i++) {
		if (vk.exposure.mip_image[i]) {
			qvkDestroyImage(vk.device, vk.exposure.mip_image[i], NULL);
			qvkDestroyImageView(vk.device, vk.exposure.mip_view[i], NULL);
			vk.exposure.mip_image[i] = VK_NULL_HANDLE;
			vk.exposure.mip_view[i] = VK_NULL_HANDLE;
		}
	}
	if (vk.exposure.target_image) {
		qvkDestroyImage(vk.device, vk.exposure.target_image, NULL);
		qvkDestroyImageView(vk.device, vk.exposure.target_view, NULL);
		vk.exposure.target_image = VK_NULL_HANDLE;
		vk.exposure.target_view = VK_NULL_HANDLE;
	}
	if (vk.exposure.calc_image) {
		qvkDestroyImage(vk.device, vk.exposure.calc_image, NULL);
		qvkDestroyImageView(vk.device, vk.exposure.calc_view, NULL);
		vk.exposure.calc_image = VK_NULL_HANDLE;
		vk.exposure.calc_view = VK_NULL_HANDLE;
	}

	for (i = 0; i < vk.image_memory_count; i++) {
		qvkFreeMemory(vk.device, vk.image_memory[i], NULL);
	}

	vk.image_memory_count = 0;
}

static void vk_destroy_render_passes(void) {
	uint32_t i;

	if (vk.render_pass.main != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.main, NULL);
		vk.render_pass.main = VK_NULL_HANDLE;
	}

	if (vk.render_pass.bloom_extract != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.bloom_extract, NULL);
		vk.render_pass.bloom_extract = VK_NULL_HANDLE;
	}

	for (i = 0; i < ARRAY_LEN(vk.render_pass.blur); i++) {
		if (vk.render_pass.blur[i] != VK_NULL_HANDLE) {
			qvkDestroyRenderPass(vk.device, vk.render_pass.blur[i], NULL);
			vk.render_pass.blur[i] = VK_NULL_HANDLE;
		}
	}

	if (vk.render_pass.post_bloom != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.post_bloom, NULL);
		vk.render_pass.post_bloom = VK_NULL_HANDLE;
	}

	if (vk.render_pass.screenmap != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.screenmap, NULL);
		vk.render_pass.screenmap = VK_NULL_HANDLE;
	}

	if (vk.render_pass.gamma != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.gamma, NULL);
		vk.render_pass.gamma = VK_NULL_HANDLE;
	}

	if (vk.render_pass.capture != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.capture, NULL);
		vk.render_pass.capture = VK_NULL_HANDLE;
	}

	if (vk.render_pass.main_load != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.main_load, NULL);
		vk.render_pass.main_load = VK_NULL_HANDLE;
	}

	if (vk.render_pass.depth_prepass != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.depth_prepass, NULL);
		vk.render_pass.depth_prepass = VK_NULL_HANDLE;
	}

	if (vk.render_pass.depth_resolve != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.depth_resolve, NULL);
		vk.render_pass.depth_resolve = VK_NULL_HANDLE;
	}

	if (vk.render_pass.sun_shadow != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.sun_shadow, NULL);
		vk.render_pass.sun_shadow = VK_NULL_HANDLE;
	}

	if (vk.render_pass.screen_shadow != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.screen_shadow, NULL);
		vk.render_pass.screen_shadow = VK_NULL_HANDLE;
	}

	if (vk.render_pass.post_resume != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.post_resume, NULL);
		vk.render_pass.post_resume = VK_NULL_HANDLE;
	}

	if (vk.render_pass.hdr_post != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.hdr_post, NULL);
		vk.render_pass.hdr_post = VK_NULL_HANDLE;
	}

	if (vk.render_pass.exposure_clear != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.exposure_clear, NULL);
		vk.render_pass.exposure_clear = VK_NULL_HANDLE;
	}

	if (vk.render_pass.exposure_blend != VK_NULL_HANDLE) {
		qvkDestroyRenderPass(vk.device, vk.render_pass.exposure_blend, NULL);
		vk.render_pass.exposure_blend = VK_NULL_HANDLE;
	}
}

static void vk_destroy_pipelines(qboolean resetCounter) {
	uint32_t i, j;

	for (i = 0; i < vk.pipelines_count; i++) {
		for (j = 0; j < RENDER_PASS_COUNT; j++) {
			if (vk.pipelines[i].handle[j] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.pipelines[i].handle[j], NULL);
				vk.pipelines[i].handle[j] = VK_NULL_HANDLE;
				vk.pipeline_create_count--;
			}
		}
	}

	if (resetCounter) {
		Com_Memset(&vk.pipelines, 0, sizeof(vk.pipelines));
		vk.pipelines_count = 0;
	}

	if (vk.gamma_pipeline) {
		qvkDestroyPipeline(vk.device, vk.gamma_pipeline, NULL);
		vk.gamma_pipeline = VK_NULL_HANDLE;
	}

	if (vk.capture_pipeline) {
		qvkDestroyPipeline(vk.device, vk.capture_pipeline, NULL);
		vk.capture_pipeline = VK_NULL_HANDLE;
	}

	if (vk.bloom_extract_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.bloom_extract_pipeline, NULL);
		vk.bloom_extract_pipeline = VK_NULL_HANDLE;
	}

	if (vk.bloom_blend_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.bloom_blend_pipeline, NULL);
		vk.bloom_blend_pipeline = VK_NULL_HANDLE;
	}

	for (i = 0; i < ARRAY_LEN(vk.blur_pipeline); i++) {
		if (vk.blur_pipeline[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.blur_pipeline[i], NULL);
			vk.blur_pipeline[i] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < 3; i++) {
		for (j = 0; j < 4; j++) {
			if (vk.shadowfill_pipelines[i][j] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.shadowfill_pipelines[i][j], NULL);
				vk.shadowfill_pipelines[i][j] = VK_NULL_HANDLE;
			}
			if (vk.depth_prepass_pipelines[i][j] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.depth_prepass_pipelines[i][j], NULL);
				vk.depth_prepass_pipelines[i][j] = VK_NULL_HANDLE;
			}
		}
	}

	if (vk.depth_resolve_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.depth_resolve_pipeline, NULL);
		vk.depth_resolve_pipeline = VK_NULL_HANDLE;
	}

	for (i = 0; i < 3; i++) {
		if (vk.shadowmask_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.shadowmask_pipelines[i], NULL);
			vk.shadowmask_pipelines[i] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < 2; i++) {
		if (vk.depthblur_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.depthblur_pipelines[i], NULL);
			vk.depthblur_pipelines[i] = VK_NULL_HANDLE;
		}
	}

	if (vk.pshadow_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.pshadow_pipeline, NULL);
		vk.pshadow_pipeline = VK_NULL_HANDLE;
	}

	if (vk.ssao_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.ssao_pipeline, NULL);
		vk.ssao_pipeline = VK_NULL_HANDLE;
	}
	for (i = 0; i < 2; i++) {
		if (vk.ssao_blur_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.ssao_blur_pipelines[i], NULL);
			vk.ssao_blur_pipelines[i] = VK_NULL_HANDLE;
		}
	}
	if (vk.sunrays_extract_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.sunrays_extract_pipeline, NULL);
		vk.sunrays_extract_pipeline = VK_NULL_HANDLE;
	}
	if (vk.sunrays_blur_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.sunrays_blur_pipeline, NULL);
		vk.sunrays_blur_pipeline = VK_NULL_HANDLE;
	}
	if (vk.calclevels_first_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.calclevels_first_pipeline, NULL);
		vk.calclevels_first_pipeline = VK_NULL_HANDLE;
	}
	if (vk.calclevels_down_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.calclevels_down_pipeline, NULL);
		vk.calclevels_down_pipeline = VK_NULL_HANDLE;
	}
	if (vk.exposure_blend_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.exposure_blend_pipeline, NULL);
		vk.exposure_blend_pipeline = VK_NULL_HANDLE;
	}
	if (vk.tonemap_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.tonemap_pipeline, NULL);
		vk.tonemap_pipeline = VK_NULL_HANDLE;
	}
	if (vk.post_copy_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.post_copy_pipeline, NULL);
		vk.post_copy_pipeline = VK_NULL_HANDLE;
	}
}

void vk_shutdown(refShutdownCode_t code) {
	int i, j, k, l;

	if (qvkQueuePresentKHR == NULL) { // not fully initialized
		goto __cleanup;
	}

	vk_destroy_framebuffers();

	vk_destroy_pipelines(qtrue); // reset counter

	vk_destroy_render_passes();

	vk_destroy_attachments();

	vk_destroy_swapchain();

	if (vk.pipelineCache != VK_NULL_HANDLE) {
		qvkDestroyPipelineCache(vk.device, vk.pipelineCache, NULL);
		vk.pipelineCache = VK_NULL_HANDLE;
	}

	qvkDestroyCommandPool(vk.device, vk.command_pool, NULL);

	qvkDestroyDescriptorPool(vk.device, vk.descriptor_pool, NULL);

	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_sampler, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_uniform, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_storage, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_material, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_shadowmask, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_depthblur, NULL);
	qvkDestroyDescriptorSetLayout(vk.device, vk.set_layout_tonemap, NULL);

	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_storage, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_post_process, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_blend, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_lightall, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_shadowmask, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_depthblur, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_pshadow, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_ssao, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_sunrays_extract, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_sunrays_blur, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_calclevels, NULL);
	qvkDestroyPipelineLayout(vk.device, vk.pipeline_layout_tonemap, NULL);

	if (vk.shadow_sampler != VK_NULL_HANDLE) {
		qvkDestroySampler(vk.device, vk.shadow_sampler, NULL);
		vk.shadow_sampler = VK_NULL_HANDLE;
	}

#ifdef USE_VBO
	vk_release_vbo();
#endif

	vk_clean_staging_buffer();

	vk_release_geometry_buffers();

	vk_destroy_samplers();

	vk_destroy_sync_primitives();

	qvkDestroyBuffer(vk.device, vk.storage.buffer, NULL);
	qvkFreeMemory(vk.device, vk.storage.memory, NULL);

	for (i = 0; i < 3; i++) {
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				for (l = 0; l < 2; l++) {
					if (vk.modules.vert.gen[i][j][k][l] != VK_NULL_HANDLE) {
						qvkDestroyShaderModule(vk.device, vk.modules.vert.gen[i][j][k][l], NULL);
						vk.modules.vert.gen[i][j][k][l] = VK_NULL_HANDLE;
					}
				}
			}
		}
	}
	for (i = 0; i < 3; i++) {
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				if (vk.modules.frag.gen[i][j][k] != VK_NULL_HANDLE) {
					qvkDestroyShaderModule(vk.device, vk.modules.frag.gen[i][j][k], NULL);
					vk.modules.frag.gen[i][j][k] = VK_NULL_HANDLE;
				}
			}
		}
	}
	for (i = 0; i < 2; i++) {
		if (vk.modules.vert.light[i] != VK_NULL_HANDLE) {
			qvkDestroyShaderModule(vk.device, vk.modules.vert.light[i], NULL);
			vk.modules.vert.light[i] = VK_NULL_HANDLE;
		}
		if (vk.modules.vert.lightall[i] != VK_NULL_HANDLE) {
			qvkDestroyShaderModule(vk.device, vk.modules.vert.lightall[i], NULL);
			vk.modules.vert.lightall[i] = VK_NULL_HANDLE;
		}
		if (vk.modules.frag.lightall[i] != VK_NULL_HANDLE) {
			qvkDestroyShaderModule(vk.device, vk.modules.frag.lightall[i], NULL);
			vk.modules.frag.lightall[i] = VK_NULL_HANDLE;
		}
		if (vk.modules.vert.light_mat[i] != VK_NULL_HANDLE) {
			qvkDestroyShaderModule(vk.device, vk.modules.vert.light_mat[i], NULL);
			vk.modules.vert.light_mat[i] = VK_NULL_HANDLE;
		}
		for (j = 0; j < 2; j++) {
			if (vk.modules.frag.light[i][j] != VK_NULL_HANDLE) {
				qvkDestroyShaderModule(vk.device, vk.modules.frag.light[i][j], NULL);
				vk.modules.frag.light[i][j] = VK_NULL_HANDLE;
			}
			if (vk.modules.frag.light_mat[i][j] != VK_NULL_HANDLE) {
				qvkDestroyShaderModule(vk.device, vk.modules.frag.light_mat[i][j], NULL);
				vk.modules.frag.light_mat[i][j] = VK_NULL_HANDLE;
			}
		}
	}

	for (i = 0; i < 2; i++) {
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				qvkDestroyShaderModule(vk.device, vk.modules.vert.ident1[i][j][k], NULL);
				vk.modules.vert.ident1[i][j][k] = VK_NULL_HANDLE;
			}
			qvkDestroyShaderModule(vk.device, vk.modules.frag.ident1[i][j], NULL);
			vk.modules.frag.ident1[i][j] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < 2; i++) {
		for (j = 0; j < 2; j++) {
			for (k = 0; k < 2; k++) {
				qvkDestroyShaderModule(vk.device, vk.modules.vert.fixed[i][j][k], NULL);
				vk.modules.vert.fixed[i][j][k] = VK_NULL_HANDLE;
			}
			qvkDestroyShaderModule(vk.device, vk.modules.frag.fixed[i][j], NULL);
			vk.modules.frag.fixed[i][j] = VK_NULL_HANDLE;
		}
	}

	for (i = 0; i < 1; i++) {
		for (j = 0; j < 2; j++) {
			qvkDestroyShaderModule(vk.device, vk.modules.frag.ent[i][j], NULL);
			vk.modules.frag.ent[i][j] = VK_NULL_HANDLE;
		}
	}

	qvkDestroyShaderModule(vk.device, vk.modules.frag.gen0_df, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.color_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.color_vs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.fog_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.fog_fs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.dot_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.dot_fs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.bloom_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.blur_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.blend_fs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.gamma_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.gamma_fs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.shadowfill_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.shadowfill_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.shadowfill_atest_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.shadowfill_atest_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.depth_resolve_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.shadowmask_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.depthblur_h_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.depthblur_v_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.pshadow_vs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.pshadow_fs, NULL);

	qvkDestroyShaderModule(vk.device, vk.modules.ssao_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.sunrays_extract_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.sunrays_blur_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.calclevels_first_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.calclevels_down_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.tonemap_fs, NULL);
	qvkDestroyShaderModule(vk.device, vk.modules.post_copy_fs, NULL);

__cleanup:
	if (vk.device != VK_NULL_HANDLE) {
		qvkDestroyDevice(vk.device, NULL);
	}

	deinit_device_functions();

	Com_Memset(&vk, 0, sizeof(vk));
	Com_Memset(&vk_world, 0, sizeof(vk_world));

	if (code != REF_KEEP_CONTEXT) {
		vk_destroy_instance();
		deinit_instance_functions();
	}
}

void vk_wait_idle(void) {
	VK_CHECK(qvkDeviceWaitIdle(vk.device));
}

void vk_queue_wait_idle(void) {
	VK_CHECK(qvkQueueWaitIdle(vk.queue));
}

void vk_release_resources(void) {
	int i, j;

	vk_wait_idle();

	for (i = 0; i < vk_world.num_image_chunks; i++)
		qvkFreeMemory(vk.device, vk_world.image_chunks[i].memory, NULL);

	vk_clean_staging_buffer();

	// vk_destroy_samplers();

	for (i = vk.pipelines_world_base; i < vk.pipelines_count; i++) {
		for (j = 0; j < RENDER_PASS_COUNT; j++) {
			if (vk.pipelines[i].handle[j] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.pipelines[i].handle[j], NULL);
				vk.pipelines[i].handle[j] = VK_NULL_HANDLE;
				vk.pipeline_create_count--;
			}
		}
		Com_Memset(&vk.pipelines[i], 0, sizeof(vk.pipelines[0]));
	}
	vk.pipelines_count = vk.pipelines_world_base;

	VK_CHECK(qvkResetDescriptorPool(vk.device, vk.descriptor_pool, 0));

	if (vk_world.num_image_chunks > 1) {
		// if we allocated more than 2 image chunks - use doubled default size
		vk.image_chunk_size = (IMAGE_CHUNK_SIZE * 2);
	}
#if 0 // do not reduce chunk size
	else if ( vk_world.num_image_chunks == 1 ) {
		// otherwise set to default if used less than a half
		if ( vk_world.image_chunks[0].used < ( IMAGE_CHUNK_SIZE - (IMAGE_CHUNK_SIZE / 10) ) ) {
			vk.image_chunk_size = IMAGE_CHUNK_SIZE;
		}
	}
#endif

	Com_Memset(&vk_world, 0, sizeof(vk_world));

	// Reset geometry buffers offsets
	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		vk.tess[i].uniform_read_offset = 0;
		vk.tess[i].vertex_buffer_offset = 0;
	}

	Com_Memset(vk.cmd->buf_offset, 0, sizeof(vk.cmd->buf_offset));
	Com_Memset(vk.cmd->vbo_offset, 0, sizeof(vk.cmd->vbo_offset));

	Com_Memset(&vk.stats, 0, sizeof(vk.stats));
}

#if 0
static void record_buffer_memory_barrier(VkCommandBuffer cb, VkBuffer buffer, VkDeviceSize size, VkDeviceSize offset,
		VkPipelineStageFlags src_stages, VkPipelineStageFlags dst_stages,
		VkAccessFlags src_access, VkAccessFlags dst_access) {

	VkBufferMemoryBarrier barrier;
	barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
	barrier.pNext = NULL;
	barrier.srcAccessMask = src_access;
	barrier.dstAccessMask = dst_access;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer = buffer;
	barrier.offset = offset;
	barrier.size = size;

	qvkCmdPipelineBarrier( cb, src_stages, dst_stages, 0, 0, NULL, 1, &barrier, 0, NULL );
}
#endif

void vk_create_image(image_t *image, int width, int height, int mip_levels) {

	VkFormat format = image->internalFormat;

	if (image->handle) {
		qvkDestroyImage(vk.device, image->handle, NULL);
		image->handle = VK_NULL_HANDLE;
	}

	if (image->view) {
		qvkDestroyImageView(vk.device, image->view, NULL);
		image->view = VK_NULL_HANDLE;
	}

	// create image
	{
		VkImageCreateInfo desc;

		desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.imageType = VK_IMAGE_TYPE_2D;
		desc.format = format;
		desc.extent.width = width;
		desc.extent.height = height;
		desc.extent.depth = 1;
		desc.mipLevels = mip_levels;
		desc.arrayLayers = 1;
		desc.samples = VK_SAMPLE_COUNT_1_BIT;
		desc.tiling = VK_IMAGE_TILING_OPTIMAL;
		desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		desc.queueFamilyIndexCount = 0;
		desc.pQueueFamilyIndices = NULL;
		desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VK_CHECK(qvkCreateImage(vk.device, &desc, NULL, &image->handle));

		allocate_and_bind_image_memory(image->handle);
	}

	// create image view
	{
		VkImageViewCreateInfo desc;

		desc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		desc.pNext = NULL;
		desc.flags = 0;
		desc.image = image->handle;
		desc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		desc.format = format;
		desc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		desc.subresourceRange.baseMipLevel = 0;
		desc.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
		desc.subresourceRange.baseArrayLayer = 0;
		desc.subresourceRange.layerCount = 1;

		VK_CHECK(qvkCreateImageView(vk.device, &desc, NULL, &image->view));
	}

	// create associated descriptor set
	if (image->descriptor == VK_NULL_HANDLE) {
		VkDescriptorSetAllocateInfo desc;

		desc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		desc.pNext = NULL;
		desc.descriptorPool = vk.descriptor_pool;
		desc.descriptorSetCount = 1;
		desc.pSetLayouts = &vk.set_layout_sampler;

		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &desc, &image->descriptor));
	}

	vk_update_descriptor_set(image, mip_levels > 1 ? qtrue : qfalse);

	SET_OBJECT_NAME(image->handle, image->imgName, VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_EXT);
	SET_OBJECT_NAME(image->view, image->imgName, VK_DEBUG_REPORT_OBJECT_TYPE_IMAGE_VIEW_EXT);
	SET_OBJECT_NAME(image->descriptor, image->imgName, VK_DEBUG_REPORT_OBJECT_TYPE_DESCRIPTOR_SET_EXT);
}

static const byte *resample_image_data(const int target_format, const byte *data, const int data_size,
									   int *bytes_per_pixel) {
	byte *buffer;
	uint16_t *p;
	int i, n;

	switch (target_format) {
	case VK_FORMAT_B4G4R4A4_UNORM_PACK16:
		buffer = (byte *)ri.Hunk_AllocateTempMemory(data_size / 2);
		p = (uint16_t *)buffer;
		for (i = 0; i < data_size; i += 4, p++) {
			byte r = data[i + 0];
			byte g = data[i + 1];
			byte b = data[i + 2];
			byte a = data[i + 3];
			*p = (uint32_t)((a / 255.0) * 15.0 + 0.5) | ((uint32_t)((r / 255.0) * 15.0 + 0.5) << 4) |
				 ((uint32_t)((g / 255.0) * 15.0 + 0.5) << 8) | ((uint32_t)((b / 255.0) * 15.0 + 0.5) << 12);
		}
		*bytes_per_pixel = 2;
		return buffer; // must be freed after upload!

	case VK_FORMAT_A1R5G5B5_UNORM_PACK16:
		buffer = (byte *)ri.Hunk_AllocateTempMemory(data_size / 2);
		p = (uint16_t *)buffer;
		for (i = 0; i < data_size; i += 4, p++) {
			byte r = data[i + 0];
			byte g = data[i + 1];
			byte b = data[i + 2];
			*p = (uint32_t)((b / 255.0) * 31.0 + 0.5) | ((uint32_t)((g / 255.0) * 31.0 + 0.5) << 5) |
				 ((uint32_t)((r / 255.0) * 31.0 + 0.5) << 10) | (1 << 15);
		}
		*bytes_per_pixel = 2;
		return buffer; // must be freed after upload!

	case VK_FORMAT_B8G8R8A8_UNORM:
		buffer = (byte *)ri.Hunk_AllocateTempMemory(data_size);
		for (i = 0; i < data_size; i += 4) {
			buffer[i + 0] = data[i + 2];
			buffer[i + 1] = data[i + 1];
			buffer[i + 2] = data[i + 0];
			buffer[i + 3] = data[i + 3];
		}
		*bytes_per_pixel = 4;
		return buffer;

	case VK_FORMAT_R8G8B8_UNORM: {
		buffer = (byte *)ri.Hunk_AllocateTempMemory((data_size * 3) / 4);
		for (i = 0, n = 0; i < data_size; i += 4, n += 3) {
			buffer[n + 0] = data[i + 0];
			buffer[n + 1] = data[i + 1];
			buffer[n + 2] = data[i + 2];
		}
		*bytes_per_pixel = 3;
		return buffer;
	}

	case VK_FORMAT_R16G16B16A16_SFLOAT:
		*bytes_per_pixel = 8;
		return data;

	default:
		*bytes_per_pixel = 4;
		return data;
	}
}

qboolean vk_format_is_compressed(VkFormat format) {
	switch (format) {
	case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
	case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
	case VK_FORMAT_BC2_UNORM_BLOCK:
	case VK_FORMAT_BC2_SRGB_BLOCK:
	case VK_FORMAT_BC3_UNORM_BLOCK:
	case VK_FORMAT_BC3_SRGB_BLOCK:
	case VK_FORMAT_BC4_UNORM_BLOCK:
	case VK_FORMAT_BC4_SNORM_BLOCK:
	case VK_FORMAT_BC5_UNORM_BLOCK:
	case VK_FORMAT_BC5_SNORM_BLOCK:
	case VK_FORMAT_BC6H_UFLOAT_BLOCK:
	case VK_FORMAT_BC6H_SFLOAT_BLOCK:
	case VK_FORMAT_BC7_UNORM_BLOCK:
	case VK_FORMAT_BC7_SRGB_BLOCK:
		return qtrue;
	default:
		return qfalse;
	}
}

static int vk_format_block_size(VkFormat format) {
	switch (format) {
	case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
	case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
	case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
	case VK_FORMAT_BC4_UNORM_BLOCK:
	case VK_FORMAT_BC4_SNORM_BLOCK:
		return 8;
	case VK_FORMAT_BC2_UNORM_BLOCK:
	case VK_FORMAT_BC2_SRGB_BLOCK:
	case VK_FORMAT_BC3_UNORM_BLOCK:
	case VK_FORMAT_BC3_SRGB_BLOCK:
	case VK_FORMAT_BC5_UNORM_BLOCK:
	case VK_FORMAT_BC5_SNORM_BLOCK:
	case VK_FORMAT_BC6H_UFLOAT_BLOCK:
	case VK_FORMAT_BC6H_SFLOAT_BLOCK:
	case VK_FORMAT_BC7_UNORM_BLOCK:
	case VK_FORMAT_BC7_SRGB_BLOCK:
		return 16;
	default:
		return 4;
	}
}

qboolean vk_format_is_sampled_supported(VkFormat format) {
	VkFormatProperties props;
	if (!vk.physical_device)
		return qfalse;
	qvkGetPhysicalDeviceFormatProperties(vk.physical_device, format, &props);
	return (props.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0 ? qtrue : qfalse;
}

void vk_upload_image_data(image_t *image, int x, int y, int width, int height, int mipmaps, const byte *pixels,
						  int size, qboolean update) {

	VkCommandBuffer command_buffer;
	VkBufferImageCopy regions[16];
	VkBufferImageCopy region;
	const byte *buf;
	int n;
	qboolean compressed = vk_format_is_compressed(image->internalFormat);
	int block_size = compressed ? vk_format_block_size(image->internalFormat) : 0;

	int num_regions = 0;
	int buffer_size = 0;

	buf = compressed ? pixels : resample_image_data(image->internalFormat, pixels, size, &n /*bpp*/);

	while (qtrue) {
		int mip_bytes;

		if (compressed) {
			mip_bytes = ((width + 3) / 4) * ((height + 3) / 4) * block_size;
			if (buffer_size + mip_bytes > size)
				break;
		} else {
			mip_bytes = width * height * n;
		}

		Com_Memset(&region, 0, sizeof(region));
		region.bufferOffset = buffer_size;
		region.bufferRowLength = 0;
		region.bufferImageHeight = 0;
		region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		region.imageSubresource.mipLevel = num_regions;
		region.imageSubresource.baseArrayLayer = 0;
		region.imageSubresource.layerCount = 1;
		region.imageOffset.x = x;
		region.imageOffset.y = y;
		region.imageOffset.z = 0;
		region.imageExtent.width = width;
		region.imageExtent.height = height;
		region.imageExtent.depth = 1;

		regions[num_regions] = region;
		num_regions++;

		buffer_size += mip_bytes;

		if (num_regions >= mipmaps || (width == 1 && height == 1) || num_regions >= ARRAY_LEN(regions))
			break;

		x >>= 1;
		y >>= 1;

		width >>= 1;
		if (width < 1)
			width = 1;

		height >>= 1;
		if (height < 1)
			height = 1;
	}

	if (num_regions == 0) {
		if (buf != pixels) {
			ri.Hunk_FreeTempMemory((void *)buf);
		}
		return;
	}

#ifdef USE_UPLOAD_QUEUE
	if (vk_wait_staging_buffer()) {
		// wait for vkQueueSubmit() completion before new upload
	}

	if (vk.staging_buffer.size - vk.staging_buffer.offset < buffer_size) {
		// try to flush staging buffer and reset offset
		vk_flush_staging_buffer(qfalse);
	}

	if (vk.staging_buffer.size /* - vk_world.staging_buffer_offset */ < buffer_size) {
		// if still not enough - reallocate staging buffer
		vk_alloc_staging_buffer(buffer_size);
	}

	for (n = 0; n < num_regions; n++) {
		regions[n].bufferOffset += vk.staging_buffer.offset;
	}

	Com_Memcpy(vk.staging_buffer.ptr + vk.staging_buffer.offset, buf, buffer_size);

	if (vk.staging_buffer.offset == 0) {
		VkCommandBufferBeginInfo begin_info;
		begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		begin_info.pNext = NULL;
		begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		begin_info.pInheritanceInfo = NULL;
		VK_CHECK(qvkBeginCommandBuffer(vk.staging_command_buffer, &begin_info));
	}

	// ri.Printf( PRINT_WARNING, "batch @%6i + %i %s \n", (int)vk_world.staging_buffer_offset, (int)buffer_size,
	// image->imgName );
	vk.staging_buffer.offset += buffer_size;

	command_buffer = vk.staging_command_buffer;

	if (update) {
		record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
									   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									   0, 0);
	} else {
		record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
									   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									   VK_PIPELINE_STAGE_HOST_BIT, 0);
	}

	qvkCmdCopyBufferToImage(command_buffer, vk.staging_buffer.handle, image->handle,
							VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, num_regions, regions);

	// final transition after upload comleted
	record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
								   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0,
								   0);
#else
	if (vk.staging_buffer.size < buffer_size) {
		vk_alloc_staging_buffer(buffer_size);
	}

	Com_Memcpy(vk.staging_buffer.ptr, buf, buffer_size);

	command_buffer = begin_command_buffer();
	// record_buffer_memory_barrier( command_buffer, vk_world.staging_buffer, VK_WHOLE_SIZE, 0,
	// VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_HOST_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT
	// );
	if (update) {
		record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
									   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									   0, 0);
	} else {
		record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
									   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
									   VK_PIPELINE_STAGE_HOST_BIT, 0);
	}
	qvkCmdCopyBufferToImage(command_buffer, vk.staging_buffer.handle, image->handle,
							VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, num_regions, regions);
	record_image_layout_transition(command_buffer, image->handle, VK_IMAGE_ASPECT_COLOR_BIT,
								   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0,
								   0);
	end_command_buffer(command_buffer, __func__);
#endif

	if (buf != pixels) {
		ri.Hunk_FreeTempMemory((void *)buf);
	}
}

void vk_update_descriptor_set(image_t *image, qboolean mipmap) {
	Vk_Sampler_Def sampler_def;
	VkDescriptorImageInfo image_info;
	VkWriteDescriptorSet descriptor_write;

	Com_Memset(&sampler_def, 0, sizeof(sampler_def));

	sampler_def.address_mode = image->wrapClampMode;

	if (mipmap) {
		sampler_def.gl_mag_filter = gl_filter_max;
		sampler_def.gl_min_filter = gl_filter_min;
	} else {
		sampler_def.gl_mag_filter = GL_LINEAR;
		sampler_def.gl_min_filter = GL_LINEAR;
		// no anisotropy without mipmaps
		sampler_def.noAnisotropy = qtrue;
	}

	image_info.sampler = vk_find_sampler(&sampler_def);
	image_info.imageView = image->view;
	image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	descriptor_write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	descriptor_write.dstSet = image->descriptor;
	descriptor_write.dstBinding = 0;
	descriptor_write.dstArrayElement = 0;
	descriptor_write.descriptorCount = 1;
	descriptor_write.pNext = NULL;
	descriptor_write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	descriptor_write.pImageInfo = &image_info;
	descriptor_write.pBufferInfo = NULL;
	descriptor_write.pTexelBufferView = NULL;

	qvkUpdateDescriptorSets(vk.device, 1, &descriptor_write, 0, NULL);
}

void vk_destroy_image_resources(VkImage *image, VkImageView *imageView) {
	if (image != NULL) {
		if (*image != VK_NULL_HANDLE) {
			qvkDestroyImage(vk.device, *image, NULL);
			*image = VK_NULL_HANDLE;
		}
	}
	if (imageView != NULL) {
		if (*imageView != VK_NULL_HANDLE) {
			qvkDestroyImageView(vk.device, *imageView, NULL);
			*imageView = VK_NULL_HANDLE;
		}
	}
}

static void set_shader_stage_desc(VkPipelineShaderStageCreateInfo *desc, VkShaderStageFlagBits stage,
								  VkShaderModule shader_module, const char *entry) {
	desc->sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	desc->pNext = NULL;
	desc->flags = 0;
	desc->stage = stage;
	desc->module = shader_module;
	desc->pName = entry;
	desc->pSpecializationInfo = NULL;
}

#define FORMAT_DEPTH(format, r_bits, g_bits, b_bits)                                                                   \
	case (VK_FORMAT_##format):                                                                                         \
		*r = r_bits;                                                                                                   \
		*b = b_bits;                                                                                                   \
		*g = g_bits;                                                                                                   \
		return qtrue;
static qboolean vk_surface_format_color_depth(VkFormat format, int *r, int *g, int *b) {
	switch (format) {
		// Common formats from https://vulkan.gpuinfo.org/listsurfaceformats.php
		FORMAT_DEPTH(B8G8R8A8_UNORM, 255, 255, 255)
		FORMAT_DEPTH(B8G8R8A8_SRGB, 255, 255, 255)
		FORMAT_DEPTH(A2B10G10R10_UNORM_PACK32, 1023, 1023, 1023)
		FORMAT_DEPTH(R8G8B8A8_UNORM, 255, 255, 255)
		FORMAT_DEPTH(R8G8B8A8_SRGB, 255, 255, 255)
		FORMAT_DEPTH(A2R10G10B10_UNORM_PACK32, 1023, 1023, 1023)
		FORMAT_DEPTH(R5G6B5_UNORM_PACK16, 31, 63, 31)
		FORMAT_DEPTH(R8G8B8A8_SNORM, 255, 255, 255)
		FORMAT_DEPTH(A8B8G8R8_UNORM_PACK32, 255, 255, 255)
		FORMAT_DEPTH(A8B8G8R8_SNORM_PACK32, 255, 255, 255)
		FORMAT_DEPTH(A8B8G8R8_SRGB_PACK32, 255, 255, 255)
		FORMAT_DEPTH(R16G16B16A16_UNORM, 65535, 65535, 65535)
		FORMAT_DEPTH(R16G16B16A16_SNORM, 65535, 65535, 65535)
		FORMAT_DEPTH(B5G6R5_UNORM_PACK16, 31, 63, 31)
		FORMAT_DEPTH(B8G8R8A8_SNORM, 255, 255, 255)
		FORMAT_DEPTH(R4G4B4A4_UNORM_PACK16, 15, 15, 15)
		FORMAT_DEPTH(B4G4R4A4_UNORM_PACK16, 15, 15, 15)
		FORMAT_DEPTH(A1R5G5B5_UNORM_PACK16, 31, 31, 31)
		FORMAT_DEPTH(R5G5B5A1_UNORM_PACK16, 31, 31, 31)
		FORMAT_DEPTH(B5G5R5A1_UNORM_PACK16, 31, 31, 31)
	default:
		*r = 255;
		*g = 255;
		*b = 255;
		return qfalse;
	}
}

void vk_create_post_process_pipeline(int program_index, uint32_t width, uint32_t height) {
	VkPipelineShaderStageCreateInfo shader_stages[2];
	VkPipelineVertexInputStateCreateInfo vertex_input_state;
	VkPipelineInputAssemblyStateCreateInfo input_assembly_state;
	VkPipelineRasterizationStateCreateInfo rasterization_state;
	VkPipelineDepthStencilStateCreateInfo depth_stencil_state;
	VkPipelineViewportStateCreateInfo viewport_state;
	VkPipelineMultisampleStateCreateInfo multisample_state;
	VkPipelineColorBlendStateCreateInfo blend_state;
	VkPipelineColorBlendAttachmentState attachment_blend_state;
	VkGraphicsPipelineCreateInfo create_info;
	VkViewport viewport;
	VkRect2D scissor;
	VkSpecializationMapEntry spec_entries[11];
	VkSpecializationInfo frag_spec_info;
	VkPipeline *pipeline;
	VkShaderModule fsmodule;
	VkRenderPass renderpass;
	VkPipelineLayout layout;
	VkSampleCountFlagBits samples;
	const char *pipeline_name;
	qboolean blend;

	struct FragSpecData {
		float gamma;
		float overbright;
		float greyscale;
		float bloom_threshold;
		float bloom_intensity;
		int bloom_threshold_mode;
		int bloom_modulate;
		int dither;
		int depth_r;
		int depth_g;
		int depth_b;
	} frag_spec_data;

	switch (program_index) {
	case 1: // bloom extraction
		pipeline = &vk.bloom_extract_pipeline;
		fsmodule = vk.modules.bloom_fs;
		renderpass = vk.render_pass.bloom_extract;
		layout = vk.pipeline_layout_post_process;
		samples = VK_SAMPLE_COUNT_1_BIT;
		pipeline_name = "bloom extraction pipeline";
		blend = qfalse;
		break;
	case 2: // final bloom blend
		pipeline = &vk.bloom_blend_pipeline;
		fsmodule = vk.modules.blend_fs;
		renderpass = vk.render_pass.post_bloom;
		layout = vk.pipeline_layout_blend;
		samples = vkSamples;
		pipeline_name = "bloom blend pipeline";
		blend = qtrue;
		break;
	case 3: // capture buffer extraction
		pipeline = &vk.capture_pipeline;
		fsmodule = vk.modules.gamma_fs;
		renderpass = vk.render_pass.capture;
		layout = vk.pipeline_layout_post_process;
		samples = VK_SAMPLE_COUNT_1_BIT;
		pipeline_name = "capture buffer pipeline";
		blend = qfalse;
		break;
	default: // gamma correction
		pipeline = &vk.gamma_pipeline;
		fsmodule = vk.modules.gamma_fs;
		renderpass = vk.render_pass.gamma;
		layout = vk.pipeline_layout_post_process;
		samples = VK_SAMPLE_COUNT_1_BIT;
		pipeline_name = "gamma-correction pipeline";
		blend = qfalse;
		break;
	}

	if (*pipeline != VK_NULL_HANDLE) {
		vk_wait_idle();
		qvkDestroyPipeline(vk.device, *pipeline, NULL);
		*pipeline = VK_NULL_HANDLE;
	}

	vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertex_input_state.pNext = NULL;
	vertex_input_state.flags = 0;
	vertex_input_state.vertexBindingDescriptionCount = 0;
	vertex_input_state.pVertexBindingDescriptions = NULL;
	vertex_input_state.vertexAttributeDescriptionCount = 0;
	vertex_input_state.pVertexBindingDescriptions = NULL;

	// shaders
	set_shader_stage_desc(shader_stages + 0, VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
	set_shader_stage_desc(shader_stages + 1, VK_SHADER_STAGE_FRAGMENT_BIT, fsmodule, "main");

	frag_spec_data.gamma = 1.0 / (r_gamma->value);
	frag_spec_data.overbright = (float)(1 << tr.overbrightBits);
	frag_spec_data.greyscale = r_greyscale->value;
	frag_spec_data.bloom_threshold = r_bloom_threshold->value;
	frag_spec_data.bloom_intensity = r_bloom_intensity->value;
	frag_spec_data.bloom_threshold_mode = r_bloom_threshold_mode->integer;
	frag_spec_data.bloom_modulate = r_bloom_modulate->integer;
	frag_spec_data.dither = r_dither->integer;

	if (!vk_surface_format_color_depth(vk.present_format.format, &frag_spec_data.depth_r, &frag_spec_data.depth_g,
									   &frag_spec_data.depth_b))
		ri.Printf(PRINT_ALL, "Format %s not recognized, dither to assume 8bpc\n",
				  vk_format_string(vk.base_format.format));

	spec_entries[0].constantID = 0;
	spec_entries[0].offset = offsetof(struct FragSpecData, gamma);
	spec_entries[0].size = sizeof(frag_spec_data.gamma);

	spec_entries[1].constantID = 1;
	spec_entries[1].offset = offsetof(struct FragSpecData, overbright);
	spec_entries[1].size = sizeof(frag_spec_data.overbright);

	spec_entries[2].constantID = 2;
	spec_entries[2].offset = offsetof(struct FragSpecData, greyscale);
	spec_entries[2].size = sizeof(frag_spec_data.greyscale);

	spec_entries[3].constantID = 3;
	spec_entries[3].offset = offsetof(struct FragSpecData, bloom_threshold);
	spec_entries[3].size = sizeof(frag_spec_data.bloom_threshold);

	spec_entries[4].constantID = 4;
	spec_entries[4].offset = offsetof(struct FragSpecData, bloom_intensity);
	spec_entries[4].size = sizeof(frag_spec_data.bloom_intensity);

	spec_entries[5].constantID = 5;
	spec_entries[5].offset = offsetof(struct FragSpecData, bloom_threshold_mode);
	spec_entries[5].size = sizeof(frag_spec_data.bloom_threshold_mode);

	spec_entries[6].constantID = 6;
	spec_entries[6].offset = offsetof(struct FragSpecData, bloom_modulate);
	spec_entries[6].size = sizeof(frag_spec_data.bloom_modulate);

	spec_entries[7].constantID = 7;
	spec_entries[7].offset = offsetof(struct FragSpecData, dither);
	spec_entries[7].size = sizeof(frag_spec_data.dither);

	spec_entries[8].constantID = 8;
	spec_entries[8].offset = offsetof(struct FragSpecData, depth_r);
	spec_entries[8].size = sizeof(frag_spec_data.depth_r);

	spec_entries[9].constantID = 9;
	spec_entries[9].offset = offsetof(struct FragSpecData, depth_g);
	spec_entries[9].size = sizeof(frag_spec_data.depth_g);

	spec_entries[10].constantID = 10;
	spec_entries[10].offset = offsetof(struct FragSpecData, depth_b);
	spec_entries[10].size = sizeof(frag_spec_data.depth_b);

	frag_spec_info.mapEntryCount = 11;
	frag_spec_info.pMapEntries = spec_entries;
	frag_spec_info.dataSize = sizeof(frag_spec_data);
	frag_spec_info.pData = &frag_spec_data;

	shader_stages[1].pSpecializationInfo = &frag_spec_info;

	//
	// Primitive assembly.
	//
	input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	input_assembly_state.pNext = NULL;
	input_assembly_state.flags = 0;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
	input_assembly_state.primitiveRestartEnable = VK_FALSE;

	//
	// Viewport.
	//
	if (program_index == 0) {
		// gamma correction
		viewport.x = 0.0 + vk.blitX0;
		viewport.y = 0.0 + vk.blitY0;
		viewport.width = gls.windowWidth - vk.blitX0 * 2;
		viewport.height = gls.windowHeight - vk.blitY0 * 2;
	} else {
		// other post-processing
		viewport.x = 0.0;
		viewport.y = 0.0;
		viewport.width = width;
		viewport.height = height;
	}

	viewport.minDepth = 0.0;
	viewport.maxDepth = 1.0;

	scissor.offset.x = viewport.x;
	scissor.offset.y = viewport.y;
	scissor.extent.width = viewport.width;
	scissor.extent.height = viewport.height;

	viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport_state.pNext = NULL;
	viewport_state.flags = 0;
	viewport_state.viewportCount = 1;
	viewport_state.pViewports = &viewport;
	viewport_state.scissorCount = 1;
	viewport_state.pScissors = &scissor;

	//
	// Rasterization.
	//
	rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization_state.pNext = NULL;
	rasterization_state.flags = 0;
	rasterization_state.depthClampEnable = VK_FALSE;
	rasterization_state.rasterizerDiscardEnable = VK_FALSE;
	rasterization_state.polygonMode = VK_POLYGON_MODE_FILL;
	// rasterization_state.cullMode = VK_CULL_MODE_BACK_BIT; // VK_CULL_MODE_NONE;
	rasterization_state.cullMode = VK_CULL_MODE_NONE;
	rasterization_state.frontFace = VK_FRONT_FACE_CLOCKWISE; // Q3 defaults to clockwise vertex order
	rasterization_state.depthBiasEnable = VK_FALSE;
	rasterization_state.depthBiasConstantFactor = 0.0f;
	rasterization_state.depthBiasClamp = 0.0f;
	rasterization_state.depthBiasSlopeFactor = 0.0f;
	rasterization_state.lineWidth = 1.0f;

	multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample_state.pNext = NULL;
	multisample_state.flags = 0;
	multisample_state.rasterizationSamples = samples;
	multisample_state.sampleShadingEnable = VK_FALSE;
	multisample_state.minSampleShading = 1.0f;
	multisample_state.pSampleMask = NULL;
	multisample_state.alphaToCoverageEnable = VK_FALSE;
	multisample_state.alphaToOneEnable = VK_FALSE;

	Com_Memset(&attachment_blend_state, 0, sizeof(attachment_blend_state));
	attachment_blend_state.colorWriteMask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	if (blend) {
		attachment_blend_state.blendEnable = VK_TRUE;
		attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
		attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
	} else {
		attachment_blend_state.blendEnable = VK_FALSE;
	}

	blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend_state.pNext = NULL;
	blend_state.flags = 0;
	blend_state.logicOpEnable = VK_FALSE;
	blend_state.logicOp = VK_LOGIC_OP_COPY;
	blend_state.attachmentCount = 1;
	blend_state.pAttachments = &attachment_blend_state;
	blend_state.blendConstants[0] = 0.0f;
	blend_state.blendConstants[1] = 0.0f;
	blend_state.blendConstants[2] = 0.0f;
	blend_state.blendConstants[3] = 0.0f;

	Com_Memset(&depth_stencil_state, 0, sizeof(depth_stencil_state));

	depth_stencil_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depth_stencil_state.pNext = NULL;
	depth_stencil_state.flags = 0;
	depth_stencil_state.depthTestEnable = VK_FALSE;
	depth_stencil_state.depthWriteEnable = VK_FALSE;
	depth_stencil_state.depthCompareOp = VK_COMPARE_OP_NEVER;
	depth_stencil_state.depthBoundsTestEnable = VK_FALSE;
	depth_stencil_state.stencilTestEnable = VK_FALSE;
	depth_stencil_state.minDepthBounds = 0.0f;
	depth_stencil_state.maxDepthBounds = 1.0f;

	create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	create_info.pNext = NULL;
	create_info.flags = 0;
	create_info.stageCount = 2;
	create_info.pStages = shader_stages;
	create_info.pVertexInputState = &vertex_input_state;
	create_info.pInputAssemblyState = &input_assembly_state;
	create_info.pTessellationState = NULL;
	create_info.pViewportState = &viewport_state;
	create_info.pRasterizationState = &rasterization_state;
	create_info.pMultisampleState = &multisample_state;
	create_info.pDepthStencilState = (program_index == 2) ? &depth_stencil_state : NULL;
	create_info.pDepthStencilState = &depth_stencil_state;
	create_info.pColorBlendState = &blend_state;
	create_info.pDynamicState = NULL;
	create_info.layout = layout;
	create_info.renderPass = renderpass;
	create_info.subpass = 0;
	create_info.basePipelineHandle = VK_NULL_HANDLE;
	create_info.basePipelineIndex = -1;

	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &create_info, NULL, pipeline));

	SET_OBJECT_NAME(*pipeline, pipeline_name, VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_EXT);
}

void vk_create_blur_pipeline(uint32_t index, uint32_t width, uint32_t height, qboolean horizontal_pass) {
	VkPipelineShaderStageCreateInfo shader_stages[2];
	VkPipelineVertexInputStateCreateInfo vertex_input_state;
	VkPipelineInputAssemblyStateCreateInfo input_assembly_state;
	VkPipelineRasterizationStateCreateInfo rasterization_state;
	VkPipelineViewportStateCreateInfo viewport_state;
	VkPipelineMultisampleStateCreateInfo multisample_state;
	VkPipelineColorBlendStateCreateInfo blend_state;
	VkPipelineColorBlendAttachmentState attachment_blend_state;
	VkGraphicsPipelineCreateInfo create_info;
	VkViewport viewport;
	VkRect2D scissor;
	float frag_spec_data[3]; // x-offset, y-offset, correction
	VkSpecializationMapEntry spec_entries[3];
	VkSpecializationInfo frag_spec_info;
	VkPipeline *pipeline;

	pipeline = &vk.blur_pipeline[index];

	if (*pipeline != VK_NULL_HANDLE) {
		vk_wait_idle();
		qvkDestroyPipeline(vk.device, *pipeline, NULL);
		*pipeline = VK_NULL_HANDLE;
	}

	vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertex_input_state.pNext = NULL;
	vertex_input_state.flags = 0;
	vertex_input_state.vertexBindingDescriptionCount = 0;
	vertex_input_state.pVertexBindingDescriptions = NULL;
	vertex_input_state.vertexAttributeDescriptionCount = 0;
	vertex_input_state.pVertexBindingDescriptions = NULL;

	// shaders
	set_shader_stage_desc(shader_stages + 0, VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
	set_shader_stage_desc(shader_stages + 1, VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.blur_fs, "main");

	frag_spec_data[0] = 1.2 / (float)width;	 // x offset
	frag_spec_data[1] = 1.2 / (float)height; // y offset
	frag_spec_data[2] = 1.0;				 // intensity?

	if (horizontal_pass) {
		frag_spec_data[1] = 0.0;
	} else {
		frag_spec_data[0] = 0.0;
	}

	spec_entries[0].constantID = 0;
	spec_entries[0].offset = 0 * sizeof(float);
	spec_entries[0].size = sizeof(float);

	spec_entries[1].constantID = 1;
	spec_entries[1].offset = 1 * sizeof(float);
	spec_entries[1].size = sizeof(float);

	spec_entries[2].constantID = 2;
	spec_entries[2].offset = 2 * sizeof(float);
	spec_entries[2].size = sizeof(float);

	frag_spec_info.mapEntryCount = 3;
	frag_spec_info.pMapEntries = spec_entries;
	frag_spec_info.dataSize = 3 * sizeof(float);
	frag_spec_info.pData = &frag_spec_data[0];

	shader_stages[1].pSpecializationInfo = &frag_spec_info;

	//
	// Primitive assembly.
	//
	input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	input_assembly_state.pNext = NULL;
	input_assembly_state.flags = 0;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
	input_assembly_state.primitiveRestartEnable = VK_FALSE;

	//
	// Viewport.
	//
	viewport.x = 0.0;
	viewport.y = 0.0;
	viewport.width = width;
	viewport.height = height;
	viewport.minDepth = 0.0;
	viewport.maxDepth = 1.0;

	scissor.offset.x = viewport.x;
	scissor.offset.y = viewport.y;
	scissor.extent.width = viewport.width;
	scissor.extent.height = viewport.height;

	viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport_state.pNext = NULL;
	viewport_state.flags = 0;
	viewport_state.viewportCount = 1;
	viewport_state.pViewports = &viewport;
	viewport_state.scissorCount = 1;
	viewport_state.pScissors = &scissor;

	//
	// Rasterization.
	//
	rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization_state.pNext = NULL;
	rasterization_state.flags = 0;
	rasterization_state.depthClampEnable = VK_FALSE;
	rasterization_state.rasterizerDiscardEnable = VK_FALSE;
	rasterization_state.polygonMode = VK_POLYGON_MODE_FILL;
	// rasterization_state.cullMode = VK_CULL_MODE_BACK_BIT; // VK_CULL_MODE_NONE;
	rasterization_state.cullMode = VK_CULL_MODE_NONE;
	rasterization_state.frontFace = VK_FRONT_FACE_CLOCKWISE; // Q3 defaults to clockwise vertex order
	rasterization_state.depthBiasEnable = VK_FALSE;
	rasterization_state.depthBiasConstantFactor = 0.0f;
	rasterization_state.depthBiasClamp = 0.0f;
	rasterization_state.depthBiasSlopeFactor = 0.0f;
	rasterization_state.lineWidth = 1.0f;

	multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample_state.pNext = NULL;
	multisample_state.flags = 0;
	multisample_state.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisample_state.sampleShadingEnable = VK_FALSE;
	multisample_state.minSampleShading = 1.0f;
	multisample_state.pSampleMask = NULL;
	multisample_state.alphaToCoverageEnable = VK_FALSE;
	multisample_state.alphaToOneEnable = VK_FALSE;

	Com_Memset(&attachment_blend_state, 0, sizeof(attachment_blend_state));
	attachment_blend_state.blendEnable = VK_FALSE;
	attachment_blend_state.colorWriteMask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend_state.pNext = NULL;
	blend_state.flags = 0;
	blend_state.logicOpEnable = VK_FALSE;
	blend_state.logicOp = VK_LOGIC_OP_COPY;
	blend_state.attachmentCount = 1;
	blend_state.pAttachments = &attachment_blend_state;
	blend_state.blendConstants[0] = 0.0f;
	blend_state.blendConstants[1] = 0.0f;
	blend_state.blendConstants[2] = 0.0f;
	blend_state.blendConstants[3] = 0.0f;

	create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	create_info.pNext = NULL;
	create_info.flags = 0;
	create_info.stageCount = 2;
	create_info.pStages = shader_stages;
	create_info.pVertexInputState = &vertex_input_state;
	create_info.pInputAssemblyState = &input_assembly_state;
	create_info.pTessellationState = NULL;
	create_info.pViewportState = &viewport_state;
	create_info.pRasterizationState = &rasterization_state;
	create_info.pMultisampleState = &multisample_state;
	create_info.pDepthStencilState = NULL;
	create_info.pColorBlendState = &blend_state;
	create_info.pDynamicState = NULL;
	create_info.layout = vk.pipeline_layout_post_process; // one input attachment
	create_info.renderPass = vk.render_pass.blur[index];
	create_info.subpass = 0;
	create_info.basePipelineHandle = VK_NULL_HANDLE;
	create_info.basePipelineIndex = -1;

	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &create_info, NULL, pipeline));

	SET_OBJECT_NAME(*pipeline, va("%s blur pipeline %i", horizontal_pass ? "horizontal" : "vertical", index / 2 + 1),
					VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_EXT);
}

static VkVertexInputBindingDescription bindings[10];
static VkVertexInputAttributeDescription attribs[10];
static uint32_t num_binds;
static uint32_t num_attrs;

static void push_bind(uint32_t binding, uint32_t stride) {
	bindings[num_binds].binding = binding;
	bindings[num_binds].stride = stride;
	bindings[num_binds].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
	num_binds++;
}

static void push_attr(uint32_t location, uint32_t binding, VkFormat format) {
	attribs[num_attrs].location = location;
	attribs[num_attrs].binding = binding;
	attribs[num_attrs].format = format;
	attribs[num_attrs].offset = 0;
	num_attrs++;
}

static void vk_create_shadow_pipelines(void) {
	VkPipelineShaderStageCreateInfo shader_stages[2];
	VkPipelineVertexInputStateCreateInfo vertex_input_state;
	VkPipelineInputAssemblyStateCreateInfo input_assembly_state;
	VkPipelineViewportStateCreateInfo viewport_state;
	VkPipelineRasterizationStateCreateInfo rasterization_state;
	VkPipelineMultisampleStateCreateInfo multisample_state;
	VkPipelineDepthStencilStateCreateInfo depth_stencil_state;
	VkPipelineColorBlendStateCreateInfo blend_state;
	VkPipelineColorBlendAttachmentState attachment_blend_state;
	VkPipelineDynamicStateCreateInfo dynamic_state;
	VkGraphicsPipelineCreateInfo create_info;
	static const VkDynamicState dyn_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	static const VkCullModeFlags cull_modes[3] = {VK_CULL_MODE_BACK_BIT, VK_CULL_MODE_FRONT_BIT, VK_CULL_MODE_NONE};
	VkViewport viewport;
	VkRect2D scissor;
	struct vk_atest_spec_s {
		int32_t func;
		float val;
	} atest_spec;
	VkSpecializationMapEntry atest_entries[2];
	VkSpecializationInfo atest_info;
	int c, a, i;

	if (!vk.fboActive) {
		return;
	}

	vk_wait_idle();

	for (c = 0; c < 3; c++) {
		for (a = 0; a < 4; a++) {
			if (vk.shadowfill_pipelines[c][a] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.shadowfill_pipelines[c][a], NULL);
				vk.shadowfill_pipelines[c][a] = VK_NULL_HANDLE;
			}
			if (vk.depth_prepass_pipelines[c][a] != VK_NULL_HANDLE) {
				qvkDestroyPipeline(vk.device, vk.depth_prepass_pipelines[c][a], NULL);
				vk.depth_prepass_pipelines[c][a] = VK_NULL_HANDLE;
			}
		}
	}
	if (vk.depth_resolve_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.depth_resolve_pipeline, NULL);
		vk.depth_resolve_pipeline = VK_NULL_HANDLE;
	}
	for (i = 0; i < 3; i++) {
		if (vk.shadowmask_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.shadowmask_pipelines[i], NULL);
			vk.shadowmask_pipelines[i] = VK_NULL_HANDLE;
		}
	}
	for (i = 0; i < 2; i++) {
		if (vk.depthblur_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.depthblur_pipelines[i], NULL);
			vk.depthblur_pipelines[i] = VK_NULL_HANDLE;
		}
	}
	if (vk.pshadow_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.pshadow_pipeline, NULL);
		vk.pshadow_pipeline = VK_NULL_HANDLE;
	}

	atest_entries[0].constantID = 0;
	atest_entries[0].offset = 0;
	atest_entries[0].size = sizeof(atest_spec.func);
	atest_entries[1].constantID = 1;
	atest_entries[1].offset = offsetof(struct vk_atest_spec_s, val);
	atest_entries[1].size = sizeof(atest_spec.val);

	atest_info.mapEntryCount = 2;
	atest_info.pMapEntries = atest_entries;
	atest_info.dataSize = sizeof(atest_spec);
	atest_info.pData = &atest_spec;

	// 1. depth_prepass_pipelines[c][a] and shadowfill_pipelines[c][a]
	Com_Memset(&input_assembly_state, 0, sizeof(input_assembly_state));
	input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	Com_Memset(&viewport, 0, sizeof(viewport));
	viewport.width = (float)glConfig.vidWidth;
	viewport.height = (float)glConfig.vidHeight;
	viewport.maxDepth = 1.0f;
	Com_Memset(&scissor, 0, sizeof(scissor));
	scissor.extent.width = glConfig.vidWidth;
	scissor.extent.height = glConfig.vidHeight;

	Com_Memset(&viewport_state, 0, sizeof(viewport_state));
	viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport_state.viewportCount = 1;
	viewport_state.pViewports = &viewport;
	viewport_state.scissorCount = 1;
	viewport_state.pScissors = &scissor;

	Com_Memset(&dynamic_state, 0, sizeof(dynamic_state));
	dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamic_state.dynamicStateCount = ARRAY_LEN(dyn_states);
	dynamic_state.pDynamicStates = dyn_states;

	Com_Memset(&rasterization_state, 0, sizeof(rasterization_state));
	rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization_state.polygonMode = VK_POLYGON_MODE_FILL;
	rasterization_state.frontFace = VK_FRONT_FACE_CLOCKWISE;
	rasterization_state.lineWidth = 1.0f;

	Com_Memset(&multisample_state, 0, sizeof(multisample_state));
	multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample_state.minSampleShading = 1.0f;

	Com_Memset(&depth_stencil_state, 0, sizeof(depth_stencil_state));
	depth_stencil_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depth_stencil_state.depthTestEnable = VK_TRUE;
	depth_stencil_state.depthWriteEnable = VK_TRUE;
	depth_stencil_state.maxDepthBounds = 1.0f;

	Com_Memset(&blend_state, 0, sizeof(blend_state));
	blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend_state.logicOp = VK_LOGIC_OP_COPY;
	blend_state.attachmentCount = 0;
	blend_state.pAttachments = NULL;

	for (c = 0; c < 3; c++) {
		for (a = 0; a < 4; a++) {
			num_binds = 0;
			num_attrs = 0;
			push_bind(0, sizeof(vec4_t));
			push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
			if (a > 0) {
				push_bind(2, sizeof(vec2_t));
				push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
				set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.shadowfill_atest_vs,
									  "main");
				set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.shadowfill_atest_fs,
									  "main");
				atest_spec.func = a;
				atest_spec.val = (a == 1) ? 0.0f : 0.5f;
				shader_stages[1].pSpecializationInfo = &atest_info;
			} else {
				set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.shadowfill_vs, "main");
				set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.shadowfill_fs,
									  "main");
			}

			Com_Memset(&vertex_input_state, 0, sizeof(vertex_input_state));
			vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
			vertex_input_state.vertexBindingDescriptionCount = num_binds;
			vertex_input_state.pVertexBindingDescriptions = bindings;
			vertex_input_state.vertexAttributeDescriptionCount = num_attrs;
			vertex_input_state.pVertexAttributeDescriptions = attribs;

			Com_Memset(&create_info, 0, sizeof(create_info));
			create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
			create_info.stageCount = 2;
			create_info.pStages = shader_stages;
			create_info.pVertexInputState = &vertex_input_state;
			create_info.pInputAssemblyState = &input_assembly_state;
			create_info.pViewportState = &viewport_state;
			create_info.pRasterizationState = &rasterization_state;
			create_info.pMultisampleState = &multisample_state;
			create_info.pDepthStencilState = &depth_stencil_state;
			create_info.pColorBlendState = &blend_state;
			create_info.pDynamicState = &dynamic_state;
			create_info.layout = vk.pipeline_layout;
			create_info.basePipelineIndex = -1;

			rasterization_state.cullMode = cull_modes[c];

			// depth_prepass
			rasterization_state.depthClampEnable = VK_FALSE;
			rasterization_state.depthBiasEnable = VK_FALSE;
			multisample_state.rasterizationSamples = vkSamples;
#ifdef USE_REVERSED_DEPTH
			depth_stencil_state.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
#else
			depth_stencil_state.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
#endif
			create_info.renderPass = vk.render_pass.depth_prepass;
			VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL,
												&vk.depth_prepass_pipelines[c][a]));

			// shadowfill (CSM + pshadow)
			rasterization_state.depthClampEnable = vk.depthClamp ? VK_TRUE : VK_FALSE;
			rasterization_state.depthBiasEnable = VK_TRUE;
			rasterization_state.depthBiasConstantFactor = 2.0f;
			rasterization_state.depthBiasSlopeFactor = 1.5f;
			multisample_state.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
			depth_stencil_state.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
			create_info.renderPass = vk.render_pass.sun_shadow;
			VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL,
												&vk.shadowfill_pipelines[c][a]));
		}
	}

	// 2. fullscreen passes (depth_resolve, shadowmask[3], depthblur[2])
	Com_Memset(&vertex_input_state, 0, sizeof(vertex_input_state));
	vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;

	rasterization_state.cullMode = VK_CULL_MODE_NONE;
	rasterization_state.depthClampEnable = VK_FALSE;
	rasterization_state.depthBiasEnable = VK_FALSE;
	multisample_state.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	Com_Memset(&attachment_blend_state, 0, sizeof(attachment_blend_state));
	attachment_blend_state.colorWriteMask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	blend_state.attachmentCount = 1;
	blend_state.pAttachments = &attachment_blend_state;

	Com_Memset(&create_info, 0, sizeof(create_info));
	create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	create_info.stageCount = 2;
	create_info.pStages = shader_stages;
	create_info.pVertexInputState = &vertex_input_state;
	create_info.pInputAssemblyState = &input_assembly_state;
	create_info.pViewportState = &viewport_state;
	create_info.pRasterizationState = &rasterization_state;
	create_info.pMultisampleState = &multisample_state;
	create_info.pDepthStencilState = NULL;
	create_info.pColorBlendState = &blend_state;
	create_info.pDynamicState = NULL;
	create_info.basePipelineIndex = -1;

	if (vk.msaaActive && vk.render_pass.depth_resolve != VK_NULL_HANDLE) {
		set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
		set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.depth_resolve_fs, "main");
		create_info.layout = vk.pipeline_layout_post_process;
		create_info.renderPass = vk.render_pass.depth_resolve;
		VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL,
											&vk.depth_resolve_pipeline));
	}

	{
		int32_t filter_mode;
		VkSpecializationMapEntry sm_entry;
		VkSpecializationInfo sm_spec;

		sm_entry.constantID = 0;
		sm_entry.offset = 0;
		sm_entry.size = sizeof(filter_mode);
		sm_spec.mapEntryCount = 1;
		sm_spec.pMapEntries = &sm_entry;
		sm_spec.dataSize = sizeof(filter_mode);
		sm_spec.pData = &filter_mode;

		set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
		set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.shadowmask_fs, "main");
		shader_stages[1].pSpecializationInfo = &sm_spec;
		create_info.layout = vk.pipeline_layout_shadowmask;
		create_info.renderPass = vk.render_pass.screen_shadow;
		for (i = 0; i < 3; i++) {
			filter_mode = i;
			VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL,
												&vk.shadowmask_pipelines[i]));
		}
	}

	set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.depthblur_h_fs, "main");
	create_info.layout = vk.pipeline_layout_depthblur;
	create_info.renderPass = vk.render_pass.screen_shadow;
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.depthblur_pipelines[0]));

	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.depthblur_v_fs, "main");
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.depthblur_pipelines[1]));

	// 3. pshadow_pipeline (rendered inside main/main_load pass)
	num_binds = 0;
	num_attrs = 0;
	push_bind(0, sizeof(vec4_t));
	push_bind(5, sizeof(vec4_t));
	push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
	push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);

	vertex_input_state.vertexBindingDescriptionCount = num_binds;
	vertex_input_state.pVertexBindingDescriptions = bindings;
	vertex_input_state.vertexAttributeDescriptionCount = num_attrs;
	vertex_input_state.pVertexAttributeDescriptions = attribs;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.pshadow_vs, "main");
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.pshadow_fs, "main");

	rasterization_state.cullMode = VK_CULL_MODE_BACK_BIT;
	rasterization_state.depthBiasEnable = VK_TRUE;
#ifdef USE_REVERSED_DEPTH
	rasterization_state.depthBiasConstantFactor = 2.0f;
	rasterization_state.depthBiasSlopeFactor = 1.0f;
	depth_stencil_state.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
#else
	rasterization_state.depthBiasConstantFactor = -2.0f;
	rasterization_state.depthBiasSlopeFactor = -1.0f;
	depth_stencil_state.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
#endif
	depth_stencil_state.depthTestEnable = VK_TRUE;
	depth_stencil_state.depthWriteEnable = VK_FALSE;
	multisample_state.rasterizationSamples = vkSamples;

	attachment_blend_state.blendEnable = VK_TRUE;
	attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
	attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	attachment_blend_state.colorBlendOp = VK_BLEND_OP_ADD;
	attachment_blend_state.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	attachment_blend_state.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	attachment_blend_state.alphaBlendOp = VK_BLEND_OP_ADD;

	create_info.pDepthStencilState = &depth_stencil_state;
	create_info.pDynamicState = &dynamic_state;
	create_info.layout = vk.pipeline_layout_pshadow;
	create_info.renderPass = vk.render_pass.main;
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.pshadow_pipeline));
}

static void vk_create_phase4_pipelines(void) {
	VkPipelineShaderStageCreateInfo shader_stages[2];
	VkPipelineVertexInputStateCreateInfo vertex_input_state;
	VkPipelineInputAssemblyStateCreateInfo input_assembly_state;
	VkPipelineViewportStateCreateInfo viewport_state;
	VkPipelineRasterizationStateCreateInfo rasterization_state;
	VkPipelineMultisampleStateCreateInfo multisample_state;
	VkPipelineDepthStencilStateCreateInfo depth_stencil_state;
	VkPipelineColorBlendStateCreateInfo blend_state;
	VkPipelineColorBlendAttachmentState attachment_blend_state;
	VkPipelineDynamicStateCreateInfo dynamic_state;
	VkGraphicsPipelineCreateInfo create_info;
	static const VkDynamicState dyn_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	VkViewport viewport;
	VkRect2D scissor;
	uint32_t i;

	if (!vk.fboActive) {
		return;
	}

	vk_wait_idle();

	if (vk.ssao_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.ssao_pipeline, NULL);
		vk.ssao_pipeline = VK_NULL_HANDLE;
	}
	for (i = 0; i < 2; i++) {
		if (vk.ssao_blur_pipelines[i] != VK_NULL_HANDLE) {
			qvkDestroyPipeline(vk.device, vk.ssao_blur_pipelines[i], NULL);
			vk.ssao_blur_pipelines[i] = VK_NULL_HANDLE;
		}
	}
	if (vk.sunrays_extract_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.sunrays_extract_pipeline, NULL);
		vk.sunrays_extract_pipeline = VK_NULL_HANDLE;
	}
	if (vk.sunrays_blur_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.sunrays_blur_pipeline, NULL);
		vk.sunrays_blur_pipeline = VK_NULL_HANDLE;
	}
	if (vk.calclevels_first_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.calclevels_first_pipeline, NULL);
		vk.calclevels_first_pipeline = VK_NULL_HANDLE;
	}
	if (vk.calclevels_down_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.calclevels_down_pipeline, NULL);
		vk.calclevels_down_pipeline = VK_NULL_HANDLE;
	}
	if (vk.exposure_blend_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.exposure_blend_pipeline, NULL);
		vk.exposure_blend_pipeline = VK_NULL_HANDLE;
	}
	if (vk.tonemap_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.tonemap_pipeline, NULL);
		vk.tonemap_pipeline = VK_NULL_HANDLE;
	}
	if (vk.post_copy_pipeline != VK_NULL_HANDLE) {
		qvkDestroyPipeline(vk.device, vk.post_copy_pipeline, NULL);
		vk.post_copy_pipeline = VK_NULL_HANDLE;
	}

	Com_Memset(&vertex_input_state, 0, sizeof(vertex_input_state));
	vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	Com_Memset(&input_assembly_state, 0, sizeof(input_assembly_state));
	input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;

	Com_Memset(&viewport, 0, sizeof(viewport));
	viewport.maxDepth = 1.0f;
	Com_Memset(&scissor, 0, sizeof(scissor));

	Com_Memset(&viewport_state, 0, sizeof(viewport_state));
	viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport_state.viewportCount = 1;
	viewport_state.pViewports = &viewport;
	viewport_state.scissorCount = 1;
	viewport_state.pScissors = &scissor;

	Com_Memset(&rasterization_state, 0, sizeof(rasterization_state));
	rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization_state.polygonMode = VK_POLYGON_MODE_FILL;
	rasterization_state.cullMode = VK_CULL_MODE_NONE;
	rasterization_state.frontFace = VK_FRONT_FACE_CLOCKWISE;
	rasterization_state.lineWidth = 1.0f;

	Com_Memset(&multisample_state, 0, sizeof(multisample_state));
	multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample_state.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisample_state.minSampleShading = 1.0f;

	Com_Memset(&attachment_blend_state, 0, sizeof(attachment_blend_state));
	attachment_blend_state.colorWriteMask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	Com_Memset(&blend_state, 0, sizeof(blend_state));
	blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend_state.logicOp = VK_LOGIC_OP_COPY;
	blend_state.attachmentCount = 1;
	blend_state.pAttachments = &attachment_blend_state;

	Com_Memset(&dynamic_state, 0, sizeof(dynamic_state));
	dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamic_state.dynamicStateCount = ARRAY_LEN(dyn_states);
	dynamic_state.pDynamicStates = dyn_states;

	Com_Memset(&depth_stencil_state, 0, sizeof(depth_stencil_state));
	depth_stencil_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depth_stencil_state.maxDepthBounds = 1.0f;

	Com_Memset(&create_info, 0, sizeof(create_info));
	create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	create_info.stageCount = 2;
	create_info.pStages = shader_stages;
	create_info.pVertexInputState = &vertex_input_state;
	create_info.pInputAssemblyState = &input_assembly_state;
	create_info.pViewportState = &viewport_state;
	create_info.pRasterizationState = &rasterization_state;
	create_info.pMultisampleState = &multisample_state;
	create_info.pColorBlendState = &blend_state;
	create_info.basePipelineIndex = -1;

	// SSAO & SSAO bilateral blur (half-res)
	viewport.width = (float)vk.ssao.width;
	viewport.height = (float)vk.ssao.height;
	scissor.extent.width = vk.ssao.width;
	scissor.extent.height = vk.ssao.height;
	set_shader_stage_desc(&shader_stages[0], VK_SHADER_STAGE_VERTEX_BIT, vk.modules.gamma_vs, "main");
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.ssao_fs, "main");
	create_info.layout = vk.pipeline_layout_ssao;
	create_info.renderPass = vk.render_pass.screen_shadow;
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.ssao_pipeline));

	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.depthblur_h_fs, "main");
	create_info.layout = vk.pipeline_layout_depthblur;
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.ssao_blur_pipelines[0]));
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.depthblur_v_fs, "main");
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.ssao_blur_pipelines[1]));

	// Sun rays extract & blur (quarter-res)
	viewport.width = (float)vk.sunrays.width;
	viewport.height = (float)vk.sunrays.height;
	scissor.extent.width = vk.sunrays.width;
	scissor.extent.height = vk.sunrays.height;
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.sunrays_extract_fs, "main");
	create_info.layout = vk.pipeline_layout_sunrays_extract;
	create_info.renderPass = vk.render_pass.hdr_post;
	VK_CHECK(
		qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.sunrays_extract_pipeline));

	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.sunrays_blur_fs, "main");
	create_info.layout = vk.pipeline_layout_sunrays_blur;
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.sunrays_blur_pipeline));

	// Auto-exposure luminance reduction (dynamic viewport 256..1)
	create_info.pDynamicState = &dynamic_state;
	create_info.layout = vk.pipeline_layout_calclevels;
	create_info.renderPass = vk.render_pass.exposure_clear;
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.calclevels_first_fs, "main");
	VK_CHECK(
		qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.calclevels_first_pipeline));
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.calclevels_down_fs, "main");
	VK_CHECK(
		qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.calclevels_down_pipeline));

	// Auto-exposure temporal blend (1x1)
	create_info.pDynamicState = NULL;
	viewport.width = 1.0f;
	viewport.height = 1.0f;
	scissor.extent.width = 1;
	scissor.extent.height = 1;
	attachment_blend_state.blendEnable = VK_TRUE;
	attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
	attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	attachment_blend_state.colorBlendOp = VK_BLEND_OP_ADD;
	attachment_blend_state.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	attachment_blend_state.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	attachment_blend_state.alphaBlendOp = VK_BLEND_OP_ADD;
	create_info.renderPass = vk.render_pass.exposure_blend;
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.post_copy_fs, "main");
	VK_CHECK(
		qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.exposure_blend_pipeline));

	// Filmic tonemap + compositing (full-res -> post_scratch)
	attachment_blend_state.blendEnable = VK_FALSE;
	viewport.width = (float)glConfig.vidWidth;
	viewport.height = (float)glConfig.vidHeight;
	scissor.extent.width = glConfig.vidWidth;
	scissor.extent.height = glConfig.vidHeight;
	create_info.layout = vk.pipeline_layout_tonemap;
	create_info.renderPass = vk.render_pass.hdr_post;
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.tonemap_fs, "main");
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.tonemap_pipeline));

	// Copy post_scratch back to main/MSAA color target inside post_resume (compatible with main)
	multisample_state.rasterizationSamples = vkSamples;
	create_info.pDepthStencilState = &depth_stencil_state;
	create_info.layout = vk.pipeline_layout_calclevels;
	create_info.renderPass = vk.render_pass.post_resume;
	set_shader_stage_desc(&shader_stages[1], VK_SHADER_STAGE_FRAGMENT_BIT, vk.modules.post_copy_fs, "main");
	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &vk.post_copy_pipeline));
}

VkPipeline create_pipeline(const Vk_Pipeline_Def *def, renderPass_t renderPassIndex, uint32_t def_index) {
	VkShaderModule *vs_module = NULL;
	VkShaderModule *fs_module = NULL;
	// int32_t vert_spec_data[1]; // clippping
	floatint_t frag_spec_data[12]; // 0:alpha-test-func, 1:alpha-test-value, 2:depth-fragment, 3:alpha-to-coverage,
								   // 4:color_mode, 5:abs_light, 6:multitexture mode, 7:discard mode, 8: ident.color, 9
								   // - ident.alpha, 10 - acff, 11 - lightall_flags
	VkSpecializationMapEntry spec_entries[13];
	// VkSpecializationInfo vert_spec_info;
	VkSpecializationInfo frag_spec_info;
	VkPipelineVertexInputStateCreateInfo vertex_input_state;
	VkPipelineInputAssemblyStateCreateInfo input_assembly_state;
	VkPipelineRasterizationStateCreateInfo rasterization_state;
	VkPipelineViewportStateCreateInfo viewport_state;
	VkPipelineMultisampleStateCreateInfo multisample_state;
	VkPipelineDepthStencilStateCreateInfo depth_stencil_state;
	VkPipelineColorBlendStateCreateInfo blend_state;
	VkPipelineColorBlendAttachmentState attachment_blend_state;
	VkPipelineDynamicStateCreateInfo dynamic_state;
	VkDynamicState dynamic_state_array[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	VkGraphicsPipelineCreateInfo create_info;
	VkPipeline pipeline;
	VkPipelineShaderStageCreateInfo shader_stages[2];
	VkBool32 alphaToCoverage = VK_FALSE;
	unsigned int atest_bits;
	unsigned int state_bits = def->state_bits;

	switch (def->shader_type) {

	case TYPE_SIGNLE_TEXTURE_LIGHTING:
		vs_module = &vk.modules.vert.light[0];
		fs_module = &vk.modules.frag.light[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR:
		vs_module = &vk.modules.vert.light[0];
		fs_module = &vk.modules.frag.light[1][0];
		break;

	case TYPE_LIGHTALL:
		vs_module = &vk.modules.vert.lightall[0];
		fs_module = &vk.modules.frag.lightall[0];
		break;

	case TYPE_LIGHTALL_DLIGHT:
		vs_module = &vk.modules.vert.light_mat[0];
		fs_module = &vk.modules.frag.light_mat[0][0];
		break;

	case TYPE_LIGHTALL_DLIGHT_LINEAR:
		vs_module = &vk.modules.vert.light_mat[0];
		fs_module = &vk.modules.frag.light_mat[1][0];
		break;

	case TYPE_SIGNLE_TEXTURE_DF:
		state_bits |= GLS_DEPTHMASK_TRUE;
		vs_module = &vk.modules.vert.ident1[0][0][0];
		fs_module = &vk.modules.frag.gen0_df;
		break;

	case TYPE_SIGNLE_TEXTURE_FIXED_COLOR:
		vs_module = &vk.modules.vert.fixed[0][0][0];
		fs_module = &vk.modules.frag.fixed[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_FIXED_COLOR_ENV:
		vs_module = &vk.modules.vert.fixed[0][1][0];
		fs_module = &vk.modules.frag.fixed[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_ENT_COLOR:
		vs_module = &vk.modules.vert.fixed[0][0][0];
		fs_module = &vk.modules.frag.ent[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_ENT_COLOR_ENV:
		vs_module = &vk.modules.vert.fixed[0][1][0];
		fs_module = &vk.modules.frag.ent[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE:
		vs_module = &vk.modules.vert.gen[0][0][0][0];
		fs_module = &vk.modules.frag.gen[0][0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_ENV:
		vs_module = &vk.modules.vert.gen[0][0][1][0];
		fs_module = &vk.modules.frag.gen[0][0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_IDENTITY:
		vs_module = &vk.modules.vert.ident1[0][0][0];
		fs_module = &vk.modules.frag.ident1[0][0];
		break;

	case TYPE_SIGNLE_TEXTURE_IDENTITY_ENV:
		vs_module = &vk.modules.vert.ident1[0][1][0];
		fs_module = &vk.modules.frag.ident1[0][0];
		break;

	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY:
	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY:
		vs_module = &vk.modules.vert.ident1[1][0][0];
		fs_module = &vk.modules.frag.ident1[1][0];
		break;

	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV:
	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY_ENV:
		vs_module = &vk.modules.vert.ident1[1][1][0];
		fs_module = &vk.modules.frag.ident1[1][0];
		break;

	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR:
		vs_module = &vk.modules.vert.fixed[1][0][0];
		fs_module = &vk.modules.frag.fixed[1][0];
		break;

	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR_ENV:
		vs_module = &vk.modules.vert.fixed[1][1][0];
		fs_module = &vk.modules.frag.fixed[1][0];
		break;

	case TYPE_MULTI_TEXTURE_MUL2:
	case TYPE_MULTI_TEXTURE_ADD2_1_1:
	case TYPE_MULTI_TEXTURE_ADD2:
		vs_module = &vk.modules.vert.gen[1][0][0][0];
		fs_module = &vk.modules.frag.gen[1][0][0];
		break;

	case TYPE_MULTI_TEXTURE_MUL2_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_1_1_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_ENV:
		vs_module = &vk.modules.vert.gen[1][0][1][0];
		fs_module = &vk.modules.frag.gen[1][0][0];
		break;

	case TYPE_MULTI_TEXTURE_MUL3:
	case TYPE_MULTI_TEXTURE_ADD3_1_1:
	case TYPE_MULTI_TEXTURE_ADD3:
		vs_module = &vk.modules.vert.gen[2][0][0][0];
		fs_module = &vk.modules.frag.gen[2][0][0];
		break;

	case TYPE_MULTI_TEXTURE_MUL3_ENV:
	case TYPE_MULTI_TEXTURE_ADD3_1_1_ENV:
	case TYPE_MULTI_TEXTURE_ADD3_ENV:
		vs_module = &vk.modules.vert.gen[2][0][1][0];
		fs_module = &vk.modules.frag.gen[2][0][0];
		break;

	case TYPE_BLEND2_ADD:
	case TYPE_BLEND2_MUL:
	case TYPE_BLEND2_ALPHA:
	case TYPE_BLEND2_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_MIX_ALPHA:
	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA:
		vs_module = &vk.modules.vert.gen[1][1][0][0];
		fs_module = &vk.modules.frag.gen[1][1][0];
		break;

	case TYPE_BLEND2_ADD_ENV:
	case TYPE_BLEND2_MUL_ENV:
	case TYPE_BLEND2_ALPHA_ENV:
	case TYPE_BLEND2_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND2_MIX_ALPHA_ENV:
	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV:
		vs_module = &vk.modules.vert.gen[1][1][1][0];
		fs_module = &vk.modules.frag.gen[1][1][0];
		break;

	case TYPE_BLEND3_ADD:
	case TYPE_BLEND3_MUL:
	case TYPE_BLEND3_ALPHA:
	case TYPE_BLEND3_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_MIX_ALPHA:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA:
		vs_module = &vk.modules.vert.gen[2][1][0][0];
		fs_module = &vk.modules.frag.gen[2][1][0];
		break;

	case TYPE_BLEND3_ADD_ENV:
	case TYPE_BLEND3_MUL_ENV:
	case TYPE_BLEND3_ALPHA_ENV:
	case TYPE_BLEND3_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV:
		vs_module = &vk.modules.vert.gen[2][1][1][0];
		fs_module = &vk.modules.frag.gen[2][1][0];
		break;

	case TYPE_COLOR_BLACK:
	case TYPE_COLOR_WHITE:
	case TYPE_COLOR_GREEN:
	case TYPE_COLOR_RED:
		vs_module = &vk.modules.color_vs;
		fs_module = &vk.modules.color_fs;
		break;

	case TYPE_FOG_ONLY:
		vs_module = &vk.modules.fog_vs;
		fs_module = &vk.modules.fog_fs;
		break;

	case TYPE_DOT:
		vs_module = &vk.modules.dot_vs;
		fs_module = &vk.modules.dot_fs;
		break;

	default:
		ri.Error(ERR_DROP, "create_pipeline: unknown shader type %i\n", def->shader_type);
		return 0;
	}

	if (def->fog_stage) {
		switch (def->shader_type) {
		case TYPE_FOG_ONLY:
		case TYPE_DOT:
		case TYPE_SIGNLE_TEXTURE_DF:
		case TYPE_COLOR_BLACK:
		case TYPE_COLOR_WHITE:
		case TYPE_COLOR_GREEN:
		case TYPE_COLOR_RED:
			break;
		default:
			// switch to fogged modules
			vs_module++;
			fs_module++;
			break;
		}
	}

	set_shader_stage_desc(shader_stages + 0, VK_SHADER_STAGE_VERTEX_BIT, *vs_module, "main");
	set_shader_stage_desc(shader_stages + 1, VK_SHADER_STAGE_FRAGMENT_BIT, *fs_module, "main");

	// Com_Memset( vert_spec_data, 0, sizeof( vert_spec_data ) );
	Com_Memset(frag_spec_data, 0, sizeof(frag_spec_data));

	// vert_spec_data[0] = def->clipping_plane ? 1 : 0;

	// fragment shader specialization data
	atest_bits = state_bits & GLS_ATEST_BITS;
	switch (atest_bits) {
	case GLS_ATEST_GT_0:
		frag_spec_data[0].i = 1; // not equal
		frag_spec_data[1].f = 0.0f;
		break;
	case GLS_ATEST_LT_80:
		frag_spec_data[0].i = 2; // less than
		frag_spec_data[1].f = 0.5f;
		break;
	case GLS_ATEST_GE_80:
		frag_spec_data[0].i = 3; // greater or equal
		frag_spec_data[1].f = 0.5f;
		break;
	default:
		frag_spec_data[0].i = 0;
		frag_spec_data[1].f = 0.0f;
		break;
	};

	// depth fragment threshold
	frag_spec_data[2].f = 0.85f;

#if 0
	if ( r_ext_alpha_to_coverage->integer && vkSamples != VK_SAMPLE_COUNT_1_BIT && frag_spec_data[0].i ) {
		frag_spec_data[3].i = 1;
		alphaToCoverage = VK_TRUE;
	}
#endif

	// constant color
	switch (def->shader_type) {
	default:
		frag_spec_data[4].i = 0;
		break;
	case TYPE_COLOR_WHITE:
		frag_spec_data[4].i = 1;
		break;
	case TYPE_COLOR_GREEN:
		frag_spec_data[4].i = 2;
		break;
	case TYPE_COLOR_RED:
		frag_spec_data[4].i = 3;
		break;
	}

	// abs lighting
	switch (def->shader_type) {
	case TYPE_SIGNLE_TEXTURE_LIGHTING:
	case TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR:
	case TYPE_LIGHTALL_DLIGHT:
	case TYPE_LIGHTALL_DLIGHT_LINEAR:
		frag_spec_data[5].i = def->abs_light ? 1 : 0;
		break;
	default:
		break;
	}

	frag_spec_data[11].i = (int32_t)def->lightall_flags;

	// multutexture mode
	switch (def->shader_type) {
	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY:
	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY_ENV:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR_ENV:
	case TYPE_MULTI_TEXTURE_MUL2:
	case TYPE_MULTI_TEXTURE_MUL2_ENV:
	case TYPE_MULTI_TEXTURE_MUL3:
	case TYPE_MULTI_TEXTURE_MUL3_ENV:
	case TYPE_BLEND2_MUL:
	case TYPE_BLEND2_MUL_ENV:
	case TYPE_BLEND3_MUL:
	case TYPE_BLEND3_MUL_ENV:
		frag_spec_data[6].i = 0;
		break;

	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY:
	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR:
	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_1_1:
	case TYPE_MULTI_TEXTURE_ADD2_1_1_ENV:
	case TYPE_MULTI_TEXTURE_ADD3_1_1:
	case TYPE_MULTI_TEXTURE_ADD3_1_1_ENV:
		frag_spec_data[6].i = 1;
		break;

	case TYPE_MULTI_TEXTURE_ADD2:
	case TYPE_MULTI_TEXTURE_ADD2_ENV:
	case TYPE_MULTI_TEXTURE_ADD3:
	case TYPE_MULTI_TEXTURE_ADD3_ENV:
	case TYPE_BLEND2_ADD:
	case TYPE_BLEND2_ADD_ENV:
	case TYPE_BLEND3_ADD:
	case TYPE_BLEND3_ADD_ENV:
		frag_spec_data[6].i = 2;
		break;

	case TYPE_BLEND2_ALPHA:
	case TYPE_BLEND2_ALPHA_ENV:
	case TYPE_BLEND3_ALPHA:
	case TYPE_BLEND3_ALPHA_ENV:
		frag_spec_data[6].i = 3;
		break;

	case TYPE_BLEND2_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_ONE_MINUS_ALPHA_ENV:
		frag_spec_data[6].i = 4;
		break;

	case TYPE_BLEND2_MIX_ALPHA:
	case TYPE_BLEND2_MIX_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ALPHA:
	case TYPE_BLEND3_MIX_ALPHA_ENV:
		frag_spec_data[6].i = 5;
		break;

	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV:
		frag_spec_data[6].i = 6;
		break;

	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA:
	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV:
		frag_spec_data[6].i = 7;
		break;

	default:
		break;
	}

	frag_spec_data[8].f = ((float)def->color.rgb) / 255.0;
	frag_spec_data[9].f = ((float)def->color.alpha) / 255.0;

	if (def->fog_stage) {
		frag_spec_data[10].i = def->acff;
	} else {
		frag_spec_data[10].i = 0;
	}

	//
	// vertex module specialization data
	//
#if 0
	spec_entries[0].constantID = 0; // clip_plane
	spec_entries[0].offset = 0 * sizeof( int32_t );
	spec_entries[0].size = sizeof( int32_t );

	vert_spec_info.mapEntryCount = 1;
	vert_spec_info.pMapEntries = spec_entries + 0;
	vert_spec_info.dataSize = 1 * sizeof( int32_t );
	vert_spec_info.pData = &vert_spec_data[0];
	shader_stages[0].pSpecializationInfo = &vert_spec_info;
#endif
	shader_stages[0].pSpecializationInfo = NULL;

	//
	// fragment module specialization data
	//

	spec_entries[1].constantID = 0; // alpha-test-function
	spec_entries[1].offset = 0 * sizeof(int32_t);
	spec_entries[1].size = sizeof(int32_t);

	spec_entries[2].constantID = 1; // alpha-test-value
	spec_entries[2].offset = 1 * sizeof(int32_t);
	spec_entries[2].size = sizeof(float);

	spec_entries[3].constantID = 2; // depth-fragment
	spec_entries[3].offset = 2 * sizeof(int32_t);
	spec_entries[3].size = sizeof(float);

	spec_entries[4].constantID = 3; // alpha-to-coverage
	spec_entries[4].offset = 3 * sizeof(int32_t);
	spec_entries[4].size = sizeof(int32_t);

	spec_entries[5].constantID = 4; // color_mode
	spec_entries[5].offset = 4 * sizeof(int32_t);
	spec_entries[5].size = sizeof(int32_t);

	spec_entries[6].constantID = 5; // abs_light
	spec_entries[6].offset = 5 * sizeof(int32_t);
	spec_entries[6].size = sizeof(int32_t);

	spec_entries[7].constantID = 6; // multitexture mode
	spec_entries[7].offset = 6 * sizeof(int32_t);
	spec_entries[7].size = sizeof(int32_t);

	spec_entries[8].constantID = 7; // discard mode
	spec_entries[8].offset = 7 * sizeof(int32_t);
	spec_entries[8].size = sizeof(int32_t);

	spec_entries[9].constantID = 8; // fixed color
	spec_entries[9].offset = 8 * sizeof(int32_t);
	spec_entries[9].size = sizeof(float);

	spec_entries[10].constantID = 9; // fixed alpha
	spec_entries[10].offset = 9 * sizeof(int32_t);
	spec_entries[10].size = sizeof(float);

	spec_entries[11].constantID = 10; // acff
	spec_entries[11].offset = 10 * sizeof(int32_t);
	spec_entries[11].size = sizeof(int32_t);

	spec_entries[12].constantID = 11; // lightall_flags
	spec_entries[12].offset = 11 * sizeof(int32_t);
	spec_entries[12].size = sizeof(int32_t);

	frag_spec_info.mapEntryCount = 12;
	frag_spec_info.pMapEntries = spec_entries + 1;
	frag_spec_info.dataSize = sizeof(int32_t) * 12;
	frag_spec_info.pData = &frag_spec_data[0];
	shader_stages[1].pSpecializationInfo = &frag_spec_info;

	//
	// Vertex input
	//
	num_binds = num_attrs = 0;
	switch (def->shader_type) {

	case TYPE_FOG_ONLY:
	case TYPE_DOT:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_COLOR_BLACK:
	case TYPE_COLOR_WHITE:
	case TYPE_COLOR_GREEN:
	case TYPE_COLOR_RED:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_SIGNLE_TEXTURE_DF:
	case TYPE_SIGNLE_TEXTURE_IDENTITY:
	case TYPE_SIGNLE_TEXTURE_FIXED_COLOR:
	case TYPE_SIGNLE_TEXTURE_ENT_COLOR:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(2, sizeof(vec2_t)); // st0 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		break;

	case TYPE_SIGNLE_TEXTURE:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		break;

	case TYPE_SIGNLE_TEXTURE_ENV:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		// push_bind( 2, sizeof( vec2_t ) );					// st0 array
		push_bind(5, sizeof(vec4_t)); // normals
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		// push_attr( 2, 2, VK_FORMAT_R8G8B8A8_UNORM );
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_SIGNLE_TEXTURE_IDENTITY_ENV:
	case TYPE_SIGNLE_TEXTURE_FIXED_COLOR_ENV:
	case TYPE_SIGNLE_TEXTURE_ENT_COLOR_ENV:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(5, sizeof(vec4_t)); // normals
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_SIGNLE_TEXTURE_LIGHTING:
	case TYPE_SIGNLE_TEXTURE_LIGHTING_LINEAR:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(1, sizeof(vec2_t)); // st0 array
		push_bind(2, sizeof(vec4_t)); // normals array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R32G32_SFLOAT);
		push_attr(2, 2, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_LIGHTALL:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(5, sizeof(vec4_t));	 // normal array
		push_bind(8, sizeof(vec4_t));	 // tangent array
		push_bind(9, sizeof(vec4_t));	 // lightdir array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(8, 8, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(9, 9, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_LIGHTALL_DLIGHT:
	case TYPE_LIGHTALL_DLIGHT_LINEAR:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(1, sizeof(vec2_t)); // st0 array
		push_bind(2, sizeof(vec4_t)); // normal array
		push_bind(3, sizeof(vec4_t)); // tangent array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R32G32_SFLOAT);
		push_attr(2, 2, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY:
	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR:
	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(2, sizeof(vec2_t)); // st0 array
		push_bind(3, sizeof(vec2_t)); // st1 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL2_IDENTITY_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_IDENTITY_ENV:
	case TYPE_MULTI_TEXTURE_MUL2_FIXED_COLOR_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_FIXED_COLOR_ENV:
		push_bind(0, sizeof(vec4_t)); // xyz array
		push_bind(3, sizeof(vec2_t)); // st1 array
		push_bind(5, sizeof(vec4_t)); // normals
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL2:
	case TYPE_MULTI_TEXTURE_ADD2_1_1:
	case TYPE_MULTI_TEXTURE_ADD2:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL2_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_1_1_ENV:
	case TYPE_MULTI_TEXTURE_ADD2_ENV:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		// push_bind( 2, sizeof( vec2_t ) );					// st0 array
		push_bind(3, sizeof(vec2_t)); // st1 array
		push_bind(5, sizeof(vec4_t)); // normals
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		// push_attr( 2, 2, VK_FORMAT_R32G32_SFLOAT );
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL3:
	case TYPE_MULTI_TEXTURE_ADD3_1_1:
	case TYPE_MULTI_TEXTURE_ADD3:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(4, sizeof(vec2_t));	 // st2 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(4, 4, VK_FORMAT_R32G32_SFLOAT);
		break;

	case TYPE_MULTI_TEXTURE_MUL3_ENV:
	case TYPE_MULTI_TEXTURE_ADD3_1_1_ENV:
	case TYPE_MULTI_TEXTURE_ADD3_ENV:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color array
		// push_bind( 2, sizeof( vec2_t ) );					// st0 array
		push_bind(3, sizeof(vec2_t)); // st1 array
		push_bind(4, sizeof(vec2_t)); // st2 array
		push_bind(5, sizeof(vec4_t)); // normals
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		// push_attr( 2, 2, VK_FORMAT_R32G32_SFLOAT );
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(4, 4, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		break;

	case TYPE_BLEND2_ADD:
	case TYPE_BLEND2_MUL:
	case TYPE_BLEND2_ALPHA:
	case TYPE_BLEND2_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_MIX_ALPHA:
	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color0 array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(6, sizeof(vkColor_t)); // color1 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(6, 6, VK_FORMAT_R8G8B8A8_UNORM);
		break;

	case TYPE_BLEND2_ADD_ENV:
	case TYPE_BLEND2_MUL_ENV:
	case TYPE_BLEND2_ALPHA_ENV:
	case TYPE_BLEND2_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND2_MIX_ALPHA_ENV:
	case TYPE_BLEND2_MIX_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND2_DST_COLOR_SRC_ALPHA_ENV:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color0 array
		// push_bind( 2, sizeof( vec2_t ) );					// st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(5, sizeof(vec4_t));	 // normals
		push_bind(6, sizeof(vkColor_t)); // color1 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		// push_attr( 2, 2, VK_FORMAT_R32G32_SFLOAT );
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(6, 6, VK_FORMAT_R8G8B8A8_UNORM);
		break;

	case TYPE_BLEND3_ADD:
	case TYPE_BLEND3_MUL:
	case TYPE_BLEND3_ALPHA:
	case TYPE_BLEND3_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_MIX_ALPHA:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color0 array
		push_bind(2, sizeof(vec2_t));	 // st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(4, sizeof(vec2_t));	 // st2 array
		push_bind(6, sizeof(vkColor_t)); // color1 array
		push_bind(7, sizeof(vkColor_t)); // color2 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(2, 2, VK_FORMAT_R32G32_SFLOAT);
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(4, 4, VK_FORMAT_R32G32_SFLOAT);
		push_attr(6, 6, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(7, 7, VK_FORMAT_R8G8B8A8_UNORM);
		break;

	case TYPE_BLEND3_ADD_ENV:
	case TYPE_BLEND3_MUL_ENV:
	case TYPE_BLEND3_ALPHA_ENV:
	case TYPE_BLEND3_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ALPHA_ENV:
	case TYPE_BLEND3_MIX_ONE_MINUS_ALPHA_ENV:
	case TYPE_BLEND3_DST_COLOR_SRC_ALPHA_ENV:
		push_bind(0, sizeof(vec4_t));	 // xyz array
		push_bind(1, sizeof(vkColor_t)); // color0 array
		// push_bind( 2, sizeof( vec2_t ) );					// st0 array
		push_bind(3, sizeof(vec2_t));	 // st1 array
		push_bind(4, sizeof(vec2_t));	 // st2 array
		push_bind(5, sizeof(vec4_t));	 // normals
		push_bind(6, sizeof(vkColor_t)); // color1 array
		push_bind(7, sizeof(vkColor_t)); // color2 array
		push_attr(0, 0, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(1, 1, VK_FORMAT_R8G8B8A8_UNORM);
		// push_attr( 2, 2, VK_FORMAT_R32G32_SFLOAT );
		push_attr(3, 3, VK_FORMAT_R32G32_SFLOAT);
		push_attr(4, 4, VK_FORMAT_R32G32_SFLOAT);
		push_attr(5, 5, VK_FORMAT_R32G32B32A32_SFLOAT);
		push_attr(6, 6, VK_FORMAT_R8G8B8A8_UNORM);
		push_attr(7, 7, VK_FORMAT_R8G8B8A8_UNORM);
		break;

	default:
		ri.Error(ERR_DROP, "%s: invalid shader type - %i", __func__, def->shader_type);
		break;
	}

	vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertex_input_state.pNext = NULL;
	vertex_input_state.flags = 0;
	vertex_input_state.pVertexBindingDescriptions = bindings;
	vertex_input_state.pVertexAttributeDescriptions = attribs;
	vertex_input_state.vertexBindingDescriptionCount = num_binds;
	vertex_input_state.vertexAttributeDescriptionCount = num_attrs;

	//
	// Primitive assembly.
	//
	input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	input_assembly_state.pNext = NULL;
	input_assembly_state.flags = 0;
	input_assembly_state.primitiveRestartEnable = VK_FALSE;

	switch (def->primitives) {
	case LINE_LIST:
		input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		break;
	case POINT_LIST:
		input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		break;
	case TRIANGLE_STRIP:
		input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
		break;
	default:
		input_assembly_state.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		break;
	}

	//
	// Viewport.
	//
	viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewport_state.pNext = NULL;
	viewport_state.flags = 0;
	viewport_state.viewportCount = 1;
	viewport_state.pViewports = NULL; // dynamic viewport state
	viewport_state.scissorCount = 1;
	viewport_state.pScissors = NULL; // dynamic scissor state

	//
	// Rasterization.
	//
	rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization_state.pNext = NULL;
	rasterization_state.flags = 0;
	rasterization_state.depthClampEnable = VK_FALSE;
	rasterization_state.rasterizerDiscardEnable = VK_FALSE;
	if (!vk.fillModeNonSolid) {
		// Point and line lists use their primitive topology.
		rasterization_state.polygonMode = VK_POLYGON_MODE_FILL;
	} else if (def->shader_type == TYPE_DOT) {
		rasterization_state.polygonMode = VK_POLYGON_MODE_POINT;
	} else {
		rasterization_state.polygonMode =
			(state_bits & GLS_POLYMODE_LINE) ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
	}

	switch (def->face_culling) {
	case CT_TWO_SIDED:
		rasterization_state.cullMode = VK_CULL_MODE_NONE;
		break;
	case CT_FRONT_SIDED:
		rasterization_state.cullMode = (def->mirror ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_BACK_BIT);
		break;
	case CT_BACK_SIDED:
		rasterization_state.cullMode = (def->mirror ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_FRONT_BIT);
		break;
	default:
		ri.Error(ERR_DROP, "create_pipeline: invalid face culling mode %i\n", def->face_culling);
		break;
	}

	rasterization_state.frontFace = VK_FRONT_FACE_CLOCKWISE; // Q3 defaults to clockwise vertex order

	// depth bias state
	if (def->polygon_offset) {
		rasterization_state.depthBiasEnable = VK_TRUE;
		rasterization_state.depthBiasClamp = 0.0f;
#ifdef USE_REVERSED_DEPTH
		rasterization_state.depthBiasConstantFactor = -r_offsetUnits->value;
		rasterization_state.depthBiasSlopeFactor = -r_offsetFactor->value;
#else
		rasterization_state.depthBiasConstantFactor = r_offsetUnits->value;
		rasterization_state.depthBiasSlopeFactor = r_offsetFactor->value;
#endif
	} else {
		rasterization_state.depthBiasEnable = VK_FALSE;
		rasterization_state.depthBiasClamp = 0.0f;
		rasterization_state.depthBiasConstantFactor = 0.0f;
		rasterization_state.depthBiasSlopeFactor = 0.0f;
	}

	if (def->line_width)
		rasterization_state.lineWidth = (float)def->line_width;
	else
		rasterization_state.lineWidth = 1.0f;

	multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample_state.pNext = NULL;
	multisample_state.flags = 0;

	multisample_state.rasterizationSamples =
		(renderPassIndex == RENDER_PASS_SCREENMAP) ? vk.screenMapSamples : vkSamples;

	multisample_state.sampleShadingEnable = VK_FALSE;
	multisample_state.minSampleShading = 1.0f;
	multisample_state.pSampleMask = NULL;
	multisample_state.alphaToCoverageEnable = alphaToCoverage;
	multisample_state.alphaToOneEnable = VK_FALSE;

	Com_Memset(&depth_stencil_state, 0, sizeof(depth_stencil_state));

	depth_stencil_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depth_stencil_state.pNext = NULL;
	depth_stencil_state.flags = 0;
	depth_stencil_state.depthTestEnable = (state_bits & GLS_DEPTHTEST_DISABLE) ? VK_FALSE : VK_TRUE;
	depth_stencil_state.depthWriteEnable = (state_bits & GLS_DEPTHMASK_TRUE) ? VK_TRUE : VK_FALSE;
#ifdef USE_REVERSED_DEPTH
	depth_stencil_state.depthCompareOp =
		(state_bits & GLS_DEPTHFUNC_EQUAL) ? VK_COMPARE_OP_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL;
#else
	depth_stencil_state.depthCompareOp =
		(state_bits & GLS_DEPTHFUNC_EQUAL) ? VK_COMPARE_OP_EQUAL : VK_COMPARE_OP_LESS_OR_EQUAL;
#endif
	depth_stencil_state.depthBoundsTestEnable = VK_FALSE;
	depth_stencil_state.stencilTestEnable = (def->shadow_phase != SHADOW_DISABLED) ? VK_TRUE : VK_FALSE;

	if (def->shadow_phase == SHADOW_EDGES) {
		depth_stencil_state.front.failOp = VK_STENCIL_OP_KEEP;
		depth_stencil_state.front.passOp = (def->face_culling == CT_FRONT_SIDED) ? VK_STENCIL_OP_INCREMENT_AND_CLAMP
																				 : VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		depth_stencil_state.front.depthFailOp = VK_STENCIL_OP_KEEP;
		depth_stencil_state.front.compareOp = VK_COMPARE_OP_ALWAYS;
		depth_stencil_state.front.compareMask = 255;
		depth_stencil_state.front.writeMask = 255;
		depth_stencil_state.front.reference = 0;

		depth_stencil_state.back = depth_stencil_state.front;

	} else if (def->shadow_phase == SHADOW_FS_QUAD) {
		depth_stencil_state.front.failOp = VK_STENCIL_OP_KEEP;
		depth_stencil_state.front.passOp = VK_STENCIL_OP_KEEP;
		depth_stencil_state.front.depthFailOp = VK_STENCIL_OP_KEEP;
		depth_stencil_state.front.compareOp = VK_COMPARE_OP_NOT_EQUAL;
		depth_stencil_state.front.compareMask = 255;
		depth_stencil_state.front.writeMask = 255;
		depth_stencil_state.front.reference = 0;

		depth_stencil_state.back = depth_stencil_state.front;
	}

	depth_stencil_state.minDepthBounds = 0.0f;
	depth_stencil_state.maxDepthBounds = 1.0f;

	Com_Memset(&attachment_blend_state, 0, sizeof(attachment_blend_state));
	attachment_blend_state.blendEnable = (state_bits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) ? VK_TRUE : VK_FALSE;

	if (def->shadow_phase == SHADOW_EDGES || def->shader_type == TYPE_SIGNLE_TEXTURE_DF ||
		def->shader_type == TYPE_DOT) {
		attachment_blend_state.colorWriteMask = 0;
	} else if (def->color_mask) {
		attachment_blend_state.colorWriteMask = (VkColorComponentFlags)(def->color_mask & 0x0F);
	} else {
		attachment_blend_state.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	}

	if (attachment_blend_state.blendEnable) {
		switch (state_bits & GLS_SRCBLEND_BITS) {
		case GLS_SRCBLEND_ZERO:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ZERO;
			break;
		case GLS_SRCBLEND_ONE:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
			break;
		case GLS_SRCBLEND_DST_COLOR:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_DST_COLOR;
			break;
		case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
			break;
		case GLS_SRCBLEND_SRC_ALPHA:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
			break;
		case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			break;
		case GLS_SRCBLEND_DST_ALPHA:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
			break;
		case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
			break;
		case GLS_SRCBLEND_ALPHA_SATURATE:
			attachment_blend_state.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
			break;
		default:
			ri.Error(ERR_DROP, "create_pipeline: invalid src blend state bits\n");
			break;
		}
		switch (state_bits & GLS_DSTBLEND_BITS) {
		case GLS_DSTBLEND_ZERO:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
			break;
		case GLS_DSTBLEND_ONE:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
			break;
		case GLS_DSTBLEND_SRC_COLOR:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR;
			break;
		case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
			break;
		case GLS_DSTBLEND_SRC_ALPHA:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
			break;
		case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			break;
		case GLS_DSTBLEND_DST_ALPHA:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
			break;
		case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
			attachment_blend_state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
			break;
		default:
			ri.Error(ERR_DROP, "create_pipeline: invalid dst blend state bits\n");
			break;
		}

		attachment_blend_state.srcAlphaBlendFactor = attachment_blend_state.srcColorBlendFactor;
		attachment_blend_state.dstAlphaBlendFactor = attachment_blend_state.dstColorBlendFactor;
		attachment_blend_state.colorBlendOp = VK_BLEND_OP_ADD;
		attachment_blend_state.alphaBlendOp = VK_BLEND_OP_ADD;

		if (def->allow_discard && vkSamples != VK_SAMPLE_COUNT_1_BIT &&
			depth_stencil_state.depthWriteEnable == VK_FALSE) {
			// try to reduce pixel fillrate for transparent surfaces, this yields 1..10% fps increase when multisampling
			// in enabled
			if (attachment_blend_state.srcColorBlendFactor == VK_BLEND_FACTOR_SRC_ALPHA &&
				attachment_blend_state.dstColorBlendFactor == VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA) {
				frag_spec_data[7].i = 1;
			} else if (attachment_blend_state.srcColorBlendFactor == VK_BLEND_FACTOR_ONE &&
					   attachment_blend_state.dstColorBlendFactor == VK_BLEND_FACTOR_ONE) {
				frag_spec_data[7].i = 2;
			}
		}
	}

	blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend_state.pNext = NULL;
	blend_state.flags = 0;
	blend_state.logicOpEnable = VK_FALSE;
	blend_state.logicOp = VK_LOGIC_OP_COPY;
	blend_state.attachmentCount = 1;
	blend_state.pAttachments = &attachment_blend_state;
	blend_state.blendConstants[0] = 0.0f;
	blend_state.blendConstants[1] = 0.0f;
	blend_state.blendConstants[2] = 0.0f;
	blend_state.blendConstants[3] = 0.0f;

	dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamic_state.pNext = NULL;
	dynamic_state.flags = 0;
	dynamic_state.dynamicStateCount = ARRAY_LEN(dynamic_state_array);
	dynamic_state.pDynamicStates = dynamic_state_array;

	create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	create_info.pNext = NULL;
	create_info.flags = 0;
	create_info.stageCount = ARRAY_LEN(shader_stages);
	create_info.pStages = shader_stages;
	create_info.pVertexInputState = &vertex_input_state;
	create_info.pInputAssemblyState = &input_assembly_state;
	create_info.pTessellationState = NULL;
	create_info.pViewportState = &viewport_state;
	create_info.pRasterizationState = &rasterization_state;
	create_info.pMultisampleState = &multisample_state;
	create_info.pDepthStencilState = &depth_stencil_state;
	create_info.pColorBlendState = &blend_state;
	create_info.pDynamicState = &dynamic_state;

	if (def->shader_type == TYPE_DOT)
		create_info.layout = vk.pipeline_layout_storage;
	else if (def->shader_type == TYPE_LIGHTALL || def->shader_type == TYPE_LIGHTALL_DLIGHT ||
			 def->shader_type == TYPE_LIGHTALL_DLIGHT_LINEAR)
		create_info.layout = vk.pipeline_layout_lightall;
	else
		create_info.layout = vk.pipeline_layout;

	if (renderPassIndex == RENDER_PASS_SCREENMAP)
		create_info.renderPass = vk.render_pass.screenmap;
	else
		create_info.renderPass = vk.render_pass.main;

	create_info.subpass = 0;
	create_info.basePipelineHandle = VK_NULL_HANDLE;
	create_info.basePipelineIndex = -1;

	VK_CHECK(qvkCreateGraphicsPipelines(vk.device, vk.pipelineCache, 1, &create_info, NULL, &pipeline));

	SET_OBJECT_NAME(pipeline, va("pipeline def#%i, pass#%i", def_index, renderPassIndex),
					VK_DEBUG_REPORT_OBJECT_TYPE_PIPELINE_EXT);

	vk.pipeline_create_count++;

	return pipeline;
}

static uint32_t vk_alloc_pipeline(const Vk_Pipeline_Def *def) {
	VK_Pipeline_t *pipeline;
	if (vk.pipelines_count >= MAX_VK_PIPELINES) {
		ri.Error(ERR_DROP, "alloc_pipeline: MAX_VK_PIPELINES reached");
		return 0;
	} else {
		int j;
		pipeline = &vk.pipelines[vk.pipelines_count];
		pipeline->def = *def;
		for (j = 0; j < RENDER_PASS_COUNT; j++) {
			pipeline->handle[j] = VK_NULL_HANDLE;
		}
		return vk.pipelines_count++;
	}
}

static VkPipeline vk_gen_pipeline(uint32_t index) {
	if (index < vk.pipelines_count) {
		VK_Pipeline_t *pipeline = vk.pipelines + index;
		const renderPass_t pass = vk.renderPassIndex;
		if (pipeline->handle[pass] == VK_NULL_HANDLE) {
			pipeline->handle[pass] = create_pipeline(&pipeline->def, pass, index);
		}
		return pipeline->handle[pass];
	} else {
		ri.Error(ERR_FATAL, "%s(%i): NULL pipeline", __func__, index);
		return VK_NULL_HANDLE;
	}
}

uint32_t vk_find_pipeline_ext(uint32_t base, const Vk_Pipeline_Def *def, qboolean use) {
	const Vk_Pipeline_Def *cur_def;
	uint32_t index;

	for (index = base; index < vk.pipelines_count; index++) {
		cur_def = &vk.pipelines[index].def;
		if (memcmp(cur_def, def, sizeof(*def)) == 0) {
			goto found;
		}
	}

	index = vk_alloc_pipeline(def);
found:

	if (use)
		vk_gen_pipeline(index);

	return index;
}

void vk_get_pipeline_def(uint32_t pipeline, Vk_Pipeline_Def *def) {
	if (pipeline >= vk.pipelines_count) {
		Com_Memset(def, 0, sizeof(*def));
	} else {
		Com_Memcpy(def, &vk.pipelines[pipeline].def, sizeof(*def));
	}
}

static void get_viewport_rect(VkRect2D *r) {
	if (backEnd.projection2D) {
		r->offset.x = 0;
		r->offset.y = 0;
		r->extent.width = vk.renderWidth;
		r->extent.height = vk.renderHeight;
	} else if (backEnd.viewParms.isCubemap) {
		r->offset.x = 0;
		r->offset.y = 0;
		r->extent.width = (uint32_t)backEnd.viewParms.viewportWidth;
		r->extent.height = (uint32_t)backEnd.viewParms.viewportHeight;
	} else {
		r->offset.x = backEnd.viewParms.viewportX * vk.renderScaleX;
		r->offset.y =
			vk.renderHeight - (backEnd.viewParms.viewportY + backEnd.viewParms.viewportHeight) * vk.renderScaleY;
		r->extent.width = (float)backEnd.viewParms.viewportWidth * vk.renderScaleX;
		r->extent.height = (float)backEnd.viewParms.viewportHeight * vk.renderScaleY;
	}
}

static void get_viewport(VkViewport *viewport, Vk_Depth_Range depth_range) {
	VkRect2D r;

	get_viewport_rect(&r);

	viewport->x = (float)r.offset.x;
	viewport->y = (float)r.offset.y;
	viewport->width = (float)r.extent.width;
	viewport->height = (float)r.extent.height;

	switch (depth_range) {
	default:
#ifdef USE_REVERSED_DEPTH
		// case DEPTH_RANGE_NORMAL:
		viewport->minDepth = 0.0f;
		viewport->maxDepth = 1.0f;
		break;
	case DEPTH_RANGE_ZERO:
		viewport->minDepth = 1.0f;
		viewport->maxDepth = 1.0f;
		break;
	case DEPTH_RANGE_ONE:
		viewport->minDepth = 0.0f;
		viewport->maxDepth = 0.0f;
		break;
	case DEPTH_RANGE_WEAPON:
		viewport->minDepth = 0.6f;
		viewport->maxDepth = 1.0f;
		break;
#else
		// case DEPTH_RANGE_NORMAL:
		viewport->minDepth = 0.0f;
		viewport->maxDepth = 1.0f;
		break;
	case DEPTH_RANGE_ZERO:
		viewport->minDepth = 0.0f;
		viewport->maxDepth = 0.0f;
		break;
	case DEPTH_RANGE_ONE:
		viewport->minDepth = 1.0f;
		viewport->maxDepth = 1.0f;
		break;
	case DEPTH_RANGE_WEAPON:
		viewport->minDepth = 0.0f;
		viewport->maxDepth = 0.3f;
		break;
#endif
	}
}

static void get_scissor_rect(VkRect2D *r) {
	if (backEnd.viewParms.isCubemap) {
		r->offset.x = 0;
		r->offset.y = 0;
		r->extent.width = (uint32_t)backEnd.viewParms.viewportWidth;
		r->extent.height = (uint32_t)backEnd.viewParms.viewportHeight;
	} else if (backEnd.viewParms.portalView != PV_NONE) {
		r->offset.x = backEnd.viewParms.scissorX;
		r->offset.y = glConfig.vidHeight - backEnd.viewParms.scissorY - backEnd.viewParms.scissorHeight;
		r->extent.width = backEnd.viewParms.scissorWidth;
		r->extent.height = backEnd.viewParms.scissorHeight;
	} else {
		get_viewport_rect(r);

		if (r->offset.x < 0)
			r->offset.x = 0;
		if (r->offset.y < 0)
			r->offset.y = 0;

		if (r->offset.x + r->extent.width > glConfig.vidWidth)
			r->extent.width = glConfig.vidWidth - r->offset.x;
		if (r->offset.y + r->extent.height > glConfig.vidHeight)
			r->extent.height = glConfig.vidHeight - r->offset.y;
	}
}

static void get_mvp_transform(float *mvp) {
	if (backEnd.projection2D) {
		float mvp0 = 2.0f / glConfig.vidWidth;
		float mvp5 = 2.0f / glConfig.vidHeight;

		mvp[0] = mvp0;
		mvp[1] = 0.0f;
		mvp[2] = 0.0f;
		mvp[3] = 0.0f;
		mvp[4] = 0.0f;
		mvp[5] = mvp5;
		mvp[6] = 0.0f;
		mvp[7] = 0.0f;
#ifdef USE_REVERSED_DEPTH
		mvp[8] = 0.0f;
		mvp[9] = 0.0f;
		mvp[10] = 0.0f;
		mvp[11] = 0.0f;
		mvp[12] = -1.0f;
		mvp[13] = -1.0f;
		mvp[14] = 1.0f;
		mvp[15] = 1.0f;
#else
		mvp[8] = 0.0f;
		mvp[9] = 0.0f;
		mvp[10] = 1.0f;
		mvp[11] = 0.0f;
		mvp[12] = -1.0f;
		mvp[13] = -1.0f;
		mvp[14] = 0.0f;
		mvp[15] = 1.0f;
#endif
	} else {
		const float *p = backEnd.viewParms.projectionMatrix;
		float proj[16];
		Com_Memcpy(proj, p, 64);

		// update q3's proj matrix (opengl) to vulkan conventions: z - [0, 1] instead of [-1, 1] and invert y direction
		proj[5] = -p[5];
		// proj[10] = ( p[10] - 1.0f ) / 2.0f;
		// proj[14] = p[14] / 2.0f;
		myGlMultMatrix(vk_world.modelview_transform, proj, mvp);
	}
}

void vk_clear_color(const vec4_t color) {

	VkClearAttachment attachment;
	VkClearRect clear_rect;

	if (!vk.active)
		return;

	attachment.colorAttachment = 0;
	attachment.clearValue.color.float32[0] = color[0];
	attachment.clearValue.color.float32[1] = color[1];
	attachment.clearValue.color.float32[2] = color[2];
	attachment.clearValue.color.float32[3] = color[3];
	attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

	get_scissor_rect(&clear_rect.rect);
	clear_rect.baseArrayLayer = 0;
	clear_rect.layerCount = 1;

	qvkCmdClearAttachments(vk.cmd->command_buffer, 1, &attachment, 1, &clear_rect);
}

void vk_clear_depth(qboolean clear_stencil) {

	VkClearAttachment attachment;
	VkClearRect clear_rect[1];

	if (!vk.active)
		return;

	if (vk_world.dirty_depth_attachment == 0)
		return;

	attachment.colorAttachment = 0;
#ifdef USE_REVERSED_DEPTH
	attachment.clearValue.depthStencil.depth = 0.0f;
#else
	attachment.clearValue.depthStencil.depth = 1.0f;
#endif
	attachment.clearValue.depthStencil.stencil = 0;
	if (clear_stencil && glConfig.stencilBits > 0) {
		attachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
	} else {
		attachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	}

	get_scissor_rect(&clear_rect[0].rect);
	clear_rect[0].baseArrayLayer = 0;
	clear_rect[0].layerCount = 1;

	qvkCmdClearAttachments(vk.cmd->command_buffer, 1, &attachment, 1, clear_rect);
}

void vk_update_mvp(const float *m) {
	float push_constants[16]; // mvp transform
	VkPipelineLayout layout;

	//
	// Specify push constants.
	//
	if (m)
		Com_Memcpy(push_constants, m, sizeof(push_constants));
	else
		get_mvp_transform(push_constants);

	Com_Memcpy(vk.cmd->mvp, push_constants, sizeof(push_constants));
	vk.cmd->mvp_valid = qtrue;

	layout = vk.cmd->active_pipeline_layout ? vk.cmd->active_pipeline_layout : vk.pipeline_layout;
	qvkCmdPushConstants(vk.cmd->command_buffer, layout, VK_SHADER_STAGE_VERTEX_BIT, 0,
						sizeof(push_constants), push_constants);

	vk.stats.push_size += sizeof(push_constants);
}

static VkBuffer shade_bufs[10];
static int bind_base;
static int bind_count;

static void vk_bind_index_attr(int index) {
	if (bind_base == -1) {
		bind_base = index;
		bind_count = 1;
	} else {
		bind_count = index - bind_base + 1;
	}
}

static void vk_bind_attr(int index, unsigned int item_size, const void *src) {
	const uint32_t offset = PAD(vk.cmd->vertex_buffer_offset, 32);
	const uint32_t size = tess.numVertexes * item_size;

	if (offset + size > vk.geometry_buffer_size) {
		// schedule geometry buffer resize
		vk.geometry_buffer_size_new = log2pad(offset + size, 1);
	} else {
		vk.cmd->buf_offset[index] = offset;
		Com_Memcpy(vk.cmd->vertex_buffer_ptr + offset, src, size);
		vk.cmd->vertex_buffer_offset = (VkDeviceSize)offset + size;
	}

	vk_bind_index_attr(index);
}

uint32_t vk_tess_index(uint32_t numIndexes, const void *src) {
	const uint32_t offset = vk.cmd->vertex_buffer_offset;
	const uint32_t size = numIndexes * sizeof(tess.indexes[0]);

	if (offset + size > vk.geometry_buffer_size) {
		// schedule geometry buffer resize
		vk.geometry_buffer_size_new = log2pad(offset + size, 1);
		return ~0U;
	} else {
		Com_Memcpy(vk.cmd->vertex_buffer_ptr + offset, src, size);
		vk.cmd->vertex_buffer_offset = (VkDeviceSize)offset + size;
		return offset;
	}
}

void vk_bind_index_buffer(VkBuffer buffer, uint32_t offset) {
	if (vk.cmd->curr_index_buffer != buffer || vk.cmd->curr_index_offset != offset)
		qvkCmdBindIndexBuffer(vk.cmd->command_buffer, buffer, offset, VK_INDEX_TYPE_UINT32);

	vk.cmd->curr_index_buffer = buffer;
	vk.cmd->curr_index_offset = offset;
}

#ifdef USE_VBO
void vk_draw_indexed(uint32_t indexCount, uint32_t firstIndex) {
	qvkCmdDrawIndexed(vk.cmd->command_buffer, indexCount, 1, firstIndex, 0, 0);
}
#endif

void vk_bind_index(void) {
#ifdef USE_VBO
	if (tess.vboIndex) {
		vk.cmd->num_indexes = 0;
		// qvkCmdBindIndexBuffer( vk.cmd->command_buffer, vk.vbo.index_buffer, tess.shader->iboOffset,
		// VK_INDEX_TYPE_UINT32 );
		return;
	}
#endif

	vk_bind_index_ext(tess.numIndexes, tess.indexes);
}

void vk_bind_index_ext(const int numIndexes, const uint32_t *indexes) {
	uint32_t offset = vk_tess_index(numIndexes, indexes);
	if (offset != ~0U) {
		vk_bind_index_buffer(vk.cmd->vertex_buffer, offset);
		vk.cmd->num_indexes = numIndexes;
	} else {
		// overflowed
		vk.cmd->num_indexes = 0;
	}
}

void vk_bind_geometry(uint32_t flags) {
	// unsigned int size;
	bind_base = -1;
	bind_count = 0;

	if ((flags & (TESS_XYZ | TESS_RGBA0 | TESS_ST0 | TESS_ST1 | TESS_ST2 | TESS_NNN | TESS_RGBA1 | TESS_RGBA2 |
				  TESS_TAN | TESS_LDIR)) == 0)
		return;

#ifdef USE_VBO
	if (tess.vboIndex) {

		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = shade_bufs[3] = shade_bufs[4] = shade_bufs[5] = shade_bufs[6] =
			shade_bufs[7] = shade_bufs[8] = shade_bufs[9] = vk.vbo.vertex_buffer;

		if (flags & TESS_XYZ) { // 0
			vk.cmd->vbo_offset[0] = tess.shader->vboOffset + 0;
			vk_bind_index_attr(0);
		}

		if (flags & TESS_RGBA0) { // 1
			vk.cmd->vbo_offset[1] = tess.shader->stages[tess.vboStage]->rgb_offset[0];
			vk_bind_index_attr(1);
		}

		if (flags & TESS_ST0) { // 2
			vk.cmd->vbo_offset[2] = tess.shader->stages[tess.vboStage]->tex_offset[0];
			vk_bind_index_attr(2);
		}

		if (flags & TESS_ST1) { // 3
			vk.cmd->vbo_offset[3] = tess.shader->stages[tess.vboStage]->tex_offset[1];
			vk_bind_index_attr(3);
		} else if (flags & TESS_TAN) {
			vk.cmd->vbo_offset[3] = tess.shader->stages[tess.vboStage]->tex_offset[0];
			vk_bind_index_attr(3);
		}

		if (flags & TESS_ST2) { // 4
			vk.cmd->vbo_offset[4] = tess.shader->stages[tess.vboStage]->tex_offset[2];
			vk_bind_index_attr(4);
		}

		if (flags & TESS_NNN) { // 5
			vk.cmd->vbo_offset[5] = tess.shader->normalOffset;
			vk_bind_index_attr(5);
		}

		if (flags & TESS_RGBA1) { // 6
			vk.cmd->vbo_offset[6] = tess.shader->stages[tess.vboStage]->rgb_offset[1];
			vk_bind_index_attr(6);
		}

		if (flags & TESS_RGBA2) { // 7
			vk.cmd->vbo_offset[7] = tess.shader->stages[tess.vboStage]->rgb_offset[2];
			vk_bind_index_attr(7);
		}

		if (flags & TESS_TAN) { // 8
			vk.cmd->vbo_offset[8] = tess.shader->needsTangent ? tess.shader->tangentOffset : tess.shader->normalOffset;
			vk_bind_index_attr(8);
			if (!(flags & TESS_LDIR)) {
				vk.cmd->vbo_offset[9] =
					tess.shader->needsLightDir ? tess.shader->lightdirOffset : tess.shader->normalOffset;
				vk_bind_index_attr(9);
			}
		}

		if (flags & TESS_LDIR) { // 9
			vk.cmd->vbo_offset[9] =
				tess.shader->needsLightDir ? tess.shader->lightdirOffset : tess.shader->normalOffset;
			vk_bind_index_attr(9);
		}

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, bind_base, bind_count, shade_bufs + bind_base,
								vk.cmd->vbo_offset + bind_base);

	} else
#endif // USE_VBO
	{
		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = shade_bufs[3] = shade_bufs[4] = shade_bufs[5] = shade_bufs[6] =
			shade_bufs[7] = shade_bufs[8] = shade_bufs[9] = vk.cmd->vertex_buffer;

		if (flags & TESS_XYZ) {
			vk_bind_attr(0, sizeof(tess.xyz[0]), &tess.xyz[0]);
		}

		if (flags & TESS_RGBA0) {
			vk_bind_attr(1, sizeof(vkColor_t), tess.svars.colors[0][0].rgba);
		}

		if (flags & TESS_ST0) {
			vk_bind_attr(2, sizeof(vec2_t), tess.svars.texcoordPtr[0]);
		}

		if (flags & TESS_ST1) {
			vk_bind_attr(3, sizeof(vec2_t), tess.svars.texcoordPtr[1]);
		} else if (flags & TESS_TAN) {
			vk.cmd->buf_offset[3] = vk.cmd->buf_offset[2];
			vk_bind_index_attr(3);
		}

		if (flags & TESS_ST2) {
			vk_bind_attr(4, sizeof(vec2_t), tess.svars.texcoordPtr[2]);
		}

		if (flags & TESS_NNN) {
			vk_bind_attr(5, sizeof(tess.normal[0]), tess.normal);
		}

		if (flags & TESS_RGBA1) {
			vk_bind_attr(6, sizeof(vkColor_t), tess.svars.colors[1][0].rgba);
		}

		if (flags & TESS_RGBA2) {
			vk_bind_attr(7, sizeof(vkColor_t), tess.svars.colors[2][0].rgba);
		}

		if (flags & TESS_TAN) {
			if (tess.shader->needsTangent) {
				vk_bind_attr(8, sizeof(tess.tangent[0]), tess.tangent);
			} else {
				vk.cmd->buf_offset[8] = vk.cmd->buf_offset[5];
				vk_bind_index_attr(8);
			}
			if (!(flags & TESS_LDIR)) {
				vk.cmd->buf_offset[9] = vk.cmd->buf_offset[5];
				vk_bind_index_attr(9);
			}
		}

		if (flags & TESS_LDIR) {
			vk_bind_attr(9, sizeof(tess.lightdir[0]), tess.lightdir);
		}

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, bind_base, bind_count, shade_bufs + bind_base,
								vk.cmd->buf_offset + bind_base);
	}
}

void vk_bind_lighting_tangent(int stage, int bundle) {
	bind_base = -1;
	bind_count = 0;

#ifdef USE_VBO
	if (tess.vboIndex) {
		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = shade_bufs[3] = vk.vbo.vertex_buffer;

		vk.cmd->vbo_offset[0] = tess.shader->vboOffset + 0;
		vk.cmd->vbo_offset[1] = tess.shader->stages[stage]->tex_offset[bundle];
		vk.cmd->vbo_offset[2] = tess.shader->normalOffset;
		vk.cmd->vbo_offset[3] = tess.shader->needsTangent ? tess.shader->tangentOffset : tess.shader->normalOffset;

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, 0, 4, shade_bufs, vk.cmd->vbo_offset + 0);
	} else
#endif // USE_VBO
	{
		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = shade_bufs[3] = vk.cmd->vertex_buffer;

		vk_bind_attr(0, sizeof(tess.xyz[0]), &tess.xyz[0]);
		vk_bind_attr(1, sizeof(vec2_t), tess.svars.texcoordPtr[bundle]);
		vk_bind_attr(2, sizeof(tess.normal[0]), tess.normal);
		if (tess.shader->needsTangent) {
			vk_bind_attr(3, sizeof(tess.tangent[0]), tess.tangent);
		} else {
			vk.cmd->buf_offset[3] = vk.cmd->buf_offset[2];
			vk_bind_index_attr(3);
		}

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, bind_base, bind_count, shade_bufs + bind_base,
								vk.cmd->buf_offset + bind_base);
	}
}

void vk_bind_lighting(int stage, int bundle) {
	bind_base = -1;
	bind_count = 0;

#ifdef USE_VBO
	if (tess.vboIndex) {

		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = vk.vbo.vertex_buffer;

		vk.cmd->vbo_offset[0] = tess.shader->vboOffset + 0;
		vk.cmd->vbo_offset[1] = tess.shader->stages[stage]->tex_offset[bundle];
		vk.cmd->vbo_offset[2] = tess.shader->normalOffset;

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, 0, 3, shade_bufs, vk.cmd->vbo_offset + 0);

	} else
#endif // USE_VBO
	{
		shade_bufs[0] = shade_bufs[1] = shade_bufs[2] = vk.cmd->vertex_buffer;

		vk_bind_attr(0, sizeof(tess.xyz[0]), &tess.xyz[0]);
		vk_bind_attr(1, sizeof(vec2_t), tess.svars.texcoordPtr[bundle]);
		vk_bind_attr(2, sizeof(tess.normal[0]), tess.normal);

		qvkCmdBindVertexBuffers(vk.cmd->command_buffer, bind_base, bind_count, shade_bufs,
								vk.cmd->buf_offset + bind_base);
	}
}

static VkSampler vk_sampler_for_image(const image_t *image) {
	Vk_Sampler_Def sampler_def;

	Com_Memset(&sampler_def, 0, sizeof(sampler_def));
	sampler_def.address_mode = image->wrapClampMode;

	if (image->flags & IMGFLAG_MIPMAP) {
		sampler_def.gl_mag_filter = gl_filter_max;
		sampler_def.gl_min_filter = gl_filter_min;
	} else {
		sampler_def.gl_mag_filter = GL_LINEAR;
		sampler_def.gl_min_filter = GL_LINEAR;
		sampler_def.noAnisotropy = qtrue;
	}

	return vk_find_sampler(&sampler_def);
}

VkDescriptorSet vk_get_material_descriptor(const image_t *diffuse, const image_t *lightmap, const image_t *normal,
										   const image_t *deluxe, const image_t *specular, const image_t *fog,
										   const image_t *shadow, const image_t *cubemap) {
	const image_t *imgs[8];
	VkDescriptorSetAllocateInfo alloc_info;
	VkDescriptorImageInfo image_infos[8];
	VkWriteDescriptorSet writes[8];
	VkDescriptorSet descriptor;
	vk_material_set_t *entry;
	VkImageView shadow_view;
	VkSampler shadow_sampler;
	VkImageView cubemap_view;
	VkSampler cubemap_sampler;
	int i;

	imgs[0] = diffuse ? diffuse : tr.whiteImage;
	imgs[1] = lightmap ? lightmap : tr.whiteImage;
	imgs[2] = normal ? normal : tr.flatNormalImage;
	imgs[3] = deluxe ? deluxe : tr.flatNormalImage;
	imgs[4] = specular ? specular : tr.whiteImage;
	imgs[5] = fog ? fog : tr.fogImage;
	imgs[6] = shadow ? shadow : tr.whiteImage;
	imgs[7] = cubemap ? cubemap : tr.defaultCubemapImage;

	if (imgs[6] == tr.screenShadowImage && vk.fboActive && vk.screen_shadow.view[0] != VK_NULL_HANDLE) {
		Vk_Sampler_Def sd;
		Com_Memset(&sd, 0, sizeof(sd));
		sd.gl_mag_filter = sd.gl_min_filter = GL_LINEAR;
		sd.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sd.max_lod_1_0 = qtrue;
		sd.noAnisotropy = qtrue;
		shadow_view = vk.screen_shadow.view[0];
		shadow_sampler = vk_find_sampler(&sd);
	} else {
		shadow_view = imgs[6]->view;
		shadow_sampler = vk_sampler_for_image(imgs[6]);
	}

	if (imgs[7] && imgs[7]->view != VK_NULL_HANDLE) {
		cubemap_view = imgs[7]->view;
		cubemap_sampler = vk_sampler_for_image(imgs[7]);
	} else {
		cubemap_view = tr.defaultCubemapImage ? tr.defaultCubemapImage->view : tr.whiteImage->view;
		cubemap_sampler = vk_sampler_for_image(tr.defaultCubemapImage ? tr.defaultCubemapImage : tr.whiteImage);
	}

	for (i = 0; i < vk_world.num_material_sets; i++) {
		entry = &vk_world.material_sets[i];
		if (entry->diffuse == imgs[0] && entry->lightmap == imgs[1] && entry->normal == imgs[2] &&
			entry->deluxe == imgs[3] && entry->specular == imgs[4] && entry->fog == imgs[5] &&
			entry->shadow == imgs[6] && entry->shadow_view == shadow_view && entry->cubemap == imgs[7] &&
			entry->cubemap_view == cubemap_view) {
			return entry->descriptor;
		}
	}

	if (vk_world.num_material_sets >= MAX_VK_MATERIAL_SETS) {
		ri.Printf(PRINT_WARNING, "WARNING: MAX_VK_MATERIAL_SETS (%d) reached\n", MAX_VK_MATERIAL_SETS);
		return vk_world.material_sets[0].descriptor;
	}

	alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.descriptorPool = vk.descriptor_pool;
	alloc_info.descriptorSetCount = 1;
	alloc_info.pSetLayouts = &vk.set_layout_material;

	VK_CHECK(qvkAllocateDescriptorSets(vk.device, &alloc_info, &descriptor));

	for (i = 0; i < 8; i++) {
		if (i == 6) {
			image_infos[i].sampler = shadow_sampler;
			image_infos[i].imageView = shadow_view;
		} else if (i == 7) {
			image_infos[i].sampler = cubemap_sampler;
			image_infos[i].imageView = cubemap_view;
		} else {
			image_infos[i].sampler = vk_sampler_for_image(imgs[i]);
			image_infos[i].imageView = imgs[i]->view;
		}
		image_infos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		writes[i].pNext = NULL;
		writes[i].dstSet = descriptor;
		writes[i].dstBinding = (uint32_t)i;
		writes[i].dstArrayElement = 0;
		writes[i].descriptorCount = 1;
		writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		writes[i].pImageInfo = &image_infos[i];
		writes[i].pBufferInfo = NULL;
		writes[i].pTexelBufferView = NULL;
	}

	qvkUpdateDescriptorSets(vk.device, ARRAY_LEN(writes), writes, 0, NULL);

	entry = &vk_world.material_sets[vk_world.num_material_sets++];
	entry->diffuse = imgs[0];
	entry->lightmap = imgs[1];
	entry->normal = imgs[2];
	entry->deluxe = imgs[3];
	entry->specular = imgs[4];
	entry->fog = imgs[5];
	entry->shadow = imgs[6];
	entry->shadow_view = shadow_view;
	entry->cubemap = imgs[7];
	entry->cubemap_view = cubemap_view;
	entry->descriptor = descriptor;

	return descriptor;
}

void vk_sync_screen_shadow_image(void) {
	VkDescriptorImageInfo info;
	VkWriteDescriptorSet write;
	Vk_Sampler_Def sd;
	int i;

	if (!vk.fboActive || vk.screen_shadow.view[0] == VK_NULL_HANDLE || tr.screenShadowImage == NULL) {
		return;
	}

	Com_Memset(&sd, 0, sizeof(sd));
	sd.gl_mag_filter = sd.gl_min_filter = GL_LINEAR;
	sd.address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	sd.max_lod_1_0 = qtrue;
	sd.noAnisotropy = qtrue;

	info.sampler = vk_find_sampler(&sd);
	info.imageView = vk.screen_shadow.view[0];
	info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	Com_Memset(&write, 0, sizeof(write));
	write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstBinding = 6;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &info;

	for (i = 0; i < vk_world.num_material_sets; i++) {
		vk_material_set_t *entry = &vk_world.material_sets[i];
		if (entry->shadow == tr.screenShadowImage && entry->shadow_view != info.imageView) {
			write.dstSet = entry->descriptor;
			qvkUpdateDescriptorSets(vk.device, 1, &write, 0, NULL);
			entry->shadow_view = info.imageView;
		}
	}
}

void vk_bind_material_descriptor(VkDescriptorSet descriptor) {
	if (vk.cmd->material_descriptor != descriptor) {
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_lightall,
								 1, 1, &descriptor, 0, NULL);
		vk.cmd->material_descriptor = descriptor;
	}
}

void vk_reset_descriptor(int index) {
	vk.cmd->descriptor_set.current[index] = VK_NULL_HANDLE;
}

void vk_update_descriptor(int index, VkDescriptorSet descriptor) {
	if (vk.cmd->descriptor_set.current[index] != descriptor) {
		vk.cmd->descriptor_set.start = (index < vk.cmd->descriptor_set.start) ? index : vk.cmd->descriptor_set.start;
		vk.cmd->descriptor_set.end = (index > vk.cmd->descriptor_set.end) ? index : vk.cmd->descriptor_set.end;
	}
	vk.cmd->descriptor_set.current[index] = descriptor;
}

void vk_update_descriptor_offset(int index, uint32_t offset) {
	vk.cmd->descriptor_set.offset[index] = offset;
}

static void vk_bind_descriptor_sets(void) {
	uint32_t offsets[2], offset_count;
	uint32_t start, end, count, i;
	VkPipelineLayout layout = vk.cmd->active_pipeline_layout ? vk.cmd->active_pipeline_layout : vk.pipeline_layout;

	start = vk.cmd->descriptor_set.start;
	if (start == ~0U)
		return;

	end = vk.cmd->descriptor_set.end;

	if (layout == vk.pipeline_layout_lightall) {
		if (start == VK_DESC_UNIFORM) {
			uint32_t ubo_offset = vk.cmd->descriptor_set.offset[0];
			qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
									 vk.pipeline_layout_lightall, 0, 1, &vk.cmd->descriptor_set.current[0], 1,
									 &ubo_offset);
		}
		vk.cmd->descriptor_set.end = 0;
		vk.cmd->descriptor_set.start = ~0U;
		return;
	}

	offset_count = 0;
	if (/*start == VK_DESC_STORAGE || */ start == VK_DESC_UNIFORM) { // uniform offset or storage offset
		offsets[offset_count++] = vk.cmd->descriptor_set.offset[start];
	}

	count = end - start + 1;

	// fill NULL descriptor gaps
	for (i = start + 1; i < end; i++) {
		if (vk.cmd->descriptor_set.current[i] == VK_NULL_HANDLE) {
			vk.cmd->descriptor_set.current[i] = tr.whiteImage->descriptor;
		}
	}

	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout, start, count,
							 vk.cmd->descriptor_set.current + start, offset_count, offsets);

	vk.cmd->descriptor_set.end = 0;
	vk.cmd->descriptor_set.start = ~0U;
}

void vk_set_color_mask(qboolean r, qboolean g, qboolean b, qboolean a) {
	VkColorComponentFlags mask = 0;
	if (r)
		mask |= VK_COLOR_COMPONENT_R_BIT;
	if (g)
		mask |= VK_COLOR_COMPONENT_G_BIT;
	if (b)
		mask |= VK_COLOR_COMPONENT_B_BIT;
	if (a)
		mask |= VK_COLOR_COMPONENT_A_BIT;
	vk.color_write_mask = mask;
}

void vk_bind_pipeline(uint32_t pipeline) {
	VkPipeline vkpipe;
	Vk_Shader_Type stype;
	VkPipelineLayout new_layout;

	if (vk.color_write_mask !=
		(VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT)) {
		if (pipeline < vk.pipelines_count) {
			Vk_Pipeline_Def def;
			vk_get_pipeline_def(pipeline, &def);
			def.color_mask = (uint8_t)(0x10 | (vk.color_write_mask & 0x0F));
			pipeline = vk_find_pipeline_ext(0, &def, qfalse);
		}
	}

	stype = vk.pipelines[pipeline].def.shader_type;
	if (stype == TYPE_LIGHTALL || stype == TYPE_LIGHTALL_DLIGHT || stype == TYPE_LIGHTALL_DLIGHT_LINEAR) {
		new_layout = vk.pipeline_layout_lightall;
	} else if (stype == TYPE_DOT) {
		new_layout = vk.pipeline_layout_storage;
	} else {
		new_layout = vk.pipeline_layout;
	}

	if (new_layout != vk.cmd->active_pipeline_layout) {
		if (new_layout == vk.pipeline_layout_lightall) {
			vk.cmd->material_descriptor = VK_NULL_HANDLE;
		} else if (new_layout == vk.pipeline_layout) {
			uint32_t s;
			for (s = 1; s < ARRAY_LEN(vk.cmd->descriptor_set.current); s++) {
				if (vk.cmd->descriptor_set.current[s] != VK_NULL_HANDLE) {
					if (s < vk.cmd->descriptor_set.start) {
						vk.cmd->descriptor_set.start = s;
					}
					if (s > vk.cmd->descriptor_set.end) {
						vk.cmd->descriptor_set.end = s;
					}
				}
			}
		}
		vk.cmd->active_pipeline_layout = new_layout;
		if (vk.cmd->mvp_valid) {
			qvkCmdPushConstants(vk.cmd->command_buffer, new_layout, VK_SHADER_STAGE_VERTEX_BIT, 0,
								sizeof(vk.cmd->mvp), vk.cmd->mvp);
			vk.stats.push_size += sizeof(vk.cmd->mvp);
		}
	}

	vkpipe = vk_gen_pipeline(pipeline);

	if (vkpipe != vk.cmd->last_pipeline) {
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vkpipe);
		vk.cmd->last_pipeline = vkpipe;
	}

	vk_world.dirty_depth_attachment |= (vk.pipelines[pipeline].def.state_bits & GLS_DEPTHMASK_TRUE);
}

static void vk_update_depth_range(Vk_Depth_Range depth_range) {
	if (vk.cmd->depth_range != depth_range) {
		VkRect2D scissor_rect;
		VkViewport viewport;

		vk.cmd->depth_range = depth_range;

		get_scissor_rect(&scissor_rect);

		if (memcmp(&vk.cmd->scissor_rect, &scissor_rect, sizeof(scissor_rect)) != 0) {
			qvkCmdSetScissor(vk.cmd->command_buffer, 0, 1, &scissor_rect);
			vk.cmd->scissor_rect = scissor_rect;
		}

		get_viewport(&viewport, depth_range);
		qvkCmdSetViewport(vk.cmd->command_buffer, 0, 1, &viewport);
	}
}

void vk_draw_geometry(Vk_Depth_Range depth_range, qboolean indexed) {

	if (vk.geometry_buffer_size_new) {
		// geometry buffer overflow happened this frame
		return;
	}

	vk_bind_descriptor_sets();

	// configure pipeline's dynamic state
	vk_update_depth_range(depth_range);

	// issue draw call(s)
#ifdef USE_VBO
	if (tess.vboIndex)
		VBO_RenderIBOItems();
	else
#endif
		if (indexed) {
		qvkCmdDrawIndexed(vk.cmd->command_buffer, vk.cmd->num_indexes, 1, 0, 0, 0);
	} else {
		qvkCmdDraw(vk.cmd->command_buffer, tess.numVertexes, 1, 0, 0);
	}
}

void vk_draw_dot(uint32_t storage_offset) {
	if (vk.geometry_buffer_size_new) {
		// geometry buffer overflow happened this frame
		return;
	}

	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_storage,
							 VK_DESC_STORAGE, 1, &vk.storage.descriptor, 1, &storage_offset);

	// configure pipeline's dynamic state
	vk_update_depth_range(DEPTH_RANGE_NORMAL);

	qvkCmdDraw(vk.cmd->command_buffer, tess.numVertexes, 1, 0, 0);
}

static void vk_begin_render_pass(VkRenderPass renderPass, VkFramebuffer frameBuffer, qboolean clearValues,
								 uint32_t width, uint32_t height) {
	VkRenderPassBeginInfo render_pass_begin_info;
	VkClearValue clear_values[3];

	// Begin render pass.

	render_pass_begin_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	render_pass_begin_info.pNext = NULL;
	render_pass_begin_info.renderPass = renderPass;
	render_pass_begin_info.framebuffer = frameBuffer;
	render_pass_begin_info.renderArea.offset.x = 0;
	render_pass_begin_info.renderArea.offset.y = 0;
	render_pass_begin_info.renderArea.extent.width = width;
	render_pass_begin_info.renderArea.extent.height = height;

	if (clearValues) {
		// attachments layout:
		// [0] - resolve/color/presentation
		// [1] - depth/stencil
		// [2] - multisampled color, optional
		Com_Memset(clear_values, 0, sizeof(clear_values));
#ifndef USE_REVERSED_DEPTH
		clear_values[1].depthStencil.depth = 1.0;
#endif
		render_pass_begin_info.clearValueCount = vk.msaaActive ? 3 : 2;
		render_pass_begin_info.pClearValues = clear_values;

		vk_world.dirty_depth_attachment = 0;
	} else {
		render_pass_begin_info.clearValueCount = 0;
		render_pass_begin_info.pClearValues = NULL;
	}

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &render_pass_begin_info, VK_SUBPASS_CONTENTS_INLINE);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}

void vk_begin_main_render_pass(void) {
	VkFramebuffer frameBuffer = vk.framebuffers.main[vk.cmd->swapchain_image_index];

	vk.renderPassIndex = RENDER_PASS_MAIN;

	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;

	// vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	// vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	vk_begin_render_pass(vk.render_pass.main, frameBuffer, qtrue, vk.renderWidth, vk.renderHeight);
}

void vk_begin_depth_prepass(void) {
	VkRenderPassBeginInfo info;
	VkClearValue clear_val;

	Com_Memset(&clear_val, 0, sizeof(clear_val));
#ifndef USE_REVERSED_DEPTH
	clear_val.depthStencil.depth = 1.0f;
#endif

	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.pNext = NULL;
	info.renderPass = vk.render_pass.depth_prepass;
	info.framebuffer = vk.framebuffers.depth_prepass;
	info.renderArea.offset.x = 0;
	info.renderArea.offset.y = 0;
	info.renderArea.extent.width = glConfig.vidWidth;
	info.renderArea.extent.height = glConfig.vidHeight;
	info.clearValueCount = 1;
	info.pClearValues = &clear_val;

	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}

void vk_begin_main_load_render_pass(void) {
	VkFramebuffer frameBuffer = vk.framebuffers.main[vk.cmd->swapchain_image_index];

	vk.renderPassIndex = RENDER_PASS_MAIN;
	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	vk_begin_render_pass(vk.render_pass.main_load, frameBuffer, qfalse, vk.renderWidth, vk.renderHeight);

	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	Com_Memset(&vk.cmd->descriptor_set, 0, sizeof(vk.cmd->descriptor_set));
	vk.cmd->descriptor_set.start = ~0U;
}

void vk_begin_sun_shadow_pass(int cascade) {
	VkRenderPassBeginInfo info;
	VkClearValue clear_val;

	Com_Memset(&clear_val, 0, sizeof(clear_val));
	clear_val.depthStencil.depth = 1.0f;

	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.pNext = NULL;
	info.renderPass = vk.render_pass.sun_shadow;
	info.framebuffer = vk.framebuffers.sun_shadow[cascade];
	info.renderArea.offset.x = 0;
	info.renderArea.offset.y = 0;
	info.renderArea.extent.width = vk.shadow_map_size;
	info.renderArea.extent.height = vk.shadow_map_size;
	info.clearValueCount = 1;
	info.pClearValues = &clear_val;

	vk.renderWidth = vk.shadow_map_size;
	vk.renderHeight = vk.shadow_map_size;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}

void vk_begin_pshadow_pass(int index) {
	VkRenderPassBeginInfo info;
	VkClearValue clear_val;

	Com_Memset(&clear_val, 0, sizeof(clear_val));
	clear_val.depthStencil.depth = 1.0f;

	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.pNext = NULL;
	info.renderPass = vk.render_pass.sun_shadow;
	info.framebuffer = vk.framebuffers.pshadow[index];
	info.renderArea.offset.x = 0;
	info.renderArea.offset.y = 0;
	info.renderArea.extent.width = 256;
	info.renderArea.extent.height = 256;
	info.clearValueCount = 1;
	info.pClearValues = &clear_val;

	vk.renderWidth = 256;
	vk.renderHeight = 256;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;
}

static uint32_t vk_alloc_uniform_data(const void *data, uint32_t size, uint32_t min_range) {
	const uint32_t offset = PAD(vk.cmd->vertex_buffer_offset, vk.uniform_alignment);
	const uint32_t alloc_size = PAD(MAX(size, min_range), vk.uniform_alignment);

	if (offset + alloc_size > vk.geometry_buffer_size) {
		vk.geometry_buffer_size_new = log2pad(offset + alloc_size, 1);
		return ~0U;
	}

	Com_Memcpy(vk.cmd->vertex_buffer_ptr + offset, data, size);
	vk.cmd->vertex_buffer_offset = offset + alloc_size;
	return offset;
}

void vk_run_depth_resolve(void) {
	VkRenderPassBeginInfo info;

	if (!vk.msaaActive || vk.depth_resolve_pipeline == VK_NULL_HANDLE) {
		return;
	}

	Com_Memset(&info, 0, sizeof(info));
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.renderPass = vk.render_pass.depth_resolve;
	info.framebuffer = vk.framebuffers.depth_resolve;
	info.renderArea.extent.width = glConfig.vidWidth;
	info.renderArea.extent.height = glConfig.vidHeight;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
	qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.depth_resolve_pipeline);
	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_post_process,
							 0, 1, &vk.depth_resolve_descriptor, 0, NULL);
	qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
	qvkCmdEndRenderPass(vk.cmd->command_buffer);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
}

void vk_run_shadowmask(const float invViewProj[16], const float sunShadowMvp[MAX_SHADOW_CASCADES][16],
					   const vec3_t eyePos, float zNear, float zFar) {
	struct {
		float invViewProj[16];
		float shadowMvp[MAX_SHADOW_CASCADES][16];
		float eyePos[4];
		float viewInfo[4];
	} ubo;
	uint32_t offset;
	int filter_idx;
	VkRenderPassBeginInfo info;
	VkDescriptorSet sets[2];

	Com_Memcpy(ubo.invViewProj, invViewProj, sizeof(ubo.invViewProj));
	Com_Memcpy(ubo.shadowMvp, sunShadowMvp, sizeof(ubo.shadowMvp));
	ubo.eyePos[0] = eyePos[0];
	ubo.eyePos[1] = eyePos[1];
	ubo.eyePos[2] = eyePos[2];
	ubo.eyePos[3] = 1.0f;
	ubo.viewInfo[0] = zFar / MAX(zNear, 0.1f);
	ubo.viewInfo[1] = zFar;
	ubo.viewInfo[2] = 1.0f / (float)vk.shadow_map_size;
	ubo.viewInfo[3] = 0.0f;

	offset = vk_alloc_uniform_data(&ubo, sizeof(ubo), sizeof(ubo));
	if (offset == ~0U) {
		return;
	}

	filter_idx = r_shadowFilter ? r_shadowFilter->integer : 1;
	if (filter_idx < 0)
		filter_idx = 0;
	if (filter_idx > 2)
		filter_idx = 2;

	Com_Memset(&info, 0, sizeof(info));
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.renderPass = vk.render_pass.screen_shadow;
	info.framebuffer = vk.framebuffers.screen_shadow[0];
	info.renderArea.extent.width = glConfig.vidWidth;
	info.renderArea.extent.height = glConfig.vidHeight;

	sets[0] = vk.cmd->shadow_uniform_descriptor;
	sets[1] = vk.shadowmask_descriptor;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
	qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.shadowmask_pipelines[filter_idx]);
	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_shadowmask, 0,
							 2, sets, 1, &offset);
	qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
	qvkCmdEndRenderPass(vk.cmd->command_buffer);

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
}

void vk_run_shadow_blur(float zNear, float zFar) {
	float viewInfo[4];
	VkRenderPassBeginInfo info;
	int pass;

	viewInfo[0] = zFar / MAX(zNear, 0.1f);
	viewInfo[1] = zFar;
	viewInfo[2] = 1.0f / (float)glConfig.vidWidth;
	viewInfo[3] = 1.0f / (float)glConfig.vidHeight;

	Com_Memset(&info, 0, sizeof(info));
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.renderPass = vk.render_pass.screen_shadow;
	info.renderArea.extent.width = glConfig.vidWidth;
	info.renderArea.extent.height = glConfig.vidHeight;

	for (pass = 0; pass < 2; pass++) {
		info.framebuffer = vk.framebuffers.screen_shadow[1 - pass];
		qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.depthblur_pipelines[pass]);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_depthblur, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
							sizeof(viewInfo), viewInfo);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_depthblur,
								 0, 1, &vk.depthblur_descriptor[pass], 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		qvkCmdEndRenderPass(vk.cmd->command_buffer);
	}

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
}

void vk_draw_depth_geometry(qboolean isSunShadow, qboolean isPshadow, qboolean alphaTest, cullType_t cull,
							int atestFunc, float atestVal, VkDescriptorSet diffuseDesc) {
	int cullIdx;
	int atestIdx = 0;
	VkPipeline pipe;
	VkViewport viewport;
	VkRect2D scissor;

	(void)atestVal;

	if (vk.geometry_buffer_size_new) {
		return;
	}

	switch (cull) {
	case CT_FRONT_SIDED:
		cullIdx = 0;
		break;
	case CT_BACK_SIDED:
		cullIdx = 1;
		break;
	default:
		cullIdx = 2;
		break;
	}

	if (alphaTest && atestFunc >= 1 && atestFunc <= 3 && diffuseDesc != VK_NULL_HANDLE) {
		atestIdx = atestFunc;
	}

	pipe = (isSunShadow || isPshadow) ? vk.shadowfill_pipelines[cullIdx][atestIdx]
									  : vk.depth_prepass_pipelines[cullIdx][atestIdx];

	if (pipe == VK_NULL_HANDLE) {
		return;
	}

	if (vk.cmd->last_pipeline != pipe) {
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
		vk.cmd->last_pipeline = pipe;
	}

	if (isSunShadow) {
		Com_Memset(&viewport, 0, sizeof(viewport));
		viewport.width = (float)vk.shadow_map_size;
		viewport.height = (float)vk.shadow_map_size;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		scissor.offset.x = 0;
		scissor.offset.y = 0;
		scissor.extent.width = vk.shadow_map_size;
		scissor.extent.height = vk.shadow_map_size;
	} else if (isPshadow) {
		Com_Memset(&viewport, 0, sizeof(viewport));
		viewport.width = 256.0f;
		viewport.height = 256.0f;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		scissor.offset.x = 0;
		scissor.offset.y = 0;
		scissor.extent.width = 256;
		scissor.extent.height = 256;
	} else {
		get_scissor_rect(&scissor);
		get_viewport(&viewport, tess.depthRange);
	}

	qvkCmdSetScissor(vk.cmd->command_buffer, 0, 1, &scissor);
	qvkCmdSetViewport(vk.cmd->command_buffer, 0, 1, &viewport);

	vk_update_mvp(NULL);

	if (atestIdx > 0) {
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout, 1, 1,
								 &diffuseDesc, 0, NULL);
	}

	if (tess.vboIndex) {
		VBO_RenderIBOItems();
	} else {
		qvkCmdDrawIndexed(vk.cmd->command_buffer, vk.cmd->num_indexes, 1, 0, 0, 0);
	}
}

void vk_draw_pshadow_geometry(int pshadowIdx, const pshadow_t *ps, const float modelMatrix[16]) {
	struct {
		float lightForward[4];
		float lightUp[4];
		float lightRight[4];
		float lightOrigin[4];
	} ubo;
	uint32_t offset;
	VkViewport viewport;
	VkRect2D scissor;
	VkDescriptorSet sets[2];
	float mvp[16];
	float invScale;
	vec3_t fwd, up, right, org;

	if (vk.geometry_buffer_size_new || vk.pshadow_pipeline == VK_NULL_HANDLE || ps == NULL) {
		return;
	}

	invScale = 1.0f / MAX(ps->viewRadius, 1.0f);

	if (modelMatrix != NULL) {
		// Transform world-space pshadow vectors into entity local space (orthonormal rotation + translation)
		vec3_t rel;
		fwd[0] = DotProduct(ps->lightViewAxis[0], &modelMatrix[0]);
		fwd[1] = DotProduct(ps->lightViewAxis[0], &modelMatrix[4]);
		fwd[2] = DotProduct(ps->lightViewAxis[0], &modelMatrix[8]);

		right[0] = DotProduct(ps->lightViewAxis[1], &modelMatrix[0]);
		right[1] = DotProduct(ps->lightViewAxis[1], &modelMatrix[4]);
		right[2] = DotProduct(ps->lightViewAxis[1], &modelMatrix[8]);

		up[0] = DotProduct(ps->lightViewAxis[2], &modelMatrix[0]);
		up[1] = DotProduct(ps->lightViewAxis[2], &modelMatrix[4]);
		up[2] = DotProduct(ps->lightViewAxis[2], &modelMatrix[8]);

		VectorSubtract(ps->lightOrigin, &modelMatrix[12], rel);
		org[0] = DotProduct(rel, &modelMatrix[0]);
		org[1] = DotProduct(rel, &modelMatrix[4]);
		org[2] = DotProduct(rel, &modelMatrix[8]);
	} else {
		VectorCopy(ps->lightViewAxis[0], fwd);
		VectorCopy(ps->lightViewAxis[1], right);
		VectorCopy(ps->lightViewAxis[2], up);
		VectorCopy(ps->lightOrigin, org);
	}

	ubo.lightForward[0] = fwd[0];
	ubo.lightForward[1] = fwd[1];
	ubo.lightForward[2] = fwd[2];
	ubo.lightForward[3] = 0.0f;

	ubo.lightUp[0] = up[0] * invScale;
	ubo.lightUp[1] = up[1] * invScale;
	ubo.lightUp[2] = up[2] * invScale;
	ubo.lightUp[3] = 0.0f;

	ubo.lightRight[0] = right[0] * invScale;
	ubo.lightRight[1] = right[1] * invScale;
	ubo.lightRight[2] = right[2] * invScale;
	ubo.lightRight[3] = 0.0f;

	ubo.lightOrigin[0] = org[0];
	ubo.lightOrigin[1] = org[1];
	ubo.lightOrigin[2] = org[2];
	ubo.lightOrigin[3] = ps->lightRadius;

	offset = vk_alloc_uniform_data(&ubo, sizeof(ubo), (uint32_t)sizeof(vkUniform_t));
	if (offset == ~0U) {
		return;
	}

	qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pshadow_pipeline);
	vk.cmd->last_pipeline = VK_NULL_HANDLE;
	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	vk.cmd->depth_range = DEPTH_RANGE_COUNT;

	get_scissor_rect(&scissor);
	get_viewport(&viewport, tess.depthRange);
	qvkCmdSetScissor(vk.cmd->command_buffer, 0, 1, &scissor);
	qvkCmdSetViewport(vk.cmd->command_buffer, 0, 1, &viewport);

	get_mvp_transform(mvp);
	qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_pshadow, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(mvp),
						mvp);

	sets[0] = vk.cmd->uniform_descriptor;
	sets[1] = vk.pshadow.descriptor[pshadowIdx];
	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_pshadow, 0, 2,
							 sets, 1, &offset);

	if (tess.vboIndex) {
		VBO_RenderIBOItems();
	} else {
		qvkCmdDrawIndexed(vk.cmd->command_buffer, vk.cmd->num_indexes, 1, 0, 0, 0);
	}
}

void vk_run_ssao(float zNear, float zFar, float fovX, float fovY) {
	float viewInfo[4];
	VkRenderPassBeginInfo info;
	int pass;

	if (!vk.fboActive || vk.ssao_pipeline == VK_NULL_HANDLE || vk.ssao.width == 0 || vk.ssao.height == 0) {
		return;
	}

	viewInfo[0] = zFar / MAX(zNear, 0.1f);
	viewInfo[1] = zFar;
	viewInfo[2] = 1.0f / ((float)vk.ssao.width * tanf(fovX * (float)M_PI / 360.0f) * 2.0f);
	viewInfo[3] = (1.0f / ((float)vk.ssao.height * tanf(fovY * (float)M_PI / 360.0f) * 2.0f)) *
				  ((float)vk.ssao.height / (float)vk.ssao.width);

	Com_Memset(&info, 0, sizeof(info));
	info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	info.renderPass = vk.render_pass.screen_shadow;
	info.framebuffer = vk.framebuffers.ssao[0];
	info.renderArea.extent.width = vk.ssao.width;
	info.renderArea.extent.height = vk.ssao.height;

	qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
	qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.ssao_pipeline);
	qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_ssao, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
						sizeof(viewInfo), viewInfo);
	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_ssao, 0, 1,
							 &vk.ssao.descriptor, 0, NULL);
	qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
	qvkCmdEndRenderPass(vk.cmd->command_buffer);

	// Two-pass bilateral depth-aware blur on half-res SSAO
	viewInfo[2] = 1.0f / (float)vk.ssao.width;
	viewInfo[3] = 1.0f / (float)vk.ssao.height;
	for (pass = 0; pass < 2; pass++) {
		info.framebuffer = vk.framebuffers.ssao[1 - pass];
		qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.ssao_blur_pipelines[pass]);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_depthblur, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
							sizeof(viewInfo), viewInfo);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_depthblur,
								 0, 1, &vk.ssao.blur_descriptor[pass], 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		qvkCmdEndRenderPass(vk.cmd->command_buffer);
	}

	vk.cmd->last_pipeline = VK_NULL_HANDLE;
}

static float vk_filmic_tonemap(float x) {
	const float SS = 0.22f;
	const float LS = 0.30f;
	const float LA = 0.10f;
	const float TS = 0.20f;
	const float TAN = 0.01f;
	const float TAD = 0.30f;
	return ((x * (SS * x + LA * LS) + TS * TAN) / (x * (SS * x + LS) + TS * TAD)) - TAN / TAD;
}

void vk_post_process(void) {
	qboolean toneMapOn, autoExpOn, ssaoOn, sunRaysOn;
	float sunUV[2] = {0.5f, 0.5f};
	float sunDot;
	static int lastExpFrame = -100;

	if (!vk.fboActive || !backEnd.doneSurfaces || backEnd.donePostProcess || vk.renderPassIndex == RENDER_PASS_SCREENMAP ||
		backEnd.viewParms.isCubemap || !r_postProcess->integer || vk.tonemap_pipeline == VK_NULL_HANDLE) {
		return;
	}

	toneMapOn = (r_hdr->integer != 0 && (r_toneMap->integer || r_forceToneMap->integer)) ? qtrue : qfalse;
	autoExpOn = (toneMapOn && (r_autoExposure->integer || r_forceAutoExposure->integer)) ? qtrue : qfalse;
	ssaoOn = (r_ssao->integer && backEnd.ssaoActive) ? qtrue : qfalse;
	sunDot = DotProduct(backEnd.refdef.sunDir, backEnd.viewParms.or.axis[0]);
	sunRaysOn = (r_drawSunRays->integer && sunDot > 0.25f) ? qtrue : qfalse;

	if (!toneMapOn && !ssaoOn && !sunRaysOn) {
		backEnd.donePostProcess = qtrue;
		return;
	}

	vk_end_render_pass();

	if (sunRaysOn) {
		float proj[16], mvp[16], sunPos[4], hpos[4];
		VkRenderPassBeginInfo info;
		float sunExtractParms[8];
		float blurParms[4];
		float dist = MAX(backEnd.viewParms.zFar * 0.5f, 512.0f);
		float strength;
		int pass;

		{
			VkImageAspectFlags aspect =
				glConfig.stencilBits ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
									 : VK_IMAGE_ASPECT_DEPTH_BIT;
			record_image_layout_transition(vk.cmd->command_buffer, vk.depth_image, aspect,
										   VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
										   VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, 0, 0);
			vk_run_depth_resolve();
		}

		VectorMA(backEnd.viewParms.or.origin, dist, backEnd.refdef.sunDir, sunPos);
		sunPos[3] = 1.0f;

		Com_Memcpy(proj, backEnd.viewParms.projectionMatrix, sizeof(proj));
		proj[5] = -proj[5];
		myGlMultMatrix(backEnd.viewParms.world.modelMatrix, proj, mvp);

		hpos[0] = mvp[0] * sunPos[0] + mvp[4] * sunPos[1] + mvp[8] * sunPos[2] + mvp[12];
		hpos[1] = mvp[1] * sunPos[0] + mvp[5] * sunPos[1] + mvp[9] * sunPos[2] + mvp[13];
		hpos[2] = mvp[2] * sunPos[0] + mvp[6] * sunPos[1] + mvp[10] * sunPos[2] + mvp[14];
		hpos[3] = mvp[3] * sunPos[0] + mvp[7] * sunPos[1] + mvp[11] * sunPos[2] + mvp[15];

		if (hpos[3] > 0.001f) {
			sunUV[0] = 0.5f + 0.5f * (hpos[0] / hpos[3]);
			sunUV[1] = 0.5f + 0.5f * (hpos[1] / hpos[3]);
		}

		strength = Com_Clamp(0.0f, 1.0f, (sunDot - 0.25f) * 1.5f);
		sunExtractParms[0] = sunUV[0];
		sunExtractParms[1] = sunUV[1];
		sunExtractParms[2] = (float)vk.sunrays.width / (float)MAX(vk.sunrays.height, 1U);
		sunExtractParms[3] = strength * 0.65f;
		sunExtractParms[4] = Com_Clamp(0.2f, 1.2f, backEnd.refdef.sunCol[0]);
		sunExtractParms[5] = Com_Clamp(0.2f, 1.2f, backEnd.refdef.sunCol[1]);
		sunExtractParms[6] = Com_Clamp(0.2f, 1.2f, backEnd.refdef.sunCol[2]);
		sunExtractParms[7] = 0.0008f;

		Com_Memset(&info, 0, sizeof(info));
		info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		info.renderPass = vk.render_pass.hdr_post;
		info.framebuffer = vk.framebuffers.sunrays[0];
		info.renderArea.extent.width = vk.sunrays.width;
		info.renderArea.extent.height = vk.sunrays.height;

		qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.sunrays_extract_pipeline);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_sunrays_extract, VK_SHADER_STAGE_FRAGMENT_BIT,
							0, sizeof(sunExtractParms), sunExtractParms);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
								 vk.pipeline_layout_sunrays_extract, 0, 1, &vk.sunrays.extract_descriptor, 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		qvkCmdEndRenderPass(vk.cmd->command_buffer);

		for (pass = 0; pass < 2; pass++) {
			blurParms[0] = sunUV[0];
			blurParms[1] = sunUV[1];
			blurParms[2] = (pass == 0) ? 0.35f : 0.65f;
			blurParms[3] = 0.85f;
			info.framebuffer = vk.framebuffers.sunrays[1 - pass];
			qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
			qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.sunrays_blur_pipeline);
			qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_sunrays_blur, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
								sizeof(blurParms), blurParms);
			qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
									 vk.pipeline_layout_sunrays_blur, 0, 1, &vk.sunrays.blur_descriptor[pass], 0,
									 NULL);
			qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
			qvkCmdEndRenderPass(vk.cmd->command_buffer);
		}

		{
			VkImageAspectFlags aspect =
				glConfig.stencilBits ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
									 : VK_IMAGE_ASPECT_DEPTH_BIT;
			record_image_layout_transition(vk.cmd->command_buffer, vk.depth_image, aspect,
										   VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
										   VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 0, 0);
		}
	}

	if (autoExpOn) {
		VkRenderPassBeginInfo info;
		VkViewport vp;
		VkRect2D sc;
		float calcParms[4];
		float copyColor[4];
		int m;

		if (!vk.exposure.calc_initialized || tr.frameCount < lastExpFrame || tr.frameCount - lastExpFrame >= 4) {
			lastExpFrame = tr.frameCount;

			Com_Memset(&vp, 0, sizeof(vp));
			vp.maxDepth = 1.0f;
			Com_Memset(&sc, 0, sizeof(sc));

			// Pass 0: scene -> 256x256
			vp.width = 256.0f;
			vp.height = 256.0f;
			sc.extent.width = 256;
			sc.extent.height = 256;
			calcParms[0] = 1.0f / (float)glConfig.vidWidth;
			calcParms[1] = 1.0f / (float)glConfig.vidHeight;
			calcParms[2] = r_pbr->integer ? 1.0f : 0.0f;
			calcParms[3] = 0.0f;

			Com_Memset(&info, 0, sizeof(info));
			info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
			info.renderPass = vk.render_pass.exposure_clear;
			info.framebuffer = vk.framebuffers.exposure_mip[0];
			info.renderArea.extent.width = 256;
			info.renderArea.extent.height = 256;

			qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
			qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.calclevels_first_pipeline);
			qvkCmdSetViewport(vk.cmd->command_buffer, 0, 1, &vp);
			qvkCmdSetScissor(vk.cmd->command_buffer, 0, 1, &sc);
			qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_calclevels, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
								sizeof(calcParms), calcParms);
			qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
									 vk.pipeline_layout_calclevels, 0, 1, &vk.color_descriptor, 0, NULL);
			qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
			qvkCmdEndRenderPass(vk.cmd->command_buffer);

			// Passes 1..4: 256->64, 64->16, 16->4, 4->1
			for (m = 0; m < 4; m++) {
				uint32_t srcDim = 256u >> (m * 2);
				uint32_t dstDim = srcDim >> 2;
				vp.width = (float)dstDim;
				vp.height = (float)dstDim;
				sc.extent.width = dstDim;
				sc.extent.height = dstDim;
				calcParms[0] = 1.0f / (float)srcDim;
				calcParms[1] = 1.0f / (float)srcDim;

				info.framebuffer = (m < 3) ? vk.framebuffers.exposure_mip[m + 1] : vk.framebuffers.exposure_target;
				info.renderArea.extent.width = dstDim;
				info.renderArea.extent.height = dstDim;

				qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
				qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.calclevels_down_pipeline);
				qvkCmdSetViewport(vk.cmd->command_buffer, 0, 1, &vp);
				qvkCmdSetScissor(vk.cmd->command_buffer, 0, 1, &sc);
				qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_calclevels, VK_SHADER_STAGE_FRAGMENT_BIT,
									0, sizeof(calcParms), calcParms);
				qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
										 vk.pipeline_layout_calclevels, 0, 1, &vk.exposure.mip_descriptor[m], 0, NULL);
				qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
				qvkCmdEndRenderPass(vk.cmd->command_buffer);
			}
		}

		copyColor[0] = copyColor[1] = copyColor[2] = 1.0f;
		copyColor[3] = vk.exposure.calc_initialized ? ((vk.exposure.format == VK_FORMAT_R16G16B16A16_SFLOAT) ? 0.03f : 0.1f)
												   : 1.0f;

		Com_Memset(&info, 0, sizeof(info));
		info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		info.renderPass = vk.render_pass.exposure_blend;
		info.framebuffer = vk.framebuffers.exposure_calc;
		info.renderArea.extent.width = 1;
		info.renderArea.extent.height = 1;

		qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.exposure_blend_pipeline);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_calclevels, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
							sizeof(copyColor), copyColor);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_calclevels,
								 0, 1, &vk.exposure.mip_descriptor[4], 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		qvkCmdEndRenderPass(vk.cmd->command_buffer);
		vk.exposure.calc_initialized = qtrue;
	}

	// Render final composite (SSAO + SunRays + ToneMap) -> post_scratch
	{
		VkRenderPassBeginInfo info;
		float toneParms[12];
		float tMin = r_forceToneMap->integer ? r_forceToneMapMin->value : tr.toneMinAvgMaxLevel[0];
		float tAvg = r_forceToneMap->integer ? r_forceToneMapAvg->value : tr.toneMinAvgMaxLevel[1];
		float tMax = r_forceToneMap->integer ? r_forceToneMapMax->value : tr.toneMinAvgMaxLevel[2];
		float aeMin = r_forceAutoExposure->integer ? r_forceAutoExposureMin->value : tr.autoExposureMinMax[0];
		float aeMax = r_forceAutoExposure->integer ? r_forceAutoExposureMax->value : tr.autoExposureMinMax[1];
		float linMin = exp2f(tMin);
		float linAvg = exp2f(tAvg);
		float linMax = exp2f(tMax);
		float whiteVal = vk_filmic_tonemap(MAX(linMax - linMin, 0.0001f));
		int flags = 0;

		if (toneMapOn)
			flags |= 1;
		if (autoExpOn)
			flags |= 2;
		if (ssaoOn)
			flags |= 4;
		if (sunRaysOn)
			flags |= 8;
		if (r_pbr->integer)
			flags |= 16;

		toneParms[0] = linMin;
		toneParms[1] = linAvg;
		toneParms[2] = linMax;
		toneParms[3] = (whiteVal > 1e-5f) ? (1.0f / whiteVal) : 1.0f;

		toneParms[4] = aeMin;
		toneParms[5] = aeMax;
		toneParms[6] = powf(2.0f, r_cameraExposure->value - (autoExpOn ? 1.0f : 0.0f));
		toneParms[7] = (float)flags;

		toneParms[8] = 1.0f;
		toneParms[9] = 0.85f;
		toneParms[10] = 1.0f;
		toneParms[11] = 0.0f;

		Com_Memset(&info, 0, sizeof(info));
		info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		info.renderPass = vk.render_pass.hdr_post;
		info.framebuffer = vk.framebuffers.post_scratch;
		info.renderArea.extent.width = glConfig.vidWidth;
		info.renderArea.extent.height = glConfig.vidHeight;

		qvkCmdBeginRenderPass(vk.cmd->command_buffer, &info, VK_SUBPASS_CONTENTS_INLINE);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.tonemap_pipeline);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_tonemap, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
							sizeof(toneParms), toneParms);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_tonemap,
								 0, 1, &vk.tonemap_descriptor, 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		qvkCmdEndRenderPass(vk.cmd->command_buffer);
	}

	// Copy post_scratch back to main color/MSAA buffer via post_resume (compatible with main pipelines)
	{
		float copyColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
		VkFramebuffer fb = vk.framebuffers.main[vk.cmd->swapchain_image_index];

		vk.renderPassIndex = RENDER_PASS_MAIN;
		vk.renderWidth = glConfig.vidWidth;
		vk.renderHeight = glConfig.vidHeight;
		vk.renderScaleX = vk.renderScaleY = 1.0f;

		vk_begin_render_pass(vk.render_pass.post_resume, fb, qfalse, vk.renderWidth, vk.renderHeight);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.post_copy_pipeline);
		qvkCmdPushConstants(vk.cmd->command_buffer, vk.pipeline_layout_calclevels, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
							sizeof(copyColor), copyColor);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_calclevels,
								 0, 1, &vk.post_scratch_descriptor, 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);

		vk.cmd->last_pipeline = VK_NULL_HANDLE;
		vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
		vk.cmd->material_descriptor = VK_NULL_HANDLE;
		Com_Memset(&vk.cmd->descriptor_set, 0, sizeof(vk.cmd->descriptor_set));
		vk.cmd->descriptor_set.start = ~0U;
		vk.cmd->depth_range = DEPTH_RANGE_COUNT;
	}

	backEnd.donePostProcess = qtrue;
}

void vk_create_cubemap_image(image_t *image, int size, int mipLevels) {
	VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
	VkCommandBuffer command_buffer;
	VkImageSubresourceRange range;
	VkImageMemoryBarrier barrier;

	image->internalFormat = format;

	if (image->handle) {
		qvkDestroyImage(vk.device, image->handle, NULL);
		image->handle = VK_NULL_HANDLE;
	}
	if (image->view) {
		qvkDestroyImageView(vk.device, image->view, NULL);
		image->view = VK_NULL_HANDLE;
	}

	{
		VkImageCreateInfo desc;
		Com_Memset(&desc, 0, sizeof(desc));
		desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		desc.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
		desc.imageType = VK_IMAGE_TYPE_2D;
		desc.format = format;
		desc.extent.width = (uint32_t)size;
		desc.extent.height = (uint32_t)size;
		desc.extent.depth = 1;
		desc.mipLevels = (uint32_t)mipLevels;
		desc.arrayLayers = 6;
		desc.samples = VK_SAMPLE_COUNT_1_BIT;
		desc.tiling = VK_IMAGE_TILING_OPTIMAL;
		desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VK_CHECK(qvkCreateImage(vk.device, &desc, NULL, &image->handle));
		allocate_and_bind_image_memory(image->handle);
	}

	{
		VkImageViewCreateInfo desc;
		Com_Memset(&desc, 0, sizeof(desc));
		desc.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		desc.image = image->handle;
		desc.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
		desc.format = format;
		desc.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		desc.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		desc.subresourceRange.baseMipLevel = 0;
		desc.subresourceRange.levelCount = (uint32_t)mipLevels;
		desc.subresourceRange.baseArrayLayer = 0;
		desc.subresourceRange.layerCount = 6;
		VK_CHECK(qvkCreateImageView(vk.device, &desc, NULL, &image->view));
	}

	command_buffer = begin_command_buffer();
	Com_Memset(&range, 0, sizeof(range));
	range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	range.baseMipLevel = 0;
	range.levelCount = (uint32_t)mipLevels;
	range.baseArrayLayer = 0;
	range.layerCount = 6;

	Com_Memset(&barrier, 0, sizeof(barrier));
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = image->handle;
	barrier.subresourceRange = range;
	barrier.srcAccessMask = 0;
	barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

	qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0,
						  0, NULL, 0, NULL, 1, &barrier);
	end_command_buffer(command_buffer, __func__);

	if (image->descriptor == VK_NULL_HANDLE) {
		VkDescriptorSetAllocateInfo desc;
		desc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		desc.pNext = NULL;
		desc.descriptorPool = vk.descriptor_pool;
		desc.descriptorSetCount = 1;
		desc.pSetLayouts = &vk.set_layout_sampler;
		VK_CHECK(qvkAllocateDescriptorSets(vk.device, &desc, &image->descriptor));
	}
	vk_update_descriptor_set(image, mipLevels > 1 ? qtrue : qfalse);
}

void vk_upload_cubemap_face(image_t *image, int face, int mip, int width, int height, const byte *data, int dataSize) {
	VkCommandBuffer command_buffer;
	VkBufferImageCopy region;
	VkImageMemoryBarrier barrier;

	if (!image || !image->handle || !data || dataSize <= 0) {
		return;
	}

	if (vk.staging_buffer.size < (VkDeviceSize)dataSize) {
		vk_alloc_staging_buffer((VkDeviceSize)dataSize);
	}
	Com_Memcpy(vk.staging_buffer.ptr, data, (size_t)dataSize);

	Com_Memset(&region, 0, sizeof(region));
	region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	region.imageSubresource.mipLevel = (uint32_t)mip;
	region.imageSubresource.baseArrayLayer = (uint32_t)face;
	region.imageSubresource.layerCount = 1;
	region.imageExtent.width = (uint32_t)width;
	region.imageExtent.height = (uint32_t)height;
	region.imageExtent.depth = 1;

	command_buffer = begin_command_buffer();

	Com_Memset(&barrier, 0, sizeof(barrier));
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = image->handle;
	barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barrier.subresourceRange.baseMipLevel = (uint32_t)mip;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = (uint32_t)face;
	barrier.subresourceRange.layerCount = 1;
	barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

	qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
						  NULL, 0, NULL, 1, &barrier);

	qvkCmdCopyBufferToImage(command_buffer, vk.staging_buffer.handle, image->handle,
							VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

	barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
	qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0,
						  NULL, 0, NULL, 1, &barrier);

	end_command_buffer(command_buffer, __func__);
}

void vk_capture_cubemap_face(image_t *cubemap, int face, int size) {
	VkCommandBuffer command_buffer;
	VkImageMemoryBarrier barriers[2];
	VkImageBlit blit;

	if (!vk.fboActive || !vk.color_image || !cubemap || !cubemap->handle) {
		return;
	}

	vk_wait_idle();
	command_buffer = begin_command_buffer();

	Com_Memset(barriers, 0, sizeof(barriers));
	barriers[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barriers[0].oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[0].newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
	barriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[0].image = vk.color_image;
	barriers[0].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barriers[0].subresourceRange.levelCount = 1;
	barriers[0].subresourceRange.layerCount = 1;
	barriers[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	barriers[0].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;

	barriers[1].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barriers[1].oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[1].newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[1].image = cubemap->handle;
	barriers[1].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barriers[1].subresourceRange.baseMipLevel = 0;
	barriers[1].subresourceRange.levelCount = 1;
	barriers[1].subresourceRange.baseArrayLayer = (uint32_t)face;
	barriers[1].subresourceRange.layerCount = 1;
	barriers[1].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	barriers[1].dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

	qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
						  NULL, 0, NULL, 2, barriers);

	Com_Memset(&blit, 0, sizeof(blit));
	blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	blit.srcSubresource.layerCount = 1;
	blit.srcOffsets[1].x = size;
	blit.srcOffsets[1].y = size;
	blit.srcOffsets[1].z = 1;
	blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	blit.dstSubresource.baseArrayLayer = (uint32_t)face;
	blit.dstSubresource.layerCount = 1;
	blit.dstOffsets[1].x = size;
	blit.dstOffsets[1].y = size;
	blit.dstOffsets[1].z = 1;

	qvkCmdBlitImage(command_buffer, vk.color_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, cubemap->handle,
					VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

	barriers[0].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
	barriers[0].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
	barriers[0].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

	barriers[1].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barriers[1].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[1].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	barriers[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

	qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0,
						  NULL, 0, NULL, 2, barriers);

	end_command_buffer(command_buffer, __func__);
}

void vk_generate_cubemap_mips(image_t *cubemap, int size, int mipLevels) {
	VkCommandBuffer command_buffer;
	int face, m;

	if (!cubemap || !cubemap->handle || mipLevels <= 1) {
		return;
	}

	command_buffer = begin_command_buffer();

	for (face = 0; face < 6; face++) {
		int mipW = size;
		int mipH = size;
		VkImageMemoryBarrier barrier;

		Com_Memset(&barrier, 0, sizeof(barrier));
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image = cubemap->handle;
		barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		barrier.subresourceRange.baseArrayLayer = (uint32_t)face;
		barrier.subresourceRange.layerCount = 1;
		barrier.subresourceRange.levelCount = 1;

		for (m = 1; m < mipLevels; m++) {
			int nextW = mipW > 1 ? mipW / 2 : 1;
			int nextH = mipH > 1 ? mipH / 2 : 1;
			VkImageBlit blit;

			barrier.subresourceRange.baseMipLevel = (uint32_t)(m - 1);
			barrier.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT;
			barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
			qvkCmdPipelineBarrier(command_buffer,
								  VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
								  VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);

			barrier.subresourceRange.baseMipLevel = (uint32_t)m;
			barrier.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
			barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
								  0, 0, NULL, 0, NULL, 1, &barrier);

			Com_Memset(&blit, 0, sizeof(blit));
			blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			blit.srcSubresource.mipLevel = (uint32_t)(m - 1);
			blit.srcSubresource.baseArrayLayer = (uint32_t)face;
			blit.srcSubresource.layerCount = 1;
			blit.srcOffsets[1].x = mipW;
			blit.srcOffsets[1].y = mipH;
			blit.srcOffsets[1].z = 1;
			blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			blit.dstSubresource.mipLevel = (uint32_t)m;
			blit.dstSubresource.baseArrayLayer = (uint32_t)face;
			blit.dstSubresource.layerCount = 1;
			blit.dstOffsets[1].x = nextW;
			blit.dstOffsets[1].y = nextH;
			blit.dstOffsets[1].z = 1;

			qvkCmdBlitImage(command_buffer, cubemap->handle, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, cubemap->handle,
							VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

			barrier.subresourceRange.baseMipLevel = (uint32_t)(m - 1);
			barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
			barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
			qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
								  0, 0, NULL, 0, NULL, 1, &barrier);

			barrier.subresourceRange.baseMipLevel = (uint32_t)m;
			barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
			qvkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
								  0, 0, NULL, 0, NULL, 1, &barrier);

			mipW = nextW;
			mipH = nextH;
		}
	}

	end_command_buffer(command_buffer, __func__);
}

void vk_readback_cubemap_face(const image_t *cubemap, int face, int size, byte *dstRgba) {
	VkImage dstImage;
	VkDeviceMemory memory;
	VkImageCreateInfo desc;
	VkMemoryRequirements reqs;
	VkMemoryAllocateInfo alloc;
	VkCommandBuffer cmd;
	VkImageMemoryBarrier barriers[2];
	VkImageCopy copy;
	VkImageSubresource sub;
	VkSubresourceLayout layout;
	byte *data;
	int y;

	if (!cubemap || !cubemap->handle || !dstRgba || size <= 0) {
		return;
	}

	vk_wait_idle();

	Com_Memset(&desc, 0, sizeof(desc));
	desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	desc.imageType = VK_IMAGE_TYPE_2D;
	desc.format = VK_FORMAT_R8G8B8A8_UNORM;
	desc.extent.width = (uint32_t)size;
	desc.extent.height = (uint32_t)size;
	desc.extent.depth = 1;
	desc.mipLevels = 1;
	desc.arrayLayers = 1;
	desc.samples = VK_SAMPLE_COUNT_1_BIT;
	desc.tiling = VK_IMAGE_TILING_LINEAR;
	desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VK_CHECK(qvkCreateImage(vk.device, &desc, NULL, &dstImage));

	qvkGetImageMemoryRequirements(vk.device, dstImage, &reqs);
	Com_Memset(&alloc, 0, sizeof(alloc));
	alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc.allocationSize = reqs.size;
	alloc.memoryTypeIndex =
		find_memory_type(reqs.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	VK_CHECK(qvkAllocateMemory(vk.device, &alloc, NULL, &memory));
	VK_CHECK(qvkBindImageMemory(vk.device, dstImage, memory, 0));

	cmd = begin_command_buffer();
	Com_Memset(barriers, 0, sizeof(barriers));
	barriers[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barriers[0].oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[0].newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
	barriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[0].image = cubemap->handle;
	barriers[0].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barriers[0].subresourceRange.baseArrayLayer = (uint32_t)face;
	barriers[0].subresourceRange.layerCount = 1;
	barriers[0].subresourceRange.levelCount = 1;
	barriers[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	barriers[0].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;

	barriers[1].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barriers[1].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	barriers[1].newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	barriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barriers[1].image = dstImage;
	barriers[1].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barriers[1].subresourceRange.layerCount = 1;
	barriers[1].subresourceRange.levelCount = 1;
	barriers[1].dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

	qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0,
						  NULL, 2, barriers);

	Com_Memset(&copy, 0, sizeof(copy));
	copy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	copy.srcSubresource.baseArrayLayer = (uint32_t)face;
	copy.srcSubresource.layerCount = 1;
	copy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	copy.dstSubresource.layerCount = 1;
	copy.extent.width = (uint32_t)size;
	copy.extent.height = (uint32_t)size;
	copy.extent.depth = 1;
	qvkCmdCopyImage(cmd, cubemap->handle, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstImage,
					VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

	barriers[0].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
	barriers[0].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
	barriers[0].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
	qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0,
						  NULL, 1, &barriers[0]);

	end_command_buffer(cmd, __func__);

	Com_Memset(&sub, 0, sizeof(sub));
	sub.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	qvkGetImageSubresourceLayout(vk.device, dstImage, &sub, &layout);
	VK_CHECK(qvkMapMemory(vk.device, memory, 0, VK_WHOLE_SIZE, 0, (void **)&data));
	data += layout.offset;
	for (y = 0; y < size; y++) {
		Com_Memcpy(dstRgba + y * size * 4, data + y * layout.rowPitch, (size_t)size * 4);
	}
	qvkUnmapMemory(vk.device, memory);

	qvkDestroyImage(vk.device, dstImage, NULL);
	qvkFreeMemory(vk.device, memory, NULL);
}

static void vk_begin_post_bloom_render_pass(void) {
	VkFramebuffer frameBuffer = vk.framebuffers.main[vk.cmd->swapchain_image_index];

	vk.renderPassIndex = RENDER_PASS_POST_BLOOM;

	vk.renderWidth = glConfig.vidWidth;
	vk.renderHeight = glConfig.vidHeight;

	// vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	// vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	vk_begin_render_pass(vk.render_pass.post_bloom, frameBuffer, qfalse, vk.renderWidth, vk.renderHeight);
}

static void vk_begin_bloom_extract_render_pass(void) {
	VkFramebuffer frameBuffer = vk.framebuffers.bloom_extract;

	// vk.renderPassIndex = RENDER_PASS_BLOOM_EXTRACT; // doesn't matter, we will use dedicated pipelines

	vk.renderWidth = gls.captureWidth;
	vk.renderHeight = gls.captureHeight;

	// vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	// vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	vk_begin_render_pass(vk.render_pass.bloom_extract, frameBuffer, qfalse, vk.renderWidth, vk.renderHeight);
}

static void vk_begin_blur_render_pass(uint32_t index) {
	VkFramebuffer frameBuffer = vk.framebuffers.blur[index];

	// vk.renderPassIndex = RENDER_PASS_BLOOM_EXTRACT; // doesn't matter, we will use dedicated pipelines

	vk.renderWidth = gls.captureWidth / (2 << (index / 2));
	vk.renderHeight = gls.captureHeight / (2 << (index / 2));

	// vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	// vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;
	vk.renderScaleX = vk.renderScaleY = 1.0f;

	vk_begin_render_pass(vk.render_pass.blur[index], frameBuffer, qfalse, vk.renderWidth, vk.renderHeight);
}

static void vk_begin_screenmap_render_pass(void) {
	VkFramebuffer frameBuffer = vk.framebuffers.screenmap;

	vk.renderPassIndex = RENDER_PASS_SCREENMAP;

	vk.renderWidth = vk.screenMapWidth;
	vk.renderHeight = vk.screenMapHeight;

	vk.renderScaleX = (float)vk.renderWidth / (float)glConfig.vidWidth;
	vk.renderScaleY = (float)vk.renderHeight / (float)glConfig.vidHeight;

	vk_begin_render_pass(vk.render_pass.screenmap, frameBuffer, qtrue, vk.renderWidth, vk.renderHeight);
}

void vk_end_render_pass(void) {
	qvkCmdEndRenderPass(vk.cmd->command_buffer);

	//	vk.renderPassIndex = RENDER_PASS_MAIN;
}

static qboolean vk_find_screenmap_drawsurfs(void) {
	const void *curCmd = &backEndData->commands.cmds;
	const drawBufferCommand_t *db_cmd;
	const drawSurfsCommand_t *ds_cmd;

	for (;;) {
		curCmd = PADP(curCmd, sizeof(void *));
		switch (*(const int *)curCmd) {
		case RC_DRAW_BUFFER:
			db_cmd = (const drawBufferCommand_t *)curCmd;
			curCmd = (const void *)(db_cmd + 1);
			break;
		case RC_COLORMASK: {
			const colorMaskCommand_t *cm_cmd = (const colorMaskCommand_t *)curCmd;
			curCmd = (const void *)(cm_cmd + 1);
			break;
		}
		case RC_CLEARDEPTH: {
			const clearDepthCommand_t *cd_cmd = (const clearDepthCommand_t *)curCmd;
			curCmd = (const void *)(cd_cmd + 1);
			break;
		}
		case RC_CLEARCOLOR: {
			const clearColorCommand_t *cc_cmd = (const clearColorCommand_t *)curCmd;
			curCmd = (const void *)(cc_cmd + 1);
			break;
		}
		case RC_DRAW_SURFS:
			ds_cmd = (const drawSurfsCommand_t *)curCmd;
			return ds_cmd->refdef.needScreenMap;
		default:
			return qfalse;
		}
	}
}

#ifndef UINT64_MAX
#define UINT64_MAX 0xFFFFFFFFFFFFFFFFULL
#endif

void vk_begin_frame(void) {
	VkCommandBufferBeginInfo begin_info;
	VkResult res;

	if (vk.frame_count++) // might happen during stereo rendering
		return;

	vk.color_write_mask =
		VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

#ifdef USE_UPLOAD_QUEUE
	vk_flush_staging_buffer(qtrue);
#endif

	vk.cmd = &vk.tess[vk.cmd_index];

	if (vk.cmd->waitForFence) {
		vk.cmd->waitForFence = qfalse;
		res = qvkWaitForFences(vk.device, 1, &vk.cmd->rendering_finished_fence, VK_FALSE, 1e10);
		if (res != VK_SUCCESS) {
			if (res == VK_ERROR_DEVICE_LOST) {
				// silently discard previous command buffer
				ri.Printf(PRINT_WARNING, "Vulkan: %s returned %s", "vkWaitForFences", vk_result_string(res));
			} else {
				ri.Error(ERR_FATAL, "Vulkan: %s returned %s", "vkWaitForFences", vk_result_string(res));
			}
		}
		VK_CHECK(qvkResetFences(vk.device, 1, &vk.cmd->rendering_finished_fence));
	}

	if (!VKimp_IsMinimized() && !vk.cmd->swapchain_image_acquired) {
		qboolean retry = qfalse;
	_retry:
		res = qvkAcquireNextImageKHR(vk.device, vk.swapchain, 1 * 1000000000ULL, vk.cmd->image_acquired, VK_NULL_HANDLE,
									 &vk.cmd->swapchain_image_index);
		// when running via RDP: "Application has already acquired the maximum number of images (0x2)"
		// probably caused by "device lost" errors
		if (res < 0) {
			if (res == VK_ERROR_OUT_OF_DATE_KHR && retry == qfalse) {
				// swapchain re-creation needed
				retry = qtrue;
				vk_restart_swapchain(__func__, res);
				goto _retry;
			} else {
				ri.Error(ERR_FATAL, "vkAcquireNextImageKHR returned %s", vk_result_string(res));
			}
		}
		vk.cmd->swapchain_image_acquired = qtrue;
	}

	begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	begin_info.pNext = NULL;
	begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	begin_info.pInheritanceInfo = NULL;

	VK_CHECK(qvkBeginCommandBuffer(vk.cmd->command_buffer, &begin_info));

	if (vk.swapchain_images_inited[vk.cmd->swapchain_image_index] == qfalse) {
		// perform initial swapchain image layout transition
		vk.swapchain_images_inited[vk.cmd->swapchain_image_index] = qtrue;
		record_image_layout_transition(vk.cmd->command_buffer, vk.swapchain_images[vk.cmd->swapchain_image_index],
									   VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, vk.initSwapchainLayout,
									   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0);
	}

	// Ensure visibility of geometry buffers writes.
	// record_buffer_memory_barrier( vk.cmd->command_buffer, vk.cmd->vertex_buffer, vk.geometry_buffer_size,
	// VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, VK_ACCESS_HOST_WRITE_BIT,
	// VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT );

#if 0
	// add explicit layout transition dependency
	if ( vk.fboActive ) {
		record_image_layout_transition( vk.cmd->command_buffer, vk.color_image, VK_IMAGE_ASPECT_COLOR_BIT,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0 );
	} else {
		record_image_layout_transition( vk.cmd->command_buffer, vk.swapchain_images[ vk.swapchain_image_index ], VK_IMAGE_ASPECT_COLOR_BIT,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 0 );
	}
#endif

	if (vk.cmd->vertex_buffer_offset > vk.stats.vertex_buffer_max) {
		vk.stats.vertex_buffer_max = vk.cmd->vertex_buffer_offset;
	}

	if (vk.stats.push_size > vk.stats.push_size_max) {
		vk.stats.push_size_max = vk.stats.push_size;
	}

	vk.cmd->last_pipeline = VK_NULL_HANDLE;

	backEnd.screenMapDone = qfalse;

	if (vk_find_screenmap_drawsurfs()) {
		vk_begin_screenmap_render_pass();
	} else {
		vk_begin_main_render_pass();
	}

	// dynamic vertex buffer layout
	vk.cmd->uniform_read_offset = 0;
	vk.cmd->vertex_buffer_offset = 0;
	Com_Memset(vk.cmd->buf_offset, 0, sizeof(vk.cmd->buf_offset));
	Com_Memset(vk.cmd->vbo_offset, 0, sizeof(vk.cmd->vbo_offset));
	vk.cmd->curr_index_buffer = VK_NULL_HANDLE;
	vk.cmd->curr_index_offset = 0;
	vk.cmd->num_indexes = 0;

	Com_Memset(&vk.cmd->descriptor_set, 0, sizeof(vk.cmd->descriptor_set));
	vk.cmd->descriptor_set.start = ~0U;
	vk.cmd->material_descriptor = VK_NULL_HANDLE;
	vk.cmd->active_pipeline_layout = VK_NULL_HANDLE;
	// vk.cmd->descriptor_set.end = 0;

	Com_Memset(&vk.cmd->scissor_rect, 0, sizeof(vk.cmd->scissor_rect));

	// other stats
	vk.stats.push_size = 0;
}

static void vk_resize_geometry_buffer(void) {
	int i;

	vk_end_render_pass();

	VK_CHECK(qvkEndCommandBuffer(vk.cmd->command_buffer));

	qvkResetCommandBuffer(vk.cmd->command_buffer, 0);

	vk_wait_idle();

	vk_release_geometry_buffers();

	vk_create_geometry_buffers(vk.geometry_buffer_size_new);
	vk.geometry_buffer_size_new = 0;

	for (i = 0; i < NUM_COMMAND_BUFFERS; i++) {
		vk_update_uniform_descriptor(vk.tess[i].uniform_descriptor, vk.tess[i].vertex_buffer);
		vk_update_uniform_descriptor_range(vk.tess[i].shadow_uniform_descriptor, vk.tess[i].vertex_buffer, 352);
	}

	ri.Printf(PRINT_DEVELOPER, "...geometry buffer resized to %iK\n", (int)(vk.geometry_buffer_size / 1024));
}

void vk_end_frame(void) {
#ifdef USE_UPLOAD_QUEUE
	VkSemaphore waits[2], signals[2];
	const VkPipelineStageFlags wait_dst_stage_mask[2] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
														 VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
#else
	const VkPipelineStageFlags wait_dst_stage_mask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
#endif
	VkSubmitInfo submit_info;

	if (vk.frame_count == 0)
		return;

	vk.frame_count = 0;

	if (vk.geometry_buffer_size_new) {
		vk_resize_geometry_buffer();
		// issue: one frame may be lost during video recording
		// solution: re-record all commands again? (might be complicated though)
		return;
	}

	if (vk.fboActive) {
		vk.cmd->last_pipeline = VK_NULL_HANDLE; // do not restore clobbered descriptors in vk_bloom()

		vk_post_process();

		if (r_bloom->integer) {
			vk_bloom();
		}

		if (backEnd.screenshotMask && vk.capture.image) {
			vk_end_render_pass();

			// render to capture FBO
			vk_begin_render_pass(vk.render_pass.capture, vk.framebuffers.capture, qfalse, gls.captureWidth,
								 gls.captureHeight);
			qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.capture_pipeline);
			qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
									 vk.pipeline_layout_post_process, 0, 1, &vk.color_descriptor, 0, NULL);

			qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		}

		if (!VKimp_IsMinimized()) {
			vk_end_render_pass();

			vk.renderWidth = gls.windowWidth;
			vk.renderHeight = gls.windowHeight;

			vk.renderScaleX = 1.0;
			vk.renderScaleY = 1.0;

			vk_begin_render_pass(vk.render_pass.gamma, vk.framebuffers.gamma[vk.cmd->swapchain_image_index], qfalse,
								 vk.renderWidth, vk.renderHeight);
			qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.gamma_pipeline);
			qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
									 vk.pipeline_layout_post_process, 0, 1, &vk.color_descriptor, 0, NULL);

			qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		}
	}

	vk_end_render_pass();

	VK_CHECK(qvkEndCommandBuffer(vk.cmd->command_buffer));

	submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submit_info.pNext = NULL;
	submit_info.commandBufferCount = 1;
	submit_info.pCommandBuffers = &vk.cmd->command_buffer;
	if (!VKimp_IsMinimized()) {
#ifdef USE_UPLOAD_QUEUE
		if (vk.image_uploaded != VK_NULL_HANDLE) {
			waits[0] = vk.cmd->image_acquired;
			waits[1] = vk.image_uploaded;
			submit_info.waitSemaphoreCount = 2;
			submit_info.pWaitSemaphores = &waits[0];
			submit_info.pWaitDstStageMask = &wait_dst_stage_mask[0];
			signals[0] = vk.swapchain_rendering_finished[vk.cmd->swapchain_image_index];
			signals[1] = vk.cmd->rendering_finished2;
			submit_info.signalSemaphoreCount = 2;
			submit_info.pSignalSemaphores = &signals[0];

			vk.rendering_finished = vk.cmd->rendering_finished2;
			vk.image_uploaded = VK_NULL_HANDLE;
		} else if (vk.rendering_finished != VK_NULL_HANDLE) {
			waits[0] = vk.cmd->image_acquired;
			waits[1] = vk.rendering_finished;
			submit_info.waitSemaphoreCount = 2;
			submit_info.pWaitSemaphores = &waits[0];
			submit_info.pWaitDstStageMask = &wait_dst_stage_mask[0];
			signals[0] = vk.swapchain_rendering_finished[vk.cmd->swapchain_image_index];
			signals[1] = vk.cmd->rendering_finished2;
			submit_info.signalSemaphoreCount = 2;
			submit_info.pSignalSemaphores = &signals[0];

			vk.rendering_finished = vk.cmd->rendering_finished2;
		} else {
			submit_info.waitSemaphoreCount = 1;
			submit_info.pWaitSemaphores = &vk.cmd->image_acquired;
			submit_info.pWaitDstStageMask = &wait_dst_stage_mask[0];
			submit_info.signalSemaphoreCount = 1;
			submit_info.pSignalSemaphores = &vk.swapchain_rendering_finished[vk.cmd->swapchain_image_index];
		}
#else
		submit_info.waitSemaphoreCount = 1;
		submit_info.pWaitSemaphores = &vk.cmd->image_acquired;
		submit_info.pWaitDstStageMask = &wait_dst_stage_mask;
		submit_info.signalSemaphoreCount = 1;
		submit_info.pSignalSemaphores = &vk.swapchain_rendering_finished[vk.cmd->swapchain_image_index];
#endif
	} else {
		submit_info.waitSemaphoreCount = 0;
		submit_info.pWaitSemaphores = NULL;
		submit_info.pWaitDstStageMask = NULL;
		submit_info.signalSemaphoreCount = 0;
		submit_info.pSignalSemaphores = NULL;
	}

	VK_CHECK(qvkQueueSubmit(vk.queue, 1, &submit_info, vk.cmd->rendering_finished_fence));
	vk.cmd->waitForFence = qtrue;

	// presentation may take undefined time to complete, we can't measure it in a reliable way
	backEnd.pc.msec = ri.Milliseconds() - backEnd.pc.msec;

	vk.renderPassIndex = RENDER_PASS_MAIN;
}

void vk_present_frame(void) {
	VkPresentInfoKHR present_info;
	VkResult res;

	if (VKimp_IsMinimized() || !vk.cmd->swapchain_image_acquired) {
		return;
	}

	if (!vk.cmd->waitForFence) {
		// nothing has been submitted this frame due to geometry buffer overflow?
		return;
	}

	present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	present_info.pNext = NULL;
	present_info.waitSemaphoreCount = 1;
	present_info.pWaitSemaphores = &vk.swapchain_rendering_finished[vk.cmd->swapchain_image_index];
	present_info.swapchainCount = 1;
	present_info.pSwapchains = &vk.swapchain;
	present_info.pImageIndices = &vk.cmd->swapchain_image_index;
	present_info.pResults = NULL;

	vk.cmd->swapchain_image_acquired = qfalse;

	res = qvkQueuePresentKHR(vk.queue, &present_info);
	switch (res) {
	case VK_SUCCESS:
		break;
	case VK_SUBOPTIMAL_KHR:
	case VK_ERROR_OUT_OF_DATE_KHR:
		// swapchain re-creation needed
		vk_restart_swapchain(__func__, res);
		return;
	case VK_ERROR_DEVICE_LOST:
		// we can ignore that
		ri.Printf(PRINT_DEVELOPER, "vkQueuePresentKHR: device lost\n");
		break;
	default:
		// or we don't
		ri.Error(ERR_FATAL, "vkQueuePresentKHR returned %s", vk_result_string(res));
	}

	// pickup next command buffer for rendering
	vk.cmd_index++;
	vk.cmd_index %= NUM_COMMAND_BUFFERS;
	vk.cmd = &vk.tess[vk.cmd_index];
}

static qboolean is_bgr(VkFormat format) {
	switch (format) {
	case VK_FORMAT_B8G8R8A8_UNORM:
	case VK_FORMAT_B8G8R8A8_SNORM:
	case VK_FORMAT_B8G8R8A8_UINT:
	case VK_FORMAT_B8G8R8A8_SINT:
	case VK_FORMAT_B8G8R8A8_SRGB:
	case VK_FORMAT_B4G4R4A4_UNORM_PACK16:
		return qtrue;
	default:
		return qfalse;
	}
}

static float half_to_float(uint16_t h) {
	const uint32_t sign = (uint32_t)(h & 0x8000u) << 16;
	const uint32_t exp = (h >> 10) & 0x1Fu;
	const uint32_t mant = h & 0x03FFu;
	uint32_t f;
	float out;

	if (exp == 0) {
		if (mant == 0) {
			f = sign;
		} else {
			uint32_t m = mant;
			uint32_t e = 127 - 14;
			while ((m & 0x0400u) == 0) {
				m <<= 1;
				e--;
			}
			m &= 0x03FFu;
			f = sign | (e << 23) | (m << 13);
		}
	} else if (exp == 31) {
		f = sign | (0xFFu << 23) | (mant << 13);
	} else {
		f = sign | ((exp + (127 - 15)) << 23) | (mant << 13);
	}

	Com_Memcpy(&out, &f, sizeof(out));
	return out;
}

void vk_read_pixels(byte *buffer, uint32_t width, uint32_t height) {
	VkCommandBuffer command_buffer;
	VkDeviceMemory memory;
	VkMemoryRequirements memory_requirements;
	VkMemoryPropertyFlags memory_reqs;
	VkMemoryPropertyFlags memory_flags;
	VkMemoryAllocateInfo alloc_info;
	VkImageSubresource subresource;
	VkSubresourceLayout layout;
	VkImageCreateInfo desc;
	VkImage srcImage;
	VkImageLayout srcImageLayout;
	VkImage dstImage;
	byte *buffer_ptr;
	byte *data;
	uint32_t pixel_width;
	uint32_t i, n;
	qboolean invalidate_ptr;

	VK_CHECK(qvkWaitForFences(vk.device, 1, &vk.cmd->rendering_finished_fence, VK_FALSE, 1e12));

	if (vk.fboActive) {
		if (vk.capture.image) {
			// dedicated capture buffer
			srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			srcImage = vk.capture.image;
		} else {
			srcImageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			srcImage = vk.color_image;
		}
	} else {
		srcImageLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		srcImage = vk.swapchain_images[vk.cmd->swapchain_image_index];
	}

	Com_Memset(&desc, 0, sizeof(desc));

	// Create image in host visible memory to serve as a destination for framebuffer pixels.
	desc.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	desc.pNext = NULL;
	desc.flags = 0;
	desc.imageType = VK_IMAGE_TYPE_2D;
	desc.format = vk.capture_format;
	desc.extent.width = width;
	desc.extent.height = height;
	desc.extent.depth = 1;
	desc.mipLevels = 1;
	desc.arrayLayers = 1;
	desc.samples = VK_SAMPLE_COUNT_1_BIT;
	desc.tiling = VK_IMAGE_TILING_LINEAR;
	desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	desc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	desc.queueFamilyIndexCount = 0;
	desc.pQueueFamilyIndices = NULL;
	desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	VK_CHECK(qvkCreateImage(vk.device, &desc, NULL, &dstImage));

	qvkGetImageMemoryRequirements(vk.device, dstImage, &memory_requirements);

	alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	alloc_info.pNext = NULL;
	alloc_info.allocationSize = memory_requirements.size;

	// host_cached bit is desirable for fast reads
	memory_reqs =
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
	alloc_info.memoryTypeIndex = find_memory_type2(memory_requirements.memoryTypeBits, memory_reqs, &memory_flags);
	if (alloc_info.memoryTypeIndex == ~0) {
		// try less explicit flags, without host_coherent
		memory_reqs = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
		alloc_info.memoryTypeIndex = find_memory_type2(memory_requirements.memoryTypeBits, memory_reqs, &memory_flags);
		if (alloc_info.memoryTypeIndex == ~0U) {
			// slowest case
			memory_reqs = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
			alloc_info.memoryTypeIndex =
				find_memory_type2(memory_requirements.memoryTypeBits, memory_reqs, &memory_flags);
			if (alloc_info.memoryTypeIndex == ~0U) {
				ri.Error(ERR_FATAL, "%s(): failed to find matching memory type for image capture", __func__);
			}
		}
	}

	if (memory_flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) {
		invalidate_ptr = qfalse;
	} else {
		// according to specification - must be performed if host_coherent is not set
		invalidate_ptr = qtrue;
	}

	VK_CHECK(qvkAllocateMemory(vk.device, &alloc_info, NULL, &memory));
	VK_CHECK(qvkBindImageMemory(vk.device, dstImage, memory, 0));

	command_buffer = begin_command_buffer();

	if (srcImageLayout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) {
		record_image_layout_transition(command_buffer, srcImage, VK_IMAGE_ASPECT_COLOR_BIT, srcImageLayout,
									   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 0);
	}

	record_image_layout_transition(command_buffer, dstImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
								   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 0);

	// end_command_buffer( command_buffer );

	// command_buffer = begin_command_buffer();

	if (vk.blitEnabled) {
		VkImageBlit region;

		region.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		region.srcSubresource.mipLevel = 0;
		region.srcSubresource.baseArrayLayer = 0;
		region.srcSubresource.layerCount = 1;
		region.srcOffsets[0].x = 0;
		region.srcOffsets[0].y = 0;
		region.srcOffsets[0].z = 0;
		region.srcOffsets[1].x = width;
		region.srcOffsets[1].y = height;
		region.srcOffsets[1].z = 1;
		region.dstSubresource = region.srcSubresource;
		region.dstOffsets[0] = region.srcOffsets[0];
		region.dstOffsets[1] = region.srcOffsets[1];

		qvkCmdBlitImage(command_buffer, srcImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstImage,
						VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region, VK_FILTER_NEAREST);

	} else {
		VkImageCopy region;

		region.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		region.srcSubresource.mipLevel = 0;
		region.srcSubresource.baseArrayLayer = 0;
		region.srcSubresource.layerCount = 1;
		region.srcOffset.x = 0;
		region.srcOffset.y = 0;
		region.srcOffset.z = 0;
		region.dstSubresource = region.srcSubresource;
		region.dstOffset = region.srcOffset;
		region.extent.width = width;
		region.extent.height = height;
		region.extent.depth = 1;

		qvkCmdCopyImage(command_buffer, srcImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstImage,
						VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
	}

	end_command_buffer(command_buffer, __func__);

	// Copy data from destination image to memory buffer.
	subresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	subresource.mipLevel = 0;
	subresource.arrayLayer = 0;

	qvkGetImageSubresourceLayout(vk.device, dstImage, &subresource, &layout);

	VK_CHECK(qvkMapMemory(vk.device, memory, 0, VK_WHOLE_SIZE, 0, (void **)&data));

	if (invalidate_ptr) {
		VkMappedMemoryRange range;
		range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		range.pNext = NULL;
		range.memory = memory;
		range.size = VK_WHOLE_SIZE;
		range.offset = 0;
		qvkInvalidateMappedMemoryRanges(vk.device, 1, &range);
	}

	data += layout.offset;

	switch (vk.capture_format) {
	case VK_FORMAT_B4G4R4A4_UNORM_PACK16:
		pixel_width = 2;
		break;
	case VK_FORMAT_R16G16B16A16_UNORM:
	case VK_FORMAT_R16G16B16A16_SFLOAT:
		pixel_width = 8;
		break;
	default:
		pixel_width = 4;
		break;
	}

	buffer_ptr = buffer + width * (height - 1) * 3;
	for (i = 0; i < height; i++) {
		switch (pixel_width) {
		case 2: {
			uint16_t *src = (uint16_t *)data;
			for (n = 0; n < width; n++) {
				buffer_ptr[n * 3 + 0] = ((src[n] >> 12) & 0xF) << 4;
				buffer_ptr[n * 3 + 1] = ((src[n] >> 8) & 0xF) << 4;
				buffer_ptr[n * 3 + 2] = ((src[n] >> 4) & 0xF) << 4;
			}
		} break;

		case 4: {
			for (n = 0; n < width; n++) {
				Com_Memcpy(&buffer_ptr[n * 3], &data[n * 4], 3);
				// buffer_ptr[n*3+0] = data[n*4+0];
				// buffer_ptr[n*3+1] = data[n*4+1];
				// buffer_ptr[n*3+2] = data[n*4+2];
			}
		} break;

		case 8: {
			const uint16_t *src = (uint16_t *)data;
			if (vk.capture_format == VK_FORMAT_R16G16B16A16_SFLOAT) {
				for (n = 0; n < width; n++) {
					for (int c = 0; c < 3; c++) {
						float v = half_to_float(src[n * 4 + c]);
						if (!(v > 0.0f)) {
							v = 0.0f;
						} else if (v > 1.0f) {
							v = 1.0f;
						}
						buffer_ptr[n * 3 + c] = (byte)(v * 255.0f + 0.5f);
					}
				}
			} else {
				for (n = 0; n < width; n++) {
					buffer_ptr[n * 3 + 0] = src[n * 4 + 0] >> 8;
					buffer_ptr[n * 3 + 1] = src[n * 4 + 1] >> 8;
					buffer_ptr[n * 3 + 2] = src[n * 4 + 2] >> 8;
				}
			}
		} break;
		}
		buffer_ptr -= width * 3;
		data += layout.rowPitch;
	}

	if (is_bgr(vk.capture_format)) {
		buffer_ptr = buffer;
		for (i = 0; i < width * height; i++) {
			byte tmp = buffer_ptr[0];
			buffer_ptr[0] = buffer_ptr[2];
			buffer_ptr[2] = tmp;
			buffer_ptr += 3;
		}
	}

	qvkDestroyImage(vk.device, dstImage, NULL);
	qvkFreeMemory(vk.device, memory, NULL);

	// restore previous layout
	if (srcImageLayout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) {
		command_buffer = begin_command_buffer();

		record_image_layout_transition(command_buffer, srcImage, VK_IMAGE_ASPECT_COLOR_BIT,
									   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, srcImageLayout, 0, 0);

		end_command_buffer(command_buffer, "restore layout");
	}
}

qboolean vk_bloom(void) {
	uint32_t i;

	if (vk.renderPassIndex == RENDER_PASS_SCREENMAP) {
		return qfalse;
	}

	if (backEnd.doneBloom || !backEnd.doneSurfaces || !vk.fboActive) {
		return qfalse;
	}

	vk_end_render_pass(); // end main

	// bloom extraction
	vk_begin_bloom_extract_render_pass();
	qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.bloom_extract_pipeline);
	qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_post_process,
							 0, 1, &vk.color_descriptor, 0, NULL);
	qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
	vk_end_render_pass();

	for (i = 0; i < VK_NUM_BLOOM_PASSES * 2; i += 2) {
		// horizontal blur
		vk_begin_blur_render_pass(i + 0);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.blur_pipeline[i + 0]);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
								 vk.pipeline_layout_post_process, 0, 1, &vk.bloom_image_descriptor[i + 0], 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		vk_end_render_pass();

		// vectical blur
		vk_begin_blur_render_pass(i + 1);
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.blur_pipeline[i + 1]);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
								 vk.pipeline_layout_post_process, 0, 1, &vk.bloom_image_descriptor[i + 1], 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
		vk_end_render_pass();
#if 0
		// horizontal blur
		vk_begin_blur_render_pass( i+0 );
		qvkCmdBindPipeline( vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.blur_pipeline[i+0] );
		qvkCmdBindDescriptorSets( vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_post_process, 0, 1, &vk.bloom_image_descriptor[i+2], 0, NULL );
		qvkCmdDraw( vk.cmd->command_buffer, 4, 1, 0, 0 );
		vk_end_render_pass();

		// vectical blur
		vk_begin_blur_render_pass( i+1 );
		qvkCmdBindPipeline( vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.blur_pipeline[i+1] );
		qvkCmdBindDescriptorSets( vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_post_process, 0, 1, &vk.bloom_image_descriptor[i+1], 0, NULL );
		qvkCmdDraw( vk.cmd->command_buffer, 4, 1, 0, 0 );
		vk_end_render_pass();
#endif
	}

	vk_begin_post_bloom_render_pass(); // begin post-bloom
	{
		VkDescriptorSet dset[VK_NUM_BLOOM_PASSES];

		for (i = 0; i < VK_NUM_BLOOM_PASSES; i++) {
			dset[i] = vk.bloom_image_descriptor[(i + 1) * 2];
		}

		// blend downscaled buffers to main fbo
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.bloom_blend_pipeline);
		qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline_layout_blend, 0,
								 ARRAY_LEN(dset), dset, 0, NULL);
		qvkCmdDraw(vk.cmd->command_buffer, 4, 1, 0, 0);
	}

	// invalidate pipeline state cache
	// vk.cmd->last_pipeline = VK_NULL_HANDLE;

	if (vk.cmd->last_pipeline != VK_NULL_HANDLE) {
		// restore last pipeline
		qvkCmdBindPipeline(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.cmd->last_pipeline);

		vk_update_mvp(NULL);

		// force depth range and viewport/scissor updates
		vk.cmd->depth_range = DEPTH_RANGE_COUNT;

		// restore clobbered descriptor sets
		for (i = 0; i < VK_NUM_BLOOM_PASSES; i++) {
			if (vk.cmd->descriptor_set.current[i] != VK_NULL_HANDLE) {
				if (i == VK_DESC_UNIFORM /*|| i == VK_DESC_STORAGE*/)
					qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
											 vk.pipeline_layout, i, 1, &vk.cmd->descriptor_set.current[i], 1,
											 &vk.cmd->descriptor_set.offset[i]);
				else
					qvkCmdBindDescriptorSets(vk.cmd->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
											 vk.pipeline_layout, i, 1, &vk.cmd->descriptor_set.current[i], 0, NULL);
			}
		}
	}

	backEnd.doneBloom = qtrue;

	return qtrue;
}
