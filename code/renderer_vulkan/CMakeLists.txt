include(shaders.cmake)

set(SRCS
	tr_animation.c
	tr_backend.c
	tr_bsp.c
	tr_cmds.c
	tr_curve.c
	tr_image.c
	tr_image_dds.c
	tr_init.c
	tr_light.c
	tr_main.c
	tr_marks.c
	tr_mesh.c
	tr_model.c
	tr_model_iqm.c
	tr_scene.c
	tr_shade.c
	tr_shade_calc.c
	tr_shader.c
	tr_shadows.c
	tr_sky.c
	tr_surface.c
	tr_world.c
	vk.c
	vk_flares.c
	vk_vbo.c
	tr_config.c
	../renderercommon/tr_noise.c
	ref_import.c
	$<$<BOOL:${PS5}>:${CMAKE_SOURCE_DIR}/code/ps5/vk_create_window_ps5.c>
	$<$<NOT:$<BOOL:${PS5}>>:vk_create_window_sdl.c>
	../renderercommon/tr_font.c
	../renderercommon/tr_image_bmp.c
	../renderercommon/tr_image_jpg.c
	../renderercommon/tr_image_pcx.c
	../renderercommon/tr_image_png.c
	../renderercommon/tr_image_tga.c
	../renderercommon/tr_shared.c
	${shader_headers}
)

if (USE_RENDERER_DLOPEN)
	list(APPEND SRCS ../qcommon/q_shared.c ../qcommon/q_math.c ../renderercommon/puff.c)
endif()

project(renderer_vulkan)
wop_add_library(TARGET ${PROJECT_NAME} SRCS ${SRCS})
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
if(PS5)
	target_link_libraries(${PROJECT_NAME} jpeg zlib)
else()
	target_link_libraries(${PROJECT_NAME} jpeg zlib SDL2::SDL2)
endif()
if (MSVC)
	target_link_libraries(${PROJECT_NAME} ws2_32 winmm psapi gdi32 ole32)
endif()
if (USE_RENDERER_DLOPEN)
	target_compile_definitions(${PROJECT_NAME} PRIVATE USE_RENDERER_DLOPEN)
endif()

if(PS5)
	target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()
