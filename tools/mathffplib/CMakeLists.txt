# The port's mathffp.library (README.md): the C FFP of tools/lib/ffp built
# for the 68000 as an Amiga shared library, -Os, with libgcc's 32- and
# 64-bit routines and nothing else (no C runtime). Every host compile of the
# tests hands its directory to volamos (--libs-dir, tools/lib/volamos), in
# place of volamos' built-in mathffp: build/<preset>/tools/mathffplib/libs/.
add_executable(mathffplib mathffplib.c ${PROJECT_SOURCE_DIR}/tools/lib/ffp/ffp.c)
target_include_directories(mathffplib PRIVATE ${PROJECT_SOURCE_DIR}/tools/lib/ffp)
# -fno-toplevel-reorder: the entry and the resident tag (top-level asm) stay
# at the start of the hunk
target_compile_options(mathffplib PRIVATE -Os -ffreestanding -fno-toplevel-reorder -fomit-frame-pointer -Wall)
own_warnings(mathffplib)
target_link_options(mathffplib PRIVATE -nostartfiles -nostdlib)
target_link_libraries(mathffplib PRIVATE gcc)
set_target_properties(mathffplib PROPERTIES OUTPUT_NAME mathffp SUFFIX ".library"
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/libs)
# the load file: +0 moveq #-1,d0; rts (run as a program it ends), +4 the
# resident tag's match word; else the library does not count as built
add_dependencies(mathffplib host_tools)
add_custom_command(TARGET mathffplib POST_BUILD
	COMMAND ${HUNKCHECK} start $<TARGET_FILE:mathffplib> 0:70ff4e75 4:4afc
	VERBATIM)
