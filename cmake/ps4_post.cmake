if(NOT PS4)
  return()
endif()
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
target_link_libraries(${PROJECT_NAME} -lc -lSceLibcInternal -lxnet -lSceNet -lkernel -lSceSysmodule -lScePigletv2VSH -lc++ zlib "${OO_PS4_TOOLCHAIN}/lib/crt1.o")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND bash "${CODE_DIR}/ps4/package-pkg.sh" "${CMAKE_BINARY_DIR}" "${OO_PS4_TOOLCHAIN}" "$<TARGET_FILE:${PROJECT_NAME}>"
  COMMENT "Creating PS4 eboot.bin & CUSA99517.pkg"
)
