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
set(dbg_progs flow trace end include inc)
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
foreach(t flow trace end include)
	set(progs ${CMAKE_CURRENT_BINARY_DIR}/${t}.bb2)
	if(t STREQUAL "include")
		list(APPEND progs ${CMAKE_CURRENT_BINARY_DIR}/inc.bb2)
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
