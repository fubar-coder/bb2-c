# ks13.cmake - a test of the debugger module on Kickstart 1.3 (tests/README.md
# "The debugger"): the port's TED (Blitz2:blitz2) with the built
# defaultdbug runs a program from TEST:, driven by memdrv (tests/memory) on
# the a500 machine, since teddrive needs Kickstart 2.0.  CASE:
#
# trace (PROGRAM trace.bb2): COMPILE AND RUN, TRC on the running loop: the
# window grows once from the gadget row to three source lines and the
# message line and stays inside the screen while the program is traced
# (#1387: Kickstart 1.3 carries out SizeWindow later, and the module asked
# for the missing height again at every traced line, so that the window
# grew far past the bottom of the screen); Esc (the close gadget) ends the
# program, QUIT.
#
# polite (PROGRAM politerun.bb2): COMPILE AND RUN, !PANIC! of the running
# program, which ends politely (#1437): a script can delete the file it
# had open and writes RAM:polite.ok then, QUIT.
#
#   cmake -DAMIGA_RUN=... -DB2DIR=DIR(blitz2, ted, acidlibs, deflibs)
#         -DDEFAULTDBUG=FILE -DMEMDRV=FILE -DPROGRAM=FILE.bb2 -DWORK=DIR
#         [-DCASE=trace|polite] [-DBROKEN=ON] [-DTIMEOUT=SEC] -P ks13.cmake
# BROKEN=ON: the twin; trace: the lowest bottom edge allowed is 30 (the
# window's bottom is below it), so memdrv's step onscreen must fail;
# polite: memdrv waits for a file the script does not write, so its step
# file must fail.
# Exit 77 (skipped) when the emulator cannot start.
foreach(v AMIGA_RUN B2DIR DEFAULTDBUG MEMDRV PROGRAM WORK)
	if(NOT ${v})
		message(FATAL_ERROR "debugger: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 500)
endif()
if(NOT CASE)
	set(CASE trace)
endif()
get_filename_component(main ${PROGRAM} NAME)

file(REMOVE_RECURSE ${WORK})
set(test ${WORK}/test)
file(MAKE_DIRECTORY ${test}/b2)
foreach(f blitz2 ted acidlibs deflibs)
	file(COPY_FILE ${B2DIR}/${f} ${test}/b2/${f})
endforeach()
file(COPY_FILE ${DEFAULTDBUG} ${test}/b2/defaultdbug)
file(COPY_FILE ${MEMDRV} ${test}/memdrv)
file(COPY_FILE ${PROGRAM} ${test}/${main})

if(CASE STREQUAL "trace")
	set(limit 0)
	if(BROKEN)
		set(limit 30)
	endif()
	# the steps of memdrv (tests/memory/memdrv.c): the version requester, the
	# idle editor, COMPILE AND RUN, the window (open from the program's start
	# as the gadget row), TRC (gadget 5), ten seconds of tracing inside the
	# screen, the traced line in the window's text, again inside the screen,
	# the close gadget, the idle editor, QUIT
	string(CONCAT steps
		"run \"Run >NIL: Blitz2:blitz2 TEST:${main}\" req main"
		" menu 4 0 window \"Blitz Debugger\" 200"
		" gadget \"Blitz Debugger\" 5"
		" onscreen \"Blitz Debugger\" 10 ${limit}"
		" dbgtext \"Blitz Debugger\" i=i+1"
		" onscreen \"Blitz Debugger\" 2 ${limit}"
		" wclose \"Blitz Debugger\" main menu 0 9 delay 150")
else()
	set(ok RAM:polite.ok)
	if(BROKEN)
		set(ok RAM:polite.no)
	endif()
	# the version requester, the idle editor, COMPILE AND RUN, the program's
	# window, !PANIC! (the untitled window EXECUTING), the idle editor; the
	# script deletes the program's file (not while it is open: "object in
	# use", the return code 5 or more), QUIT
	file(WRITE ${test}/check "Delete RAM:polite.tmp\nIf WARN\nQuit 20\nEndIf\n"
		"Echo >RAM:polite.ok ok\n")
	string(CONCAT steps
		"run \"Run >NIL: Blitz2:blitz2 TEST:${main}\" req main"
		" menu 4 0 press \"\" \"INCREASE 150% - RECOMPILE\" window READY 200 delay 50"
		" press \"\" !PANIC! main"
		" run \"Execute TEST:check\" file ${ok} 10"
		" menu 0 9 delay 150")
endif()
# the steps from a file: AmigaDOS 1.3 takes command lines of at most 255 characters
file(WRITE ${test}/steps "${steps}\n")
file(WRITE ${WORK}/run.script "FailAt 21\nStack 8000\nAssign Blitz2: TEST:b2\nCd TEST:\n"
	"TEST:memdrv TEST:drv.log @TEST:steps\n")
execute_process(COMMAND ${AMIGA_RUN} --machine a500 --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
if(rc EQUAL 77)
	message("debugger: the emulator cannot start (skipped):\n${out}")
	cmake_language(EXIT 77)
endif()
set(log "")
if(EXISTS ${test}/drv.log)
	file(READ ${test}/drv.log log)
endif()
string(REGEX MATCHALL "onscreen [^\n]*" boxes "${log}")
foreach(b IN LISTS boxes)
	message("debugger: ${b}")
endforeach()
string(REGEX MATCH "FAIL [^\n]*" fl "${log}")
if(fl)
	message(FATAL_ERROR "debugger: memdrv: ${fl} (log: ${test}/drv.log)")
endif()
if(NOT log MATCHES "\ndone\n")
	message(FATAL_ERROR "debugger: memdrv did not end (amiga_run exit ${rc}; log: ${test}/drv.log)\n${out}")
endif()
message("debugger: memdrv: done")
