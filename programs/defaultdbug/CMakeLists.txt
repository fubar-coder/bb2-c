# defaultdbug - the debugger module blitz2:defaultdbug (change
# debugger-c-port; docs/defaultdbug/README.md): loaded by the editor,
# started by dhandlerlib at hunk offset 0.  No C runtime (the frame options
# of the edstub programs: -nostdlib -nostartfiles -ffreestanding), libgcc
# for the multiply and divide helpers only, no -fbaserel (the handlers run
# in the program's task with its a4/a5).  src/core is OS-free (its host
# tests: tests/host, built by host/CMakeLists.txt).
#
# Checked after every link (a failed check: the program is not built):
#   hunkcheck start 0:4efa   the first word is the entry's jmp (pc-relative)
#   checklink-ks13           no libnix20 member, no library base Kickstart
#                            1.3 lacks (cmake/checklink-ks13.cmake)
# The checks with broken input: defaultdbug_start_broken (another start
# word), defaultdbug_checklink_broken (a map with libnix20 members).
add_executable(defaultdbug src/main.c src/core/dbgcore.c)
target_include_directories(defaultdbug PRIVATE src src/core)
# -fno-toplevel-reorder: the functions and the top-level assembler in the
# order of the source, so _start (main.c's first code) stays at offset 0
target_compile_options(defaultdbug PRIVATE ${EDSTUB_COMPILE_OPTIONS} -fno-toplevel-reorder)
target_link_options(defaultdbug PRIVATE ${EDSTUB_LINK_OPTIONS}
	-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/defaultdbug.map)
target_link_libraries(defaultdbug PRIVATE gcc)
set_target_properties(defaultdbug PROPERTIES SUFFIX "")
add_dependencies(defaultdbug host_tools)
add_custom_command(TARGET defaultdbug POST_BUILD
	COMMAND ${HUNKCHECK} start $<TARGET_FILE:defaultdbug> 0:4efa
	COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
		${CMAKE_CURRENT_BINARY_DIR}/defaultdbug.map defaultdbug
	VERBATIM)
add_test(NAME defaultdbug_start_broken COMMAND ${HUNKCHECK} start $<TARGET_FILE:defaultdbug> 0:7014)
set_tests_properties(defaultdbug_start_broken PROPERTIES WILL_FAIL TRUE)
add_test(NAME defaultdbug_checklink_broken COMMAND ${CMAKE_COMMAND}
	-P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
	${PROJECT_SOURCE_DIR}/programs/blitz2/tests/checklink/libnix20.map defaultdbug)
set_tests_properties(defaultdbug_checklink_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"not allowed in defaultdbug: libnix20\\.a")
# a file that is no ld map (no archive section, no memory map) must fail
# the check too
add_test(NAME defaultdbug_checklink_nomap_broken COMMAND ${CMAKE_COMMAND}
	-P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
	${CMAKE_CURRENT_SOURCE_DIR}/src/dbgmodel.h defaultdbug)
set_tests_properties(defaultdbug_checklink_nomap_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"no \"Archive member included\" section in the map")
