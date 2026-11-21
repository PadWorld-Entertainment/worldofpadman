# Vulkan Renderer

This renderer is based on Quake3e's `renderervk` backend, adapted for World of Padman.

## Structure
- **Windowing / Platform**: SDL2 integration via `vk_create_window_sdl.c` and `vk_platform_sdl.h`, plus display mode configuration in `tr_config.c`.
- **Vulkan Backend**: `vk.c`, `vk.h`, `vk_flares.c`, and `vk_vbo.c`.
- **Shaders**: GLSL sources and templates in `shaders/` are compiled to SPIR-V C headers at build time via `shaders.cmake` (`glslangValidator`) and included via generated `shader_data.h`.
- **Engine Interface**: `ref_import.c` and `tr_init.c` (`R_Export`).

## Console Commands
- `vkinfo` / `gfxinfo`: Print Vulkan device, swapchain, and renderer configuration details.
- `screenshot`, `screenshotJPEG`, `screenshotPNG`, `screenshotBMP`: Capture screenshots (honors `r_screenshotFormat` for `screenshot` and supports `levelshot` and `silent`).
