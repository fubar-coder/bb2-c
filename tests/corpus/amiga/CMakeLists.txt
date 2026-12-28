# tedstub: blitz2:ted for batch compiles (edstub frame, no C runtime)
add_executable(tedstub $<TARGET_OBJECTS:edstub> tedstub.c)
target_include_directories(tedstub PRIVATE ${EDSTUB_INCLUDE_DIRS})
target_compile_options(tedstub PRIVATE ${EDSTUB_COMPILE_OPTIONS})
target_link_options(tedstub PRIVATE ${EDSTUB_LINK_OPTIONS})
set_target_properties(tedstub PROPERTIES SUFFIX "")
# hunk layout: +0 moveq #20,d0 (shell start fails), +4 movem.l (outside)
add_dependencies(tedstub host_tools)
add_custom_command(TARGET tedstub POST_BUILD
	COMMAND ${HUNKCHECK} start $<TARGET_FILE:tedstub> 0:7014 4:48e7
	VERBATIM)

# tedstub-c: the job logic of tedstub on the direct binding of the edstub
# frame (shared/edstub/direct.c), linked with the compiler library and
# incmsg_ed.c like ted (blitz2_program, programs/blitz2/CMakeLists.txt):
# the port's compiler of the test runs, started as `tedstub-c JOBLIST`.
# Next to blitz2 in build/<preset>/blitz2/: a runner takes the form of a compiler directory
# by what it holds (tests/README.md, "The prev build")
# With BLITZ2_SIZECHECK (programs/blitz2/CMakeLists.txt) on the core with
# the size check of "make smallest code", which tedstub.c reports.
if(BLITZ2_SIZECHECK)
	set(tedstub_core CORE blitz2_core_sizecheck)
else()
	set(tedstub_core "")
endif()
blitz2_program(tedstub-c ${BLITZ2_SRC_DIR}/progmain.c ${EDSTUB_DIRECT_SOURCES} ${EDSTUB_RUN_SOURCES}
	${BLITZ2_SRC_DIR}/incmsg_ed.c $<TARGET_OBJECTS:progrun> tedstub.c ${tedstub_core})
target_include_directories(tedstub-c PRIVATE ${EDSTUB_DIR} ${PROGRUN_DIR})
if(BLITZ2_SIZECHECK)
	target_compile_definitions(tedstub-c PRIVATE BLITZ2_SIZECHECK=1)
endif()

# scriptdbug: a scripted debugger module, blitz2:defaultdbug of a test
# that types direct-mode lines into a program run from the editor
# (`defaultdbug = "@SCRIPTDBUG@"`, the lines in CORPUS:dbgscript;
# scriptdbug.c, tests/README.md "The run configuration").  Loaded and
# called by dhandlerlib at hunk offset 0, no C runtime: the frame options
# of tedstub (edstub)
add_executable(scriptdbug scriptdbug.c)
target_compile_options(scriptdbug PRIVATE ${EDSTUB_COMPILE_OPTIONS})
target_link_options(scriptdbug PRIVATE ${EDSTUB_LINK_OPTIONS})
set_target_properties(scriptdbug PROPERTIES SUFFIX "")
# hunk layout: +0 jmp sd_main(pc) (the entry dhandlerlib calls)
add_dependencies(scriptdbug host_tools)
add_custom_command(TARGET scriptdbug POST_BUILD
	COMMAND ${HUNKCHECK} start $<TARGET_FILE:scriptdbug> 0:4efa
	VERBATIM)

# reqtrap COMMAND: AutoRequest/EasyRequestArgs answered at once (texts to
# stdout); reqclose: the same plus a process that answers modal requesters
# as ENV:REQCLOSE says (reqclose.h); reqclosetest: proves reqclose (run it
# through reqclose); rcput FILE: rc=N of the previous command appended (the
# session scripts on Kickstart 1.x).  reqtrap and rcput also run on
# Kickstart 1.x: linked with libnix13 (libnix20, the default, does not
# start there)
add_executable(reqtrap reqtrap.c)
add_executable(reqclose reqtrap.c)
target_compile_definitions(reqclose PRIVATE REQCLOSE)
add_executable(reqclosetest reqclosetest.c)
add_executable(rcput rcput.c)
# flushlibs: exec removes the unused libraries (flush= of a pass, tests/perf)
add_executable(flushlibs flushlibs.c)
# hangstub: never ends (the fake prev compiler of compiler_selftest_lost_*_prev)
add_executable(hangstub hangstub.c)
# patchblocktest: proves patchblock.h (the patches reqtrap and teddrive
# use), run by the tests patchblock and patchblock_broken
add_executable(patchblocktest patchblocktest.c)
# patchflagstest: a PB_THRU patch keeps the condition codes of its stub
add_executable(patchflagstest patchflagstest.c)
# reqtraptest: proves the handlers of reqtrap (no DOS call in the context of
# the task that raises the requester, ctxwrite.h); reqtrapdirect: reqtrap with
# the old handlers (the caller writes), the broken input of the test
add_executable(reqtraptest reqtraptest.c)
add_executable(reqtrapdirect reqtrap.c)
target_compile_definitions(reqtrapdirect PRIVATE CW_DIRECT)
# wbmode WIDTH HEIGHT DEPTH ID COMMAND: the Workbench in another mode, also one
# of the graphics card, then COMMAND (the tests ted_workbench_* of
# tests/bug-port, environlib-workbench-rtg of tests/bug-orig/libs)
add_executable(wbmode wbmode.c)
foreach(t reqtrap reqclose reqclosetest rcput flushlibs hangstub patchblocktest patchflagstest reqtraptest reqtrapdirect wbmode)
	target_compile_options(${t} PRIVATE -Wall -Wno-pointer-sign)
	own_warnings(${t})
	set_target_properties(${t} PROPERTIES SUFFIX "")
endforeach()
set_source_files_properties(reqtrap.c patchblocktest.c patchflagstest.c PROPERTIES
	OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patchblock.h;${CMAKE_CURRENT_SOURCE_DIR}/ctxwrite.h")
foreach(t reqtrap rcput flushlibs reqtrapdirect patchflagstest)
	# libnix13 in front of the default libnix20: what it has comes from it
	# (-mcrt=nix13 would select it alone, but cannot go with -noixemul of
	# the toolchain's flags); libgcc too, so that the multiply and divide
	# helpers (@__mulsi3, @__udivmodsi4 ...) are libgcc's 68000 code and not
	# libnix20's utility.library calls
	target_link_libraries(${t} PRIVATE nix13 gcc)
	# checked after every link like blitz2: no libnix20 member, no base of a
	# library Kickstart 1.3 does not have (cmake/checklink-ks13.cmake); if it
	# fails, the helper does not count as built
	target_link_options(${t} PRIVATE -Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/${t}.map)
	add_custom_command(TARGET ${t} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
			${CMAKE_CURRENT_BINARY_DIR}/${t}.map ${t}
		VERBATIM)
endforeach()
# the check of the helpers: the map of reqtrap linked with nix13 alone, by
# a toolchain whose libnix13 has no divide helper, must fail it
add_test(NAME corpus_helpers_checklink_broken COMMAND ${CMAKE_COMMAND}
	-P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
	${CMAKE_CURRENT_SOURCE_DIR}/checklink/reqtrap-nogcc.map reqtrap)
set_tests_properties(corpus_helpers_checklink_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"not allowed in reqtrap: libnix20\\.a\\(__udivsi3\\.o\\)[^\n]*\n[^\n]*not allowed in reqtrap: libstubs\\.a\\(utility\\.o\\)[^\n]*\n[^\n]*not allowed in reqtrap: UtilityBase defined")
