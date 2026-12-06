# The launcher tests in Amiberry (spec editor/program-start; tests/blitz2/CMakeLists.txt,
# tests/README.md "The launcher tests"):
#   cmake -DAMIGA_RUN=... -DRESULTS=... -DBLITZ2_DIR=DIR -DDATA=DIR -DCLI_DATA=DIR
#         -DSRC=DIR -DCLI_SRC=DIR -DDRIVE=launchdrive -DRCPUT=rcput -DWORK=DIR
#         [-DMACHINE=a500|a1200] [-DONLY=NAME] [-DBROKEN=ON] [-DTIMEOUT=SEC]
#         -P program-start.cmake
# One emulator session on MACHINE (default a1200; the a500 is Kickstart 1.3) runs
# the cases below in this order; the session script is in the syntax of AmigaDOS
# 1.3 (the redirection right behind the command name, the return code by rcput),
# so one script runs on both machines.  Each case writes TEST:out/NAME.txt, which
# is compared with NAME.expect (in SRC) by results match:
#   cli-file          Blitz2:blitz2 FILE (the CLI way, launchdrive): version
#                     requester, the file in the editor (screen title), COMPILE &
#                     RUN gives the program the stack of the CLI (Stack 30000),
#                     QUIT, the return code of the command
#   wb-project        a project icon whose default tool is Blitz2:blitz2
#                     (launchdrive -wbproject): the editor opens with the project,
#                     the program run from it has the stack of Blitz2:blitz2.info
#                     (20000); the project icon says 8000
#   wb-tool           the icon of blitz2 itself (launchdrive -wbtool): the editor
#                     opens without a file
#   ted-missing       Blitz2:ted missing: the console names it, rc 20
#   compiler-missing  Blitz2:blitz2-compiler missing, blitz2 -h: the same for it
#   compiler-line     blitz2 -s ok.bb2 -e RAM:..: no editor, the console output and
#                     the return code of blitz2-compiler, the same executable as
#                     blitz2-compiler writes (SAME pair)
#   compiler-error    the same with a source with a syntax error: rc 10 and no
#                     executable (ABSENT)
# BROKEN=ON: the case is run with the input of its twin (the check must fail):
#   cli-file          another file is started (startother.bb2)
#   wb-project        Blitz2:blitz2.info says 30000
#   wb-tool           a project is started
#   ted-missing       Blitz2:ted is there and blitz2 -h is run
#   compiler-missing  Blitz2:blitz2-compiler is there
#   compiler-line     blitz2-compiler compiles another source (text.bb2)
#   compiler-error    the source is ok.bas
# Exit status 0 if everything matches; 77 (skipped) without the emulator.
cmake_minimum_required(VERSION 4.3)

foreach(v AMIGA_RUN RESULTS BLITZ2_DIR DATA CLI_DATA SRC CLI_SRC DRIVE RCPUT WORK)
	if(NOT ${v})
		message(FATAL_ERROR "program-start.cmake: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 300)
endif()
if(NOT MACHINE)
	set(MACHINE a1200)
endif()
set(cases cli-file wb-project wb-tool ted-missing compiler-missing compiler-line compiler-error)
if(ONLY)
	list(FIND cases ${ONLY} i)
	if(i LESS 0)
		message(FATAL_ERROR "program-start.cmake: no case ${ONLY}")
	endif()
	set(cases ${ONLY})
endif()
set(test ${WORK}/test)
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${test}/out ${test}/src ${test}/blitz2 ${test}/noted ${test}/nocomp)

# TEST:blitz2 is Blitz2:, TEST:noted and TEST:nocomp lack the editor and the compiler
foreach(f blitz2 ted blitz2-compiler acidlibs deflibs)
	file(COPY_FILE ${BLITZ2_DIR}/${f} ${test}/blitz2/${f})
endforeach()
file(COPY_FILE ${BLITZ2_DIR}/blitz2 ${test}/noted/blitz2)
file(COPY_FILE ${BLITZ2_DIR}/blitz2-compiler ${test}/noted/blitz2-compiler)
file(COPY_FILE ${BLITZ2_DIR}/blitz2 ${test}/nocomp/blitz2)
file(COPY_FILE ${BLITZ2_DIR}/ted ${test}/nocomp/ted)
if(BROKEN AND ONLY STREQUAL "wb-project")
	file(COPY_FILE ${DATA}/blitz2-wrong.info ${test}/blitz2/blitz2.info)
else()
	file(COPY_FILE ${DATA}/blitz2.info ${test}/blitz2/blitz2.info)
endif()
file(COPY_FILE ${DRIVE} ${test}/launchdrive)
file(COPY_FILE ${RCPUT} ${test}/rcput)
file(GLOB drivers ${SRC}/*.drv)
file(GLOB sources ${DATA}/*.bb2 ${DATA}/*.bb2.xtra ${DATA}/*.bb2.info ${SRC}/*.bas
	${CLI_DATA}/*.bb2 ${CLI_DATA}/*.bb2.xtra ${CLI_SRC}/ok.bas ${CLI_SRC}/syntax.bas)
foreach(f IN LISTS drivers)
	get_filename_component(n ${f} NAME)
	file(COPY_FILE ${f} ${test}/${n})
endforeach()
foreach(f IN LISTS sources)
	get_filename_component(n ${f} NAME)
	file(COPY_FILE ${f} ${test}/src/${n})
endforeach()

# the session script
set(script "FailAt 21\nCd TEST:src\n")
set(shell "")
foreach(name IN LISTS cases)
	set(b2 "TEST:blitz2")
	set(out TEST:out/${name}.txt)
	if(name STREQUAL "cli-file")
		set(file startcli.bb2)
		if(BROKEN)
			set(file startother.bb2)
		endif()
		string(APPEND script "Assign blitz2: ${b2}\nStack 30000\n"
			"TEST:launchdrive TEST:cli-file.drv ${out} Blitz2:blitz2 TEST:src/${file}\nStack 4000\n")
	elseif(name STREQUAL "wb-project")
		string(APPEND script "Assign blitz2: ${b2}\n"
			"TEST:launchdrive -wbproject TEST:wb-project.drv ${out} TEST:src/startwb.bb2\n")
	elseif(name STREQUAL "wb-tool")
		set(mode "-wbtool TEST:wb-tool.drv ${out} Blitz2:blitz2")
		if(BROKEN)
			set(mode "-wbproject TEST:wb-tool.drv ${out} TEST:src/startwb.bb2")
		endif()
		string(APPEND script "Assign blitz2: ${b2}\nTEST:launchdrive ${mode}\n")
	elseif(name STREQUAL "ted-missing")
		set(dir TEST:noted)
		set(args TEST:src/startcli.bb2)
		if(BROKEN)
			set(dir ${b2})
			set(args -h)
		endif()
		string(APPEND script "Assign blitz2: ${dir}\nBlitz2:blitz2 >${out} ${args}\nTEST:rcput ${out}\n")
	elseif(name STREQUAL "compiler-missing")
		set(dir TEST:nocomp)
		if(BROKEN)
			set(dir ${b2})
		endif()
		string(APPEND script "Assign blitz2: ${dir}\nBlitz2:blitz2 >${out} -h\nTEST:rcput ${out}\n")
	elseif(name STREQUAL "compiler-line")
		set(ref ok.bb2)
		if(BROKEN)
			set(ref text.bb2)
		endif()
		string(APPEND script "Assign blitz2: ${b2}\n"
			"Blitz2:blitz2 >${out} -s ok.bb2 -e RAM:lc\nTEST:rcput ${out}\n"
			"If EXISTS RAM:lc\n  Copy RAM:lc TEST:out/${name}.exe QUIET\n  Delete RAM:lc QUIET\nEndIf\n"
			"Blitz2:blitz2-compiler >TEST:out/${name}-ref.txt -s ${ref} -e RAM:lcref\n"
			"TEST:rcput TEST:out/${name}-ref.txt\n"
			"If EXISTS RAM:lcref\n  Copy RAM:lcref TEST:out/${name}-ref.exe QUIET\n  Delete RAM:lcref QUIET\nEndIf\n")
	elseif(name STREQUAL "compiler-error")
		set(source syntax.bas)
		if(BROKEN)
			set(source ok.bas)
		endif()
		string(APPEND script "Assign blitz2: ${b2}\n"
			"Blitz2:blitz2 >${out} -s ${source} -e RAM:le\nTEST:rcput ${out}\n"
			"If EXISTS RAM:le\n  Copy RAM:le TEST:out/${name}.exe QUIET\n  Delete RAM:le QUIET\nEndIf\n")
	endif()
endforeach()
string(APPEND script "Assign blitz2:\nEcho >TEST:out/end \"end\"\n")
file(WRITE ${WORK}/run.script "${script}")
execute_process(COMMAND ${AMIGA_RUN} --machine ${MACHINE} --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc ERROR_VARIABLE run_msg)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
if(rc OR NOT EXISTS ${test}/out/end)
	string(STRIP "${run_msg}" run_msg)
	message(STATUS "program-start.cmake: the emulator session did not end (${WORK}): "
		"amiga_run exit ${rc}: ${run_msg}")
endif()

# the comparison
set(failed 0)
# check(LABEL EXPECT OUTPUT): OUTPUT against SRC/EXPECT.expect
macro(check label expect out)
	if(NOT EXISTS ${out})
		message(STATUS "FAIL ${label}: no output")
		math(EXPR failed "${failed} + 1")
	else()
		execute_process(COMMAND ${RESULTS} match ${SRC}/${expect}.expect ${out}
			RESULT_VARIABLE r ERROR_VARIABLE msg)
		string(STRIP "${msg}" msg)
		if(r)
			message(STATUS "FAIL ${label}: ${msg}")
			math(EXPR failed "${failed} + 1")
		else()
			message(STATUS "ok   ${label}")
		endif()
	endif()
endmacro()
foreach(name IN LISTS cases)
	check(${name} ${name} ${test}/out/${name}.txt)
	if(name STREQUAL "compiler-line")
		# the console output and the return code of blitz2-compiler itself are the same
		check(${name}-ref ${name} ${test}/out/${name}-ref.txt)
		set(fa ${test}/out/${name}.exe)
		set(fb ${test}/out/${name}-ref.exe)
		if(NOT EXISTS ${fa} OR NOT EXISTS ${fb})
			message(STATUS "FAIL ${name} ${name}-ref: no executable")
			math(EXPR failed "${failed} + 1")
		else()
			file(SHA256 ${fa} ha)
			file(SHA256 ${fb} hb)
			if(ha STREQUAL hb)
				message(STATUS "ok   ${name}=${name}-ref: the same executable")
			else()
				message(STATUS "FAIL ${name} ${name}-ref: SAME does not hold")
				math(EXPR failed "${failed} + 1")
			endif()
		endif()
	elseif(name STREQUAL "compiler-error")
		if(EXISTS ${test}/out/${name}.exe)
			message(STATUS "FAIL ${name}: an executable was written")
			math(EXPR failed "${failed} + 1")
		else()
			message(STATUS "ok   ${name}: no executable")
		endif()
	endif()
endforeach()
if(failed)
	message(FATAL_ERROR "program-start.cmake: ${failed} check(s) failed (outputs in ${test}/out)")
endif()
message(STATUS "program-start.cmake: all checks passed")
