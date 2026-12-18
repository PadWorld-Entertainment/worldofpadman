#include "tr_local.h"
#include "tr_config.h"
#include "vk_platform_sdl.h"

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr( VkInstance instance, const char *name );

static cvar_t *r_ps5Height;
static cvar_t *r_ps5Refresh;

void VKimp_Init( void )
{
	int height;
	int width;

	ri.Printf( PRINT_ALL, "\n...Creating PS5 display window (Vulkan RADV)...\n" );
	R_InitDisplayResolution();
	r_ps5Height = ri.Cvar_Get( "r_ps5Height", "2160", CVAR_ARCHIVE );
	r_ps5Refresh = ri.Cvar_Get( "r_ps5Refresh", "0", CVAR_ARCHIVE | CVAR_LATCH );
	ri.Cvar_Get( "r_availableModes", "3840x2160 2560x1440 1920x1080", CVAR_ROM );
	ri.Cvar_Get( "r_swapInterval", "0", CVAR_ARCHIVE | CVAR_LATCH );
	glConfig.colorBits = 32;
	glConfig.depthBits = 24;
	glConfig.stencilBits = 8;
	glConfig.isFullscreen = qtrue;

	height = r_ps5Height->integer;
	if ( r_mode->integer == -1 ) {
		height = ri.Cvar_VariableIntegerValue( "r_customheight" );
	}
	if ( height != 1080 && height != 1440 && height != 2160 ) {
		height = 2160;
	}
	width = height * 16 / 9;

	glConfig.displayAspect = (float)width / (float)height;
	R_SetWinMode( -2, width, height, 60 );
	ri.IN_Init( NULL );
}

PFN_vkVoidFunction VKimp_GetInstanceProcAddr( VkInstance instance, const char *name )
{
	return vk_icdGetInstanceProcAddr( instance, name );
}

qboolean VKimp_CreateSurface( VkInstance instance, VkSurfaceKHR *surface )
{
#define ICD( name ) PFN_##name q##name = (PFN_##name)vk_icdGetInstanceProcAddr( instance, #name ); \
	if ( !q##name ) { ri.Error( ERR_FATAL, "VKimp_CreateSurface: missing " #name ); }
	ICD( vkEnumeratePhysicalDevices )
	ICD( vkGetPhysicalDeviceDisplayPropertiesKHR )
	ICD( vkGetDisplayModePropertiesKHR )
	ICD( vkCreateDisplayPlaneSurfaceKHR )
#undef ICD

	VkPhysicalDevice device;
	VkDisplayPropertiesKHR display;
	VkDisplayModePropertiesKHR modes[32];
	VkDisplaySurfaceCreateInfoKHR desc;
	uint32_t count, i, pick;
	VkResult res;

	count = 1;
	res = qvkEnumeratePhysicalDevices( instance, &count, &device );
	if ( ( res != VK_SUCCESS && res != VK_INCOMPLETE ) || count == 0 ) {
		ri.Error( ERR_FATAL, "VKimp_CreateSurface: no physical device (%d)", (int)res );
	}
	count = 1;
	res = qvkGetPhysicalDeviceDisplayPropertiesKHR( device, &count, &display );
	if ( ( res != VK_SUCCESS && res != VK_INCOMPLETE ) || count == 0 ) {
		ri.Error( ERR_FATAL, "VKimp_CreateSurface: no display (%d)", (int)res );
	}
	count = ARRAY_LEN( modes );
	res = qvkGetDisplayModePropertiesKHR( device, display.display, &count, modes );
	if ( ( res != VK_SUCCESS && res != VK_INCOMPLETE ) || count == 0 ) {
		ri.Error( ERR_FATAL, "VKimp_CreateSurface: no display mode (%d)", (int)res );
	}

	pick = count;
	for ( i = 0; i < count; i++ ) {
		const VkDisplayModeParametersKHR *mp = &modes[i].parameters;
		ri.Printf( PRINT_ALL, "display mode %u: %ux%u at %.2f Hz\n", i, mp->visibleRegion.width, mp->visibleRegion.height, mp->refreshRate / 1000.0 );
		if ( pick != count ) continue;
		if ( (int)mp->visibleRegion.height != glConfig.vidHeight ) continue;
		if ( r_ps5Refresh->integer > 0 && mp->refreshRate > (uint32_t)( r_ps5Refresh->integer * 1000 + 500 ) ) continue;
		pick = i;
	}
	if ( pick == count ) pick = 0;

	memset( &desc, 0, sizeof( desc ) );
	desc.sType = VK_STRUCTURE_TYPE_DISPLAY_SURFACE_CREATE_INFO_KHR;
	desc.displayMode = modes[pick].displayMode;
	desc.planeIndex = 0;
	desc.planeStackIndex = 0;
	desc.transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	desc.globalAlpha = 1.0f;
	desc.alphaMode = VK_DISPLAY_PLANE_ALPHA_OPAQUE_BIT_KHR;
	desc.imageExtent = modes[pick].parameters.visibleRegion;

	res = qvkCreateDisplayPlaneSurfaceKHR( instance, &desc, NULL, surface );
	if ( res != VK_SUCCESS ) {
		ri.Error( ERR_FATAL, "VKimp_CreateSurface: vkCreateDisplayPlaneSurfaceKHR failed (%d)", (int)res );
	}

	unsigned int hz = ( modes[pick].parameters.refreshRate + 500 ) / 1000;
	R_SetWinMode( -2, desc.imageExtent.width, desc.imageExtent.height, hz );
	ri.Printf( PRINT_ALL, "PS5 display: mode %u, %ux%u at %u Hz\n", pick, desc.imageExtent.width, desc.imageExtent.height, hz );
	return qtrue;
}

void VKimp_Shutdown( void )
{
	ri.IN_Shutdown();
}

qboolean VKimp_IsMinimized( void )
{
	return qfalse;
}

void VKimp_Minimize( void )
{
}
