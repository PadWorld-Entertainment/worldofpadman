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
  cl_assist.c
  ../input/con_osk.c
  ../asm/snapvector.c
  ../asm/ftola.c
  ../renderercommon/puff.c
)
