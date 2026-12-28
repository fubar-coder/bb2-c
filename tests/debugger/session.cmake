# session.cmake - one test of the debugger module in the emulator (change
# debugger-c-port, design D8; tests/README.md "The debugger"): the port's
# TED (Blitz2:blitz2) with the built defaultdbug, the program loaded from
# TEST:, driven by teddrive with SCRIPT (tests/debugger/scripts/NAME.drv)
# on the A1200 machine.  The test passes when teddrive's result is OK.
# BROKEN=ON: the twin; every line of the script with "; @twin "TEXT"" gets
# TEXT for its first "..." argument, so the step must fail (with a time
# limit of 5 s for that step): the result is printed, and the test's
# PASS_REGULAR_EXPRESSION wants that failure.
#
#   cmake -DAMIGA_RUN=... -DB2DIR=DIR(blitz2, ted, acidlibs, deflibs)
#         -DDEFAULTDBUG=FILE -DTEDDRIVE=FILE -DREQTRAP=FILE -DSCRIPT=FILE
#         -DPROGRAMS=FILE^... -DMAIN=NAME.bb2 -DWORK=DIR [-DBROKEN=ON]
#         [-DTIMEOUT=SEC] -P session.cmake
# Exit 77 (skipped) when the emulator cannot start or DEFAULTDBUG is missing.
foreach(v AMIGA_RUN B2DIR DEFAULTDBUG TEDDRIVE REQTRAP SCRIPT PROGRAMS MAIN WORK)
	if(NOT ${v})
		message(FATAL_ERROR "debugger: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 300)
endif()
if(NOT EXISTS ${DEFAULTDBUG})
	# the CD's module (label originals) without the CD
	message("debugger: ${DEFAULTDBUG} is missing (skipped)")
	cmake_language(EXIT 77)
endif()

file(REMOVE_RECURSE ${WORK})
set(test ${WORK}/test)
file(MAKE_DIRECTORY ${test}/b2)
foreach(f blitz2 ted acidlibs deflibs)
	file(COPY_FILE ${B2DIR}/${f} ${test}/b2/${f})
endforeach()
file(COPY_FILE ${DEFAULTDBUG} ${test}/b2/defaultdbug)
file(COPY_FILE ${TEDDRIVE} ${test}/teddrive)
file(COPY_FILE ${REQTRAP} ${test}/reqtrap)
string(REPLACE "^" ";" PROGRAMS "${PROGRAMS}")
foreach(p IN LISTS PROGRAMS)
	get_filename_component(n ${p} NAME)
	file(COPY_FILE ${p} ${test}/${n})
endforeach()

# the script; the twin's texts
file(STRINGS ${SCRIPT} lines)
set(drv "")
set(twins 0)
foreach(l IN LISTS lines)
	if(BROKEN AND l MATCHES "; @twin \"([^\"]*)\"")
		set(t "${CMAKE_MATCH_1}")
		string(REGEX REPLACE ";.*" "" l "${l}")
		string(REGEX REPLACE "\"[^\"]*\"" "\"${t}\"" l "${l}")
		math(EXPR twins "${twins} + 1")
		# the text never comes: a short wait, then the old limit again
		string(APPEND drv "timeout 5\n${l}\ntimeout 60\n")
		continue()
	endif()
	string(APPEND drv "${l}\n")
endforeach()
if(BROKEN AND NOT twins)
	message(FATAL_ERROR "debugger: ${SCRIPT} has no line with \"; @twin\"")
endif()
file(WRITE ${test}/test.drv "${drv}")

# a CON: window first opens the Workbench screen: teddrive then takes the
# first new screen with a backdrop window for TED's (in a restored session
# the Workbench screen may not be open yet)
file(WRITE ${WORK}/job.script "Stack 20000\nAssign Blitz2: TEST:b2\nCd TEST:\n"
	"Echo >CON:0/0/200/50/w \"w\"\nWait 2\n"
	"TEST:reqtrap TEST:teddrive TEST:test.drv TEST:o. Blitz2:blitz2 TEST:${MAIN} >TEST:stdout.txt\n")
execute_process(COMMAND ${AMIGA_RUN} --machine a1200 --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/job.script
	RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
if(rc EQUAL 77)
	message("debugger: the emulator cannot start (skipped):\n${out}")
	cmake_language(EXIT 77)
endif()
set(result "(no result)")
if(EXISTS ${test}/o.result)
	file(READ ${test}/o.result result)
	string(STRIP "${result}" result)
endif()
message("debugger: teddrive: ${result} (log: ${test}/o.log)")
if(NOT result STREQUAL "OK")
	if(EXISTS ${test}/o.log)
		file(READ ${test}/o.log log)
		string(REGEX MATCH "[^\n]*FAILED[^\n]*" fl "${log}")
		message("debugger: ${fl}")
	endif()
	message(FATAL_ERROR "debugger: ${SCRIPT}: ${result}")
endif()
