# ctest inject_padsize*: inject's options pad=SIZE and guard=SIZE
# (tests/bug-orig/amiga/inject.c) in Amiberry.  memwrite (a C program that
# writes one byte behind a fresh block of 12 bytes, public or chip memory)
# runs without inject writing nothing, under inject guard=65536 writing
# nothing, right behind the block, at the last of the 65536 bytes (public
# and chip memory; each reported), under pad=65536 at the last byte (the
# pad report), under guard=128 and plain guard (64 bytes) at their last
# byte, and with sizes that are refused (empty, 0, not decimal, too large).
#   cmake -DAMIGA_RUN=... -DRESULTS=... -DINJECT=... -DMEMWRITE=...
#         -DEXPECT=FILE -DWORK=DIR [-DTIMEOUT=SEC] -P inject-padsize.cmake
# The output (TEST:out.txt) is compared with EXPECT by results match.
# Exit status 0 if it matches; 77 (skipped) without the emulator.
cmake_minimum_required(VERSION 4.3)

foreach(v AMIGA_RUN RESULTS INJECT MEMWRITE EXPECT WORK)
	if(NOT ${v})
		message(FATAL_ERROR "inject-padsize.cmake: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 120)
endif()

set(test ${WORK}/test)
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${test})
file(COPY_FILE ${INJECT} ${test}/inject)
file(COPY_FILE ${MEMWRITE} ${test}/memwrite)

set(script "FailAt 21\nEcho \"[plain]\" >TEST:out.txt\nTEST:memwrite none >>TEST:out.txt\n")
foreach(c "guard=65536|none" "guard=65536|0" "guard=65536|65535" "guard=65536|chip 65535"
		"pad=65536|chip 65535" "guard=128|127" "guard|63" "guard=1048576|chip none"
		"guard=|none" "guard=0|none" "pad=x|none" "guard=64k|none" "guard=1048577|none"
		"pad=12345678|none" "pad=-1|none")
	string(REPLACE "|" ";" c "${c}")
	list(GET c 0 o)
	list(GET c 1 a)
	string(APPEND script "Echo \"[${o} ${a}]\" >>TEST:out.txt\n"
		"TEST:inject ${o} TEST:memwrite ${a} >>TEST:out.txt\n"
		"Echo \"rc=$RC\" >>TEST:out.txt\n")
endforeach()
file(WRITE ${WORK}/run.script "${script}")
execute_process(COMMAND ${AMIGA_RUN} --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
if(rc)
	message(STATUS "inject-padsize.cmake: the emulator session did not end (${WORK})")
endif()
if(NOT EXISTS ${test}/out.txt)
	message(FATAL_ERROR "inject-padsize.cmake: no output (${WORK})")
endif()

execute_process(COMMAND ${RESULTS} match ${EXPECT} ${test}/out.txt
	RESULT_VARIABLE r ERROR_VARIABLE msg)
string(STRIP "${msg}" msg)
if(r)
	message(FATAL_ERROR "inject-padsize.cmake: FAIL: ${msg}")
endif()
message(STATUS "ok   inject padsize (outputs in ${test}/out.txt)")
