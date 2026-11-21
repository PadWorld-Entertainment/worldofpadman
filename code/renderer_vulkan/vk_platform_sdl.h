#pragma once

#include "vulkan/vulkan.h"

void VKimp_Init(void);
void VKimp_Shutdown(void);
PFN_vkVoidFunction VKimp_GetInstanceProcAddr(VkInstance instance, const char *name);
qboolean VKimp_CreateSurface(VkInstance instance, VkSurfaceKHR *surface);
qboolean VKimp_IsMinimized(void);
void VKimp_Minimize(void);
