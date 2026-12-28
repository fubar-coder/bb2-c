# cmake -P check-core-ui.cmake NM FILE - does the compiler library
# FILE (or an object file) have no user interface?  Runs in the build step
# of the library (blitz2_core_library, programs/blitz2/CMakeLists.txt;
# change compiler-ui-to-ted, design D9; spec compiler/host-interface); its
# tests run it on an object with such references.
#
# It lists the undefined symbols and fails on
#   - IntuitionBase or GfxBase: the base of every call of intuition.library
#     or graphics.library (the calls are inline, the base is what a source
#     refers to),
#   - ed_NAME: a service of an editor; what the compiler calls in its host
#     is named host_NAME (b2host.h).
# The members are compiled for link-time optimisation: their symbols are in
# the LTO data only, so NM has to be the toolchain's gcc-nm, which reads
# them with the linker plugin.  A listing without them is refused (plain nm
# says "plugin needed", or there is no symbol at all), so that the check
# cannot pass because it saw nothing.
cmake_minimum_required(VERSION 4.3)

if(NOT DEFINED CMAKE_ARGV4)
	message(FATAL_ERROR "usage: cmake -P check-core-ui.cmake NM FILE")
endif()
set(nm "${CMAKE_ARGV3}")
set(file "${CMAKE_ARGV4}")
get_filename_component(name "${file}" NAME)

execute_process(COMMAND ${nm} -A -u ${file}
	RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0 OR err MATCHES "plugin needed")
	message("core ui: cannot list the symbols of ${name}: ${err}")
	message(FATAL_ERROR "core ui: failed")
endif()

# a line per symbol: PATH:MEMBER:   U _NAME (an object file: PATH:   U _NAME)
string(REGEX MATCHALL "[^:\n]+:[ \t]+U [^\n]+" refs "${out}")
list(LENGTH refs count)
if(count EQUAL 0)
	message("core ui: no undefined symbol in ${name}, the listing is not complete")
	message(FATAL_ERROR "core ui: failed")
endif()
set(bad)
foreach(ref IN LISTS refs)
	if(ref MATCHES "^(.*/)?([^:/]+):[ \t]+U _(IntuitionBase|GfxBase|ed_[A-Za-z0-9_]+)$")
		list(APPEND bad "${CMAKE_MATCH_3} in ${CMAKE_MATCH_2}")
	endif()
endforeach()
if(bad)
	list(REMOVE_DUPLICATES bad)
	list(SORT bad)
	foreach(b IN LISTS bad)
		message("core ui: the compiler library refers to ${b}")
	endforeach()
	message(FATAL_ERROR "core ui: failed, ${name} has a user interface (b2host.h)")
endif()
message("core ui: ${name}: ${count} references, none to Intuition, graphics or an editor")
