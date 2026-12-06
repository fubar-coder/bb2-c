# launchdrive: starts blitz2 as the CLI or the Workbench does and plays a script
# against the editor's windows on Kickstart 1.3 and later (launchdrive.c; the
# launcher tests, tests/README.md "The launcher tests").  Linked with libnix13 like
# reqtrap (tests/corpus/amiga/CMakeLists.txt): libnix20 does not start on
# Kickstart 1.x
add_executable(launchdrive launchdrive.c)
target_compile_options(launchdrive PRIVATE -Wall -Wno-pointer-sign)
own_warnings(launchdrive)
set_target_properties(launchdrive PROPERTIES SUFFIX "")
target_link_libraries(launchdrive PRIVATE nix13 gcc)
target_link_options(launchdrive PRIVATE -Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/launchdrive.map)
add_custom_command(TARGET launchdrive POST_BUILD
	COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
		${CMAKE_CURRENT_BINARY_DIR}/launchdrive.map launchdrive
	VERBATIM)
