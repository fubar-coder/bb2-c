# TED with the Workbench in a given mode (#1418), through cmake/with-workdir.cmake:
#   -DAMIGA_RUN=... -DTEDAB=... -DBLITZ2_DIR=DIR -DTOOLS=PATH;...
#   -DMODE="WIDTH HEIGHT DEPTH ID" -DSCREEN=WxH -DMODEID=HEX
#   -DWORK=DIR [-DSTATUS=ON] [-DTIMEOUT=SEC]
# wbmode (tests/corpus/amiga/wbmode.c) puts the Workbench into MODE, then
# session.drv plays against the blitz2 of BLITZ2_DIR.  Checked: the script is
# OK; the size of TED's screen, first and after CloseEd (SCREEN), and its mode
# (MODEID); the typed text, the scrolled text and, with STATUS, the status
# line in TED's bitplanes (tedab looks for that line at the bottom of the
# screen: only where the screen is no larger than TED's window); no large allocation left at the end (inject track; the bitmap
# of the screen has more than 40000 bytes).
# Exit 77 (skipped) without Amiberry or its data.
cmake_minimum_required(VERSION 4.3)

foreach(v AMIGA_RUN TEDAB BLITZ2_DIR TOOLS MODE SCREEN MODEID WORK)
	if(NOT ${v})
		message(FATAL_ERROR "ted-workbench run: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 120)
endif()

set(test ${WORK}/test)
file(MAKE_DIRECTORY ${test}/work ${test}/out ${test}/blitz2)
file(COPY ${TOOLS} ${CMAKE_CURRENT_LIST_DIR}/session.drv DESTINATION ${test})
file(COPY ${CMAKE_CURRENT_LIST_DIR}/closeed.bas DESTINATION ${test}/work)
foreach(f blitz2 ted blitz2-compiler acidlibs deflibs)
	file(COPY ${BLITZ2_DIR}/${f} DESTINATION ${test}/blitz2)
endforeach()
file(WRITE ${WORK}/run.script "FailAt 1000
Stack 20000
Assign blitz2: TEST:blitz2
CD TEST:work
TEST:wbmode >TEST:out/stdout ${MODE} TEST:reqtrap TEST:teddrive TEST:session.drv TEST:out/ TEST:inject track blitz2:blitz2 TEST:work/closeed.bas
Echo >>TEST:out/stdout \"rc=$RC\"
")
# the card of the modes wbmode adds (it changes nothing for the others)
execute_process(COMMAND ${AMIGA_RUN} --timeout ${TIMEOUT} --set gfxcard_size=16
	--set gfxcard_type=ZorroIII --dir ${WORK} ${WORK}/run.script RESULT_VARIABLE rc)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
foreach(f stdout result log)
	set(${f} "")
	if(EXISTS ${test}/out/${f})
		file(READ ${test}/out/${f} ${f})
	endif()
endforeach()
set(bad "")
if(rc)
	list(APPEND bad "the emulator run failed")
endif()
if(NOT stdout MATCHES "(^|\n)rc=0\n")
	list(APPEND bad "wbmode or teddrive failed")
endif()
if(NOT stdout MATCHES "(^|\n)inject: rc=0\n")
	list(APPEND bad "blitz2 did not end with 0")
endif()
if(NOT result MATCHES "^OK")
	string(STRIP "${result}" r)
	list(APPEND bad "session.drv: ${r}")
endif()

# TED's screens: "screen $ADDR "TITLE" WxH depth 2" in teddrive's log
string(REGEX MATCHALL "screen [^\n]* [0-9]+x[0-9]+ depth 2" screens "${log}")
list(LENGTH screens n)
if(NOT n EQUAL 2)
	list(APPEND bad "${n} screens instead of 2 (the start, after CloseEd)")
endif()
foreach(s IN LISTS screens)
	if(NOT s MATCHES " ${SCREEN} depth 2$")
		list(APPEND bad "expected a screen of ${SCREEN}: ${s}")
	endif()
endforeach()

# the dumps of the bitplanes as text
function(check_dump name)
	set(out "")
	if(EXISTS ${test}/out/${name}.scr)
		execute_process(COMMAND ${TEDAB} text ${test}/out/${name}.scr OUTPUT_VARIABLE out)
	endif()
	set(show OFF)
	foreach(want IN LISTS ARGN)
		string(FIND "${out}" "${want}" at)
		if(at LESS 0)
			list(APPEND bad "dump ${name}: no \"${want}\"")
			set(show ON)
		endif()
	endforeach()
	if(show)
		message("${out}")
	endif()
	set(bad "${bad}" PARENT_SCOPE)
endfunction()
set(line_typed "")
set(line_scrolled "")
if(STATUS)
	set(line_typed "status |Line:2 ")
	set(line_scrolled "status |Line:74 ")
endif()
check_dump(typed " mode $${MODEID} " "  0 |typed.w=7 " "  1 |CloseEd " ${line_typed})
check_dump(scrolled "|scrolled=60 " ${line_scrolled})
check_dump(reopened " mode $${MODEID} " "|scrolled=60 " ${line_scrolled})

if(NOT stdout MATCHES "inject: track: [0-9]+ allocations left, ([0-9]+) bytes")
	list(APPEND bad "no count of the allocations")
elseif(CMAKE_MATCH_1 GREATER 1000)
	list(APPEND bad "${CMAKE_MATCH_1} bytes left allocated")
endif()

if(bad)
	message("${stdout}")
	list(JOIN bad "\n  " bad)
	message(FATAL_ERROR "ted-workbench run (${WORK}):\n  ${bad}")
endif()
