# cmake -DVASM=... -DHUNKCHECK=... -DSRC=FILE.s -DOUT=FILE -DKICK1HUNKS=ON|OFF -P check-kick1hunks.cmake
# Assembles SRC like the reference builds of the compiler and of TED
# (programs/blitz2/CMakeLists.txt, programs/ted/CMakeLists.txt), with
# -kick1hunks if KICK1HUNKS is ON, and runs "hunkcheck kick1" on the result.
# Fails if the check fails: the tests of programs/ted/CMakeLists.txt run it
# with -kick1hunks (must pass) and without (must fail: the check's test
# with broken input).
cmake_minimum_required(VERSION 4.3)

foreach(v VASM HUNKCHECK SRC OUT KICK1HUNKS)
	if(NOT DEFINED ${v})
		message(FATAL_ERROR "usage: cmake -DVASM=... -DHUNKCHECK=... -DSRC=... -DOUT=... "
			"-DKICK1HUNKS=ON|OFF -P check-kick1hunks.cmake (${v} missing)")
	endif()
endforeach()
set(opts -quiet -devpac -nocase -m68000 -Fhunkexe)
if(KICK1HUNKS)
	list(APPEND opts -kick1hunks)
endif()
execute_process(COMMAND ${VASM} ${opts} -o ${OUT} ${SRC} RESULT_VARIABLE rc)
if(rc)
	message(FATAL_ERROR "kick1hunks: vasm failed on ${SRC} (${rc})")
endif()
execute_process(COMMAND ${HUNKCHECK} kick1 ${OUT} RESULT_VARIABLE rc)
if(rc)
	message(FATAL_ERROR "kick1hunks: ${OUT} has a hunk type Kickstart 1.x does not know")
endif()
message(STATUS "kick1hunks: ${OUT} has only hunk types Kickstart 1.x knows")
