project(cgame)
set(SRCS
	cg_main.c
	cg_advanced2d.c
	cg_catch.c
	cg_consolecmds.c
	cg_cutscene2d.c
	cg_draw.c
	cg_drawtools.c
	cg_effects.c
	cg_ents.c
	cg_event.c
	cg_freezetag.c
	cg_info.c
	cg_lensflare.c
	cg_localents.c
	cg_marks.c
	cg_misc.c
	cg_players.c
	cg_playerstate.c
	cg_predict.c
	cg_scoreboard.c
	cg_servercmds.c
	cg_snapshot.c
	cg_spraylogo.c
	cg_spriteparticles.c
	cg_view.c
	cg_weapons.c

	../game/bg_misc.c
	../game/bg_pmove.c
	../game/bg_slidemove.c
	../game/bg_lib.c

	../qcommon/q_math.c
	../qcommon/q_shared.c
)
set(LIB_SRCS cg_syscalls.c)
set(QVM_SRCS ${SRCS} cg_syscalls.asm)
list(APPEND SRCS ${LIB_SRCS})
wop_add_library(TARGET ${PROJECT_NAME} GAME SRCS ${SRCS})
target_compile_definitions(${PROJECT_NAME} PRIVATE CGAME)

# Hide symbols by default on non-MSVC; Q_EXPORT exposes vmMain/dllEntry only.
if (NOT MSVC)
	set_target_properties(${PROJECT_NAME} PROPERTIES
		C_VISIBILITY_PRESET hidden
		VISIBILITY_INLINES_HIDDEN YES
	)
	target_compile_options(${PROJECT_NAME} PRIVATE -fvisibility=hidden)
endif()
add_qvm(TARGET ${PROJECT_NAME} SRCS ${QVM_SRCS} DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cg_local.h)
