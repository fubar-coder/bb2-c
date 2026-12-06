# cmake -P check-a4-area.cmake MAP... - do the a4 areas of the programs
# whose link maps are given fit, together, into one a4 area with a reserve?
# Runs after every link of ted with the maps of blitz2 and ted (ted links
# after blitz2 and again after every link of it, programs/ted/CMakeLists.txt)
# and after every link of blitz2-ab3 with its own map
# (programs/blitz2/CMakeLists.txt); programs/blitz2/tests/a4area/ has maps
# that must fail it.
#
# Built with -fbaserel, a program's data and bss are one hunk that a4
# addresses with 16-bit offsets from ___a4_init (base + 0x7ffe): at most
# 65,534 bytes, the linker refuses more.  TED and the compiler are to become
# one program (change compiler-static-library, design D2), so the sum of
# their areas must stay below that limit, here with a reserve of 4 KB that
# catches growth before the linker does.  blitz2-ab3 is checked alone
# against the same limit (AB3 mode has no editor).  The size of an area is
# the map's ___data_size (SIZEOF(.data) + SIZEOF(.bss) of the toolchain's
# -fbaserel script); the __far objects (.bssfar, .fardata) are hunks of
# their own and not part of it.
cmake_minimum_required(VERSION 4.3)

set(a4_reach 65534)
set(a4_reserve 4096)
math(EXPR limit "${a4_reach} - ${a4_reserve}")

if(NOT DEFINED CMAKE_ARGV3)
	message(FATAL_ERROR "usage: cmake -P check-a4-area.cmake MAP...")
endif()
set(sum 0)
set(parts)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE 3 ${last})
	set(map "${CMAKE_ARGV${i}}")
	get_filename_component(name "${map}" NAME_WE)
	file(STRINGS "${map}" line REGEX "___data_size = ")
	if(NOT line MATCHES "0x([0-9a-fA-F]+)[ \t]+___data_size = ")
		message(FATAL_ERROR "a4 area: no ___data_size in ${map} (not linked with -fbaserel?)")
	endif()
	math(EXPR size "0x${CMAKE_MATCH_1}")
	math(EXPR sum "${sum} + ${size}")
	list(APPEND parts "${name} ${size}")
endforeach()
list(JOIN parts " + " parts)
if(sum GREATER limit)
	message(FATAL_ERROR "a4 area too large: ${parts} = ${sum} bytes, limit ${limit} "
		"(${a4_reach} less a reserve of ${a4_reserve}); move large buffers out "
		"of the a4 area (FAR_BSS, programs/blitz2/src/far.h)")
endif()
message(STATUS "a4 area: ${parts} = ${sum} bytes, limit ${limit}")
