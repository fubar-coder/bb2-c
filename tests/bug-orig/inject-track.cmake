# ctest inject_track*: inject's track with blocks that another task frees
# (tests/bug-orig/amiga/inject.c).  memfreeother allocates blocks that a
# helper process frees: they leave the record (nothing is left, or only the
# block the helper did not free), and an allocation at the address of a freed
# block is no stale entry (no "FreeMem of N bytes for an allocation of M
# bytes").  Under pad and guard the other task's FreeMem frees the bytes
# behind as well (nothing reported).
#   cmake -DAMIGA_RUN=... -DRESULTS=... -DINJECT=... -DMEMFREEOTHER=...
#         -DEXPECT=FILE -DWORK=DIR [-DTIMEOUT=SEC] -P inject-track.cmake
# The output (TEST:out.txt) is compared with EXPECT by results match.
# Exit status 0 if it matches; 77 (skipped) without the emulator.
cmake_minimum_required(VERSION 4.3)

foreach(v AMIGA_RUN RESULTS INJECT MEMFREEOTHER EXPECT WORK)
	if(NOT ${v})
		message(FATAL_ERROR "inject-track.cmake: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 120)
endif()

set(test ${WORK}/test)
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${test})
file(COPY_FILE ${INJECT} ${test}/inject)
file(COPY_FILE ${MEMFREEOTHER} ${test}/memfreeother)

set(script "FailAt 21\n")
foreach(m free keep)
	string(APPEND script "Echo \"[track ${m}]\" >>TEST:out.txt\n"
		"TEST:inject track TEST:memfreeother ${m} >>TEST:out.txt\n"
		"Echo \"rc=$RC\" >>TEST:out.txt\n")
endforeach()
string(APPEND script "Echo \"[pad free]\" >>TEST:out.txt\n"
	"TEST:inject pad TEST:memfreeother free >>TEST:out.txt\n"
	"Echo \"rc=$RC\" >>TEST:out.txt\n"
	"Echo \"[guard keep]\" >>TEST:out.txt\n"
	"TEST:inject guard TEST:memfreeother keep >>TEST:out.txt\n"
	"Echo \"rc=$RC\" >>TEST:out.txt\n")
file(WRITE ${WORK}/run.script "${script}")
execute_process(COMMAND ${AMIGA_RUN} --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
if(rc)
	message(STATUS "inject-track.cmake: the emulator session did not end (${WORK})")
endif()
if(NOT EXISTS ${test}/out.txt)
	message(FATAL_ERROR "inject-track.cmake: no output (${WORK})")
endif()

execute_process(COMMAND ${RESULTS} match ${EXPECT} ${test}/out.txt
	RESULT_VARIABLE r ERROR_VARIABLE msg)
string(STRIP "${msg}" msg)
if(r)
	message(FATAL_ERROR "inject-track.cmake: FAIL: ${msg}")
endif()
message(STATUS "ok   inject padsize (outputs in ${test}/out.txt)")
