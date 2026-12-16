# edstub - a headless editor for the compiler (edstub.h): the services of
# programs/blitz2/src/b2host.h without a screen (services.c) and two
# bindings of them.
#
# The comdata binding (start.c, comdata.c): the load file that blitz2
# loads as blitz2:ted.  An object library: start.c is its first object and
# must stay the first of the program's link (blitz2 calls hunk offset 4),
# so a program lists $<TARGET_OBJECTS:edstub> before its own sources (not
# target_link_libraries: that would add the objects a second time, behind
# the program's) and compiles and links with EDSTUB_COMPILE_OPTIONS /
# EDSTUB_LINK_OPTIONS.  No C runtime: -nostdlib, no libgcc.
#
# The direct binding (direct.c): EDSTUB_DIRECT_SOURCES, compiled by a
# program of the compiler library with its own options (blitz2_program,
# programs/blitz2/CMakeLists.txt).  EDSTUB_RUN_SOURCES (run.c) besides: the
# run of the compiled program, for a program that links progrun (tedstub-c).
set(EDSTUB_DIR ${CMAKE_CURRENT_SOURCE_DIR} PARENT_SCOPE)
set(EDSTUB_DIRECT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/services.c
	${CMAKE_CURRENT_SOURCE_DIR}/direct.c PARENT_SCOPE)
set(EDSTUB_RUN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/run.c PARENT_SCOPE)
set(EDSTUB_COMPILE_OPTIONS -fomit-frame-pointer -fno-builtin -ffreestanding
	-Wall -Wno-pointer-sign ${OWN_WARNINGS})
set(EDSTUB_COMPILE_OPTIONS ${EDSTUB_COMPILE_OPTIONS} PARENT_SCOPE)
set(EDSTUB_LINK_OPTIONS -nostdlib -nostartfiles PARENT_SCOPE)
# b2host.h, the services' interface, is the compiler's
set(EDSTUB_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/programs/blitz2/src)
set(EDSTUB_INCLUDE_DIRS ${EDSTUB_INCLUDE_DIRS} PARENT_SCOPE)
add_library(edstub OBJECT start.c comdata.c services.c)
target_include_directories(edstub PRIVATE ${EDSTUB_INCLUDE_DIRS})
target_compile_options(edstub PRIVATE ${EDSTUB_COMPILE_OPTIONS})
