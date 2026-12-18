include_directories(${CODE_DIR})
if(NOT PS4)
  return()
endif()
list(REMOVE_ITEM SRCS
  ../sdl/sdl_input.c
  ../sdl/sdl_snd.c
  ../sys/sys_unix.c
  ../sys/con_tty.c
  ../sys/con_log.c
  ../sys/sys_main.c
  ../qcommon/vm_x86.c
  ../qcommon/vm_aarch64.c
  ../qcommon/vm_armv7l.c
  ../qcommon/vm_powerpc.c
  ../server/sv_discord.c
  ../server/sv_http.c
)
list(APPEND SRCS
  ../ps4/user_mem.c
  ../ps4/ps4_sys.c
  ../ps4/net_ps4.c
  ../ps5/ps5_shared.c
  ../ps5/ps5_input.c
  ../ps4/ps4_pad.c
  ../ps4/ps4_snd.c
  cl_assist.c
  ../input/con_osk.c
  ../asm/snapvector.c
  ../asm/ftola.c
  ../renderercommon/puff.c
)

function(ps4_add_native_module MOD DEFINE INCDIR)
  set(MOD_SRCS ${ARGN})
  add_library(wop_${MOD}_objs OBJECT ${MOD_SRCS})
  target_compile_definitions(wop_${MOD}_objs PRIVATE ${DEFINE})
  target_compile_options(wop_${MOD}_objs PRIVATE -fvisibility=hidden)
  target_include_directories(wop_${MOD}_objs PRIVATE ${INCDIR} ${CODE_DIR}/game ${CODE_DIR}/qcommon ${CODE_DIR}/ps5 ${CODE_DIR}/sys)
  set(OUT_OBJ "${CMAKE_CURRENT_BINARY_DIR}/${MOD}_native.o")
  set(PART_OBJ "${CMAKE_CURRENT_BINARY_DIR}/native_tmp/${MOD}_partial.o")
  set(REN_OBJ "${CMAKE_CURRENT_BINARY_DIR}/native_tmp/${MOD}_renamed.o")
  set(LD_SCRIPT "${CODE_DIR}/ps5/ps5_${MOD}.ld")
  add_custom_command(
    OUTPUT ${OUT_OBJ}
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/native_tmp"
    COMMAND "${OO_PS4_TOOLCHAIN}/bin/linux/ld.lld" -r -T "${LD_SCRIPT}" $<TARGET_OBJECTS:wop_${MOD}_objs> -o "${PART_OBJ}"
    COMMAND /usr/bin/objcopy --redefine-sym dllEntry=${MOD}_dllEntry --redefine-sym vmMain=${MOD}_vmMain "${PART_OBJ}" "${REN_OBJ}"
    COMMAND /usr/bin/objcopy -G ${MOD}_dllEntry -G ${MOD}_vmMain -G __${MOD}_data_start -G __${MOD}_data_end -G __${MOD}_bss_start -G __${MOD}_bss_end "${REN_OBJ}" "${OUT_OBJ}"
    DEPENDS wop_${MOD}_objs ${MOD_SRCS} "${LD_SCRIPT}"
    COMMAND_EXPAND_LISTS
    COMMENT "Building native PS4 ${MOD} module"
  )
  set(PS4_${MOD}_NATIVE_OBJ "${OUT_OBJ}" PARENT_SCOPE)
endfunction()

file(GLOB PS4_QAGAME_SRCS "${CODE_DIR}/game/*.c")
list(APPEND PS4_QAGAME_SRCS "${CODE_DIR}/qcommon/q_math.c" "${CODE_DIR}/qcommon/q_shared.c")
ps4_add_native_module(qagame QAGAME "${CODE_DIR}/game" ${PS4_QAGAME_SRCS})

file(GLOB PS4_CGAME_SRCS "${CODE_DIR}/cgame/*.c")
list(APPEND PS4_CGAME_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_pmove.c"
  "${CODE_DIR}/game/bg_slidemove.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps4_add_native_module(cgame CGAME "${CODE_DIR}/cgame" ${PS4_CGAME_SRCS})

file(GLOB PS4_UI_SRCS "${CODE_DIR}/ui/*.c")
list(APPEND PS4_UI_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps4_add_native_module(ui UI "${CODE_DIR}/ui" ${PS4_UI_SRCS})

list(APPEND SRCS ${PS4_qagame_NATIVE_OBJ} ${PS4_cgame_NATIVE_OBJ} ${PS4_ui_NATIVE_OBJ})
