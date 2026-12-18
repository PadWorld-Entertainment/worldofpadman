set(SRCS
	cl_cgame.c
	cl_cin.c
	cin_ogm.c
	cl_console.c
	cl_input.c
	cl_keys.c
	cl_main.c
	cl_net_chan.c
	cl_parse.c
	cl_scrn.c
	cl_ui.c
	cl_avi.c
	snd_altivec.c
	snd_adpcm.c
	snd_dma.c
	snd_mem.c
	snd_mix.c
	snd_wavelet.c
	snd_main.c
	snd_codec.c
	snd_codec_wav.c
	snd_codec_ogg.c
	snd_codec_opus.c
	qal.c
	snd_openal.c
	../qcommon/cm_load.c
	../qcommon/cm_patch.c
	../qcommon/cm_polylib.c
	../qcommon/cm_test.c
	../qcommon/cm_trace.c
	../qcommon/cmd.c
	../qcommon/common.c
	../qcommon/cvar.c
	../qcommon/files.c
	../qcommon/md4.c
	../qcommon/md5.c
	../qcommon/msg.c
	../qcommon/net_chan.c
	../qcommon/net_ip.c
	../qcommon/huffman.c
	../qcommon/q_math.c
	../qcommon/q_shared.c
	../qcommon/unzip.c
	../qcommon/ioapi.c
	${QCOMMON_VM_SRCS}
	../server/sv_bot.c
	../server/sv_ccmds.c
	../server/sv_client.c
	../server/sv_discord.c
	../server/sv_http.c
	../server/sv_game.c
	../server/sv_init.c
	../server/sv_main.c
	../server/sv_mapcycle.c
	../server/sv_net_chan.c
	../server/sv_snapshot.c
	../server/sv_world.c
	../sdl/sdl_input.c
	../sdl/sdl_snd.c
	../sys/con_log.c
	../sys/sys_main.c
)

if (WIN32)
	list(APPEND SRCS ../sys/sys_win32.c)
	list(APPEND SRCS ../sys/con_passive.c)
	list(APPEND SRCS ../sys/win_resource.rc)
	if (USE_HTTP AND NOT PS4)
		list(APPEND SRCS cl_http_windows.c)
		list(APPEND SRCS ../server/sv_http_windows.c)
	endif()
else()
	if(NOT WIIU AND NOT PS5 AND NOT PS4)
		if(APPLE)
			list(APPEND SRCS ../sys/sys_osx.m)
		endif()
		list(APPEND SRCS ../sys/sys_unix.c)
		list(APPEND SRCS ../sys/con_tty.c)
	endif()
	if (USE_HTTP AND NOT PS4)
		list(APPEND SRCS cl_http_curl.c)
		list(APPEND SRCS ../server/sv_http_curl.c)
	endif()
endif()

if (USE_MUMBLE)
	list(APPEND SRCS libmumblelink.c)
endif()

if (USE_VOIP)
	list(APPEND SRCS cl_voip.c)
endif()

include(${ROOT_DIR}/cmake/wiiu.cmake OPTIONAL)
include(${ROOT_DIR}/cmake/ps5.cmake OPTIONAL)
include(${ROOT_DIR}/cmake/ps4.cmake OPTIONAL)
project(wop)
wop_add_executable(TARGET ${PROJECT_NAME} WINDOWED SRCS ${SRCS})
if(NOT PS4)
  add_asm(${PROJECT_NAME})
endif()
add_botlib(${PROJECT_NAME})
if(NOT WIIU AND NOT PS5 AND NOT PS4)
  add_dependencies(${PROJECT_NAME} cgame qagame ui ${RENDERER_LIST})
elseif(RENDERER_LIST)
  add_dependencies(${PROJECT_NAME} ${RENDERER_LIST})
endif()
target_include_directories(${PROJECT_NAME} PRIVATE ${BACKWARD_INCLUDE_DIRS})
target_compile_definitions(${PROJECT_NAME} PRIVATE ${BACKWARD_DEFINITIONS})
set(CLIENT_DEFINES)
if(WIIU)
	list(APPEND SRCS cl_assist.c)
  set(LIBS vorbisfile vorbis ogg z jpeg m wut)
elseif(PS5)
  set(LIBS renderer_vulkan opus vorbis ogg jpeg zlib)
elseif(PS4)
  set(LIBS vorbis ogg jpeg zlib)
else()
  set(LIBS backward opusfile opus vorbis theora zlib openal SDL2::SDL2 SDL2::SDL2main ${CMAKE_DL_LIBS})
endif()
if (MSVC)
	list(APPEND LIBS ws2_32 winmm psapi gdi32 ole32 winhttp)
elseif (APPLE)
	set(FRAMEWORKS Cocoa Security IOKit)
	foreach (_framework ${FRAMEWORKS})
		list(APPEND LIBS "-framework ${_framework}")
	endforeach()
	list(APPEND CLIENT_DEFINES _THREAD_SAFE=1)
else()
	set(CMAKE_REQUIRED_LIBRARIES m)
	check_symbol_exists("cosf" "math.h" HAVE_COSF)
	set(CMAKE_REQUIRED_LIBRARIES)
	if(NOT WIIU AND NOT PS5 AND NOT PS4)
  list(APPEND LIBS m rt)
endif()
endif()
target_link_libraries(${PROJECT_NAME} ${LIBS})
if (USE_VOIP)
	list(APPEND CLIENT_DEFINES USE_VOIP)
endif()
if (USE_MUMBLE)
	list(APPEND CLIENT_DEFINES USE_MUMBLE)
endif()
if (USE_HTTP AND NOT PS4)
	list(APPEND CLIENT_DEFINES USE_HTTP)
	if (MSVC)
		list(APPEND LIBS wininet)
	else()
		list(APPEND LIBS curl)
	endif()
endif()
if (USE_RENDERER_DLOPEN)
	list(APPEND CLIENT_DEFINES USE_RENDERER_DLOPEN)
	target_link_libraries(${PROJECT_NAME} ${LIBS})
else()
	# if we don't use dlopen for loading the renderer library, we give the gl2 renderer
	# the highest priority
	if (BUILD_RENDERER_OPENGL2)
		target_link_libraries(${PROJECT_NAME} renderer_opengl2)
	elseif (BUILD_RENDERER_VULKAN)
		target_link_libraries(${PROJECT_NAME} renderer_vulkan)
	elseif (NOT PS4)
		target_link_libraries(${PROJECT_NAME} renderer_opengl1)
	endif()
endif()
if (CLIENT_DEFINES)
	target_compile_definitions(${PROJECT_NAME} PRIVATE ${CLIENT_DEFINES})
endif()

include(${ROOT_DIR}/cmake/wiiu_post.cmake OPTIONAL)
include(${ROOT_DIR}/cmake/ps5_post.cmake OPTIONAL)
include(${ROOT_DIR}/cmake/ps4_post.cmake OPTIONAL)
