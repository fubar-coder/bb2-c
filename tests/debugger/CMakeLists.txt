# The debugger module in the emulator (change debugger-c-port, design D8;
# tests/README.md, "The debugger"): the port's TED with the built
# defaultdbug and a program from TEST:, driven by teddrive on the A1200
# (session.cmake).  One session per script in scripts/, each with its
# twin (NAME_broken: the texts of the lines "; @twin" changed, the step
# must fail).  Label emulator.
#   flow     Stop, context, history, STP, SKP, OVR, EVL, EXC, the size, the
#            help in the title, a runtime error, the close gadget
#   trace    BRK, TRC, BRK on an endless loop, Esc
#   end      End of Program, twice in one session (the module starts again)
#   include  a Stop in an included file
#   panic, panicstop  !PANIC! of a running and of a stopped program, then
#            another program (panic2.bas; #1431)
# On Kickstart 1.3 (ks13.cmake, driven by memdrv on the a500; teddrive needs
# 2.0), each with its twin NAME_broken:
#   trace_ks13  TRC on a loop: the window grows once and stays inside the
#               screen (#1387)
set(dbg_progs flow trace end include inc panic panicstop panic2)
set(dbg_tok)
foreach(p IN LISTS dbg_progs)
	set(out ${CMAKE_CURRENT_BINARY_DIR}/${p}.bb2)
	add_custom_command(OUTPUT ${out}
		COMMAND ${TEDSRC} tok ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
			${CMAKE_CURRENT_SOURCE_DIR}/${p}.bas ${out}
		DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${p}.bas ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
			host_tools
		COMMENT "Tokenising tests/debugger/${p}.bas"
		VERBATIM)
	list(APPEND dbg_tok ${out})
endforeach()
add_custom_target(debugger_programs ALL DEPENDS ${dbg_tok})

set(DEBUGGER_TIMEOUT 300 CACHE STRING "tests/debugger: time limit of one emulator session (seconds)")
math(EXPR dbg_limit "${DEBUGGER_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
foreach(t flow trace end include panic panicstop)
	set(progs ${CMAKE_CURRENT_BINARY_DIR}/${t}.bb2)
	if(t STREQUAL "include")
		list(APPEND progs ${CMAKE_CURRENT_BINARY_DIR}/inc.bb2)
	elseif(t MATCHES "^panic")
		list(APPEND progs ${CMAKE_CURRENT_BINARY_DIR}/panic2.bb2)
	endif()
	string(REPLACE ";" "^" progs "${progs}")
	foreach(b "" _broken)
		set(arg)
		if(b)
			set(arg -DBROKEN=ON)
		endif()
		add_test(NAME debugger_${t}${b} COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN}
			-DB2DIR=${BLITZ2_DIR} -DDEFAULTDBUG=$<TARGET_FILE:defaultdbug>
			-DTEDDRIVE=$<TARGET_FILE:teddrive> -DREQTRAP=$<TARGET_FILE:reqtrap>
			-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/scripts/${t}.drv "-DPROGRAMS=${progs}"
			-DMAIN=${t}.bb2 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${t}${b} -DTIMEOUT=${DEBUGGER_TIMEOUT}
			${arg} -P ${CMAKE_CURRENT_SOURCE_DIR}/session.cmake)
		set_tests_properties(debugger_${t}${b} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
			TIMEOUT ${dbg_limit})
	endforeach()
	set_tests_properties(debugger_${t}_broken PROPERTIES PASS_REGULAR_EXPRESSION
		"teddrive: FAIL step [0-9]+ no row with this text")
endforeach()

set(DEBUGGER_KS13_TIMEOUT 500 CACHE STRING "tests/debugger: time limit of one emulator session on the a500 (seconds)")
math(EXPR dbg13_limit "${DEBUGGER_KS13_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
foreach(b "" _broken)
	set(arg)
	if(b)
		set(arg -DBROKEN=ON)
	endif()
	add_test(NAME debugger_trace_ks13${b} COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN}
		-DB2DIR=${BLITZ2_DIR} -DDEFAULTDBUG=$<TARGET_FILE:defaultdbug> -DMEMDRV=$<TARGET_FILE:memdrv>
		-DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/trace.bb2 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/trace_ks13${b}
		-DTIMEOUT=${DEBUGGER_KS13_TIMEOUT} ${arg} -P ${CMAKE_CURRENT_SOURCE_DIR}/ks13.cmake)
	set_tests_properties(debugger_trace_ks13${b} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
		TIMEOUT ${dbg13_limit})
endforeach()
set_tests_properties(debugger_trace_ks13_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"memdrv: FAIL onscreen: the window is outside its screen")
