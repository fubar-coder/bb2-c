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
#   nested   nested Gosubs and a procedure with a Gosub: STP, OVR, EVL of a
#            local, EXC inside a Gosub of the procedure (call frames, #1439)
#   linerr   a runtime error in code that a line of EXC calls (#1445)
#   linefor  the same in For loops, the program stopped in a loop (#1440)
#   loops    STP, OVR and SKP on For and Next, a For run again after its
#            error (#1440)
#   select   a Select stopped at its first Case, with EVL and EXC there; d0 and
#            d1 over a stop (#1441)
#   selskip  SKP over the first statement behind a Select, a string's Case and a
#            Select: the stack pointer stays right (#1441)
#   defer    errors with open Defers, also in a deferred statement, the end of the
#            source, Ctrl-C and the close gadget (#1477)
#   panic    !PANIC! of a running program, then another program (panic2.bas; #1431)
# On Kickstart 1.3 (ks13.cmake, driven by memdrv on the a500; teddrive needs
# 2.0), each with its twin NAME_broken:
#   trace_ks13  TRC on a loop: the window grows once and stays inside the
#               screen (#1387)
set(dbg_progs flow nested linerr linefor loops select selskip trace end defer include inc panic panic2 politerun panicwait cdstop)
# the programs with a word of the port: the token list of this build
set(dbg_tokens_defer ${BASIC_TEST_TOKENS} basic_test_tokens)
set(dbg_tok)
foreach(p IN LISTS dbg_progs)
	set(out ${CMAKE_CURRENT_BINARY_DIR}/${p}.bb2)
	set(tokens ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt)
	if(DEFINED dbg_tokens_${p})
		set(tokens ${dbg_tokens_${p}})
	endif()
	list(GET tokens 0 list)
	add_custom_command(OUTPUT ${out}
		COMMAND ${TEDSRC} tok ${list} ${CMAKE_CURRENT_SOURCE_DIR}/${p}.bas ${out}
		DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${p}.bas ${tokens} host_tools
		COMMENT "Tokenising tests/debugger/${p}.bas"
		VERBATIM)
	list(APPEND dbg_tok ${out})
endforeach()
# panicwait.bas as panicnodbg.bb2 with an options file that turns runtime
# error checking and the debugger off
set(out ${CMAKE_CURRENT_BINARY_DIR}/panicnodbg.bb2)
add_custom_command(OUTPUT ${out} ${out}.xtra
	COMMAND ${TEDSRC} tok ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${CMAKE_CURRENT_SOURCE_DIR}/panicwait.bas ${out}
	COMMAND ${MKTESTDATA} ${PROJECT_SOURCE_DIR}/tests/blitz2/compiler-cli/ok.xtra.spec ${out}.xtra
	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/panicwait.bas ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${PROJECT_SOURCE_DIR}/tests/blitz2/compiler-cli/ok.xtra.spec host_tools
	COMMENT "Tokenising tests/debugger/panicwait.bas as panicnodbg.bb2"
	VERBATIM)
list(APPEND dbg_tok ${out})
add_custom_target(debugger_programs ALL DEPENDS ${dbg_tok})

set(DEBUGGER_TIMEOUT 300 CACHE STRING "tests/debugger: time limit of one emulator session (seconds)")
math(EXPR dbg_limit "${DEBUGGER_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
# the program a session starts with (default: NAME.bb2), the others it loads
set(dbg_main_politestop politerun)
set(dbg_main_politecd politerun)
set(dbg_main_panictwice panicwait)
set(dbg_more_include inc)
set(dbg_more_panic panic2)
set(dbg_more_politerun panic2)
set(dbg_more_politestop panic2)
set(dbg_more_panicwait panic2)
set(dbg_more_panictwice panic2)
set(dbg_more_panicnodbg panicnodbg.bb2.xtra)
set(dbg_more_politecd cdstop)
# the twin's failure (default: the dbgtext of a line "; @twin")
set(dbg_twin_panicnodbg "teddrive: FAIL step [0-9]+ no window with this title")
set(dbg_twin_politecd "teddrive: FAIL step [0-9]+ no window with this title")
# with the CD's debug module (label originals; skipped without the CD)
set(dbg_dbug_politecd ${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2/DEFAULTDBUG)
foreach(t flow nested linerr linefor loops select selskip trace end defer include panic politerun politestop panicwait panictwice
		panicnodbg politecd)
	set(main ${t})
	if(DEFINED dbg_main_${t})
		set(main ${dbg_main_${t}})
	endif()
	set(progs ${CMAKE_CURRENT_BINARY_DIR}/${main}.bb2)
	foreach(m IN LISTS dbg_more_${t})
		if(NOT m MATCHES "\\.")
			set(m ${m}.bb2)
		endif()
		list(APPEND progs ${CMAKE_CURRENT_BINARY_DIR}/${m})
	endforeach()
	string(REPLACE ";" "^" progs "${progs}")
	set(dbug $<TARGET_FILE:defaultdbug>)
	set(label emulator)
	if(DEFINED dbg_dbug_${t})
		set(dbug ${dbg_dbug_${t}})
		set(label originals)
	endif()
	foreach(b "" _broken)
		set(arg)
		if(b)
			set(arg -DBROKEN=ON)
		endif()
		add_test(NAME debugger_${t}${b} COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN}
			-DB2DIR=${BLITZ2_DIR} -DDEFAULTDBUG=${dbug}
			-DTEDDRIVE=$<TARGET_FILE:teddrive> -DREQTRAP=$<TARGET_FILE:reqtrap>
			-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/scripts/${t}.drv "-DPROGRAMS=${progs}"
			-DMAIN=${main}.bb2 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${t}${b} -DTIMEOUT=${DEBUGGER_TIMEOUT}
			${arg} -P ${CMAKE_CURRENT_SOURCE_DIR}/session.cmake)
		set_tests_properties(debugger_${t}${b} PROPERTIES LABELS ${label} SKIP_RETURN_CODE 77
			TIMEOUT ${dbg_limit})
	endforeach()
	set(twin "teddrive: FAIL step [0-9]+ no row with this text")
	if(DEFINED dbg_twin_${t})
		set(twin "${dbg_twin_${t}}")
	endif()
	set_tests_properties(debugger_${t}_broken PROPERTIES PASS_REGULAR_EXPRESSION "${twin}")
endforeach()

set(DEBUGGER_KS13_TIMEOUT 500 CACHE STRING "tests/debugger: time limit of one emulator session on the a500 (seconds)")
math(EXPR dbg13_limit "${DEBUGGER_KS13_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
set(dbg13_prog_trace trace)
set(dbg13_prog_polite politerun)
set(dbg13_twin_trace "memdrv: FAIL onscreen: the window is outside its screen")
set(dbg13_twin_polite "memdrv: FAIL file: no such file")
foreach(c trace polite)
	foreach(b "" _broken)
		set(arg)
		if(b)
			set(arg -DBROKEN=ON)
		endif()
		add_test(NAME debugger_${c}_ks13${b} COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN}
			-DB2DIR=${BLITZ2_DIR} -DDEFAULTDBUG=$<TARGET_FILE:defaultdbug> -DMEMDRV=$<TARGET_FILE:memdrv>
			-DPROGRAM=${CMAKE_CURRENT_BINARY_DIR}/${dbg13_prog_${c}}.bb2 -DCASE=${c}
			-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${c}_ks13${b}
			-DTIMEOUT=${DEBUGGER_KS13_TIMEOUT} ${arg} -P ${CMAKE_CURRENT_SOURCE_DIR}/ks13.cmake)
		set_tests_properties(debugger_${c}_ks13${b} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
			TIMEOUT ${dbg13_limit})
	endforeach()
	set_tests_properties(debugger_${c}_ks13_broken PROPERTIES PASS_REGULAR_EXPRESSION
		"${dbg13_twin_${c}}")
endforeach()
