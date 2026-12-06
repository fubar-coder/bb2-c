# cmake -P checkcore.cmake FILE... - are the compiler's sources free of a
# build switch for the AB3 mode, except for the one place that has it?
# Runs after every link of the programs on the compiler (blitz2_program,
# POST_BUILD, CMakeLists.txt; they relink after a change of any file of
# src/) over every file of src/; tests/checkcore/ has the files that must
# fail it.
#
# The chunk files are compiled once for every program; where AB3 mode
# differs they call an extension point (src/ext.h), implemented by
# ext_bb2.c (its bodies in ext_bb2.h) for blitz2-compiler and ted and by
# the AB3 modules ab3*.c for blitz2-ab3 (with the option BLITZ2_AB3)
# (docs/ab3/variant.md, "Structure").  The define BLITZ2_AB3 is allowed in
# src/ext.h only, which chooses the form of the AB3-specific points with
# it (static inline from ext_bb2.h, or out of line); every other file of
# src/ must be without it.
cmake_minimum_required(VERSION 4.3)

math(EXPR last "${CMAKE_ARGC} - 1")
if(last LESS 3)
	message(FATAL_ERROR "usage: cmake -P checkcore.cmake FILE...")
endif()
set(allowed "${CMAKE_CURRENT_LIST_DIR}/src/ext.h")
set(bad "")
foreach(i RANGE 3 ${last})
	set(f "${CMAKE_ARGV${i}}")
	if(f STREQUAL allowed)
		continue()
	endif()
	file(STRINGS "${f}" hits REGEX "BLITZ2_AB3")
	if(hits)
		list(APPEND bad "${f}")
	endif()
endforeach()
if(bad)
	list(JOIN bad "\n  " bad)
	message(FATAL_ERROR "BLITZ2_AB3 not allowed in the compiler's sources "
		"except src/ext.h (AB3 mode is an extension, src/ext.h):\n  ${bad}")
endif()
