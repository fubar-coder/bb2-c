# The command line of blitz2-compiler in Amiberry (spec
# compiler/command-line-compiler; tests/blitz2/CMakeLists.txt):
#   cmake -DAMIGA_RUN=... -DRESULTS=... -DBLITZ2_DIR=DIR -DDATA=DIR -DSRC=DIR
#         -DCASES=FILE -DWORK=DIR [-DONLY=NAME] [-DBROKEN=ON] [-DSAME=A=B,...]
#         [-DDIFFER=A=B,...] [-DTIMEOUT=SEC] [-DINJECT=FILE] -P compiler-cli.cmake
# One emulator session runs every case of CASES (or only ONLY), each
#   blitz2:blitz2-compiler -s ... ARGS
# in TEST:src (SRC: the sources of git, DATA: those the build made), and
# then the reference: tedstub-c with the job list of the cases' REF jobs,
# CREATE EXECUTABLE as from the editor (BLITZ2_DIR: blitz2-compiler,
# tedstub-c and BB2's libraries as blitz2:).
# CASES: one line per case, NAME|ARGS|BROKEN_ARGS[|WRAP]; WRAP is a
# command in front of blitz2-compiler (@INJECT@: INJECT, tests/bug-orig/
# amiga/inject, staged as blitz2:inject), not used by the twin (BROKEN);
# NAME.expect (in SRC)
# is the output TEST:out/NAME.txt:
#   [compile]     the compiler's console output, rc=RC
#   [executable]  yes or no (EXE: RAM:NAME)
# compared by results match; a line @USAGE@ of the expect file stands for
# the lines of usage.txt.  BROKEN=ON: the case is run with BROKEN_ARGS,
# the input without the error the case expects (its twin: the comparison
# must fail).
# Lines REF|NAME|SOURCE of CASES: a job of tedstub-c (runerr=off: the
# start options without runtime error checking and debugger), its
# executable TEST:out/NAME.exe.  SAME lists pairs A=B of executables
# (a case's NAME.exe, a reference's) that must be byte-identical, DIFFER
# pairs that must differ.
# Exit status 0 if everything matches; 77 (skipped) without the emulator.
cmake_minimum_required(VERSION 4.3)

foreach(v AMIGA_RUN RESULTS BLITZ2_DIR DATA SRC CASES WORK)
	if(NOT ${v})
		message(FATAL_ERROR "compiler-cli.cmake: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 300)
endif()
set(test ${WORK}/test)
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${test}/out ${test}/src ${test}/blitz2)
foreach(f blitz2-compiler tedstub-c acidlibs deflibs)
	file(COPY_FILE ${BLITZ2_DIR}/${f} ${test}/blitz2/${f})
endforeach()
if(INJECT)
	file(COPY_FILE ${INJECT} ${test}/blitz2/inject)
endif()
file(GLOB sources ${SRC}/*.bas ${DATA}/*)
foreach(f IN LISTS sources)
	get_filename_component(n ${f} NAME)
	file(COPY_FILE ${f} ${test}/src/${n})
endforeach()

# the session
file(STRINGS ${CASES} lines REGEX "^[^#]")
set(cases)
set(refs)
foreach(line IN LISTS lines)
	string(REPLACE "|" ";" l "${line}")
	list(GET l 0 name)
	if(name STREQUAL "REF")
		if(NOT ONLY)
			list(APPEND refs "${line}")
		endif()
	elseif(NOT ONLY OR name STREQUAL ONLY)
		list(APPEND cases "${line}")
	endif()
endforeach()
set(script "FailAt 21\nAssign blitz2: TEST:blitz2\nCd TEST:src\n")
foreach(c IN LISTS cases)
	string(REPLACE "|" ";" c "${c}")
	list(GET c 0 name)
	list(GET c 1 args)
	set(wrap)
	list(LENGTH c n)
	if(n GREATER 3)
		list(GET c 3 wrap)
		string(REPLACE "@INJECT@" "blitz2:inject" wrap "${wrap}")
	endif()
	if(BROKEN)
		list(GET c 2 args)
		set(wrap)
	endif()
	string(REPLACE "@EXE@" "RAM:${name}" args "${args}")
	set(out TEST:out/${name}.txt)
	# the redirection behind the first word of the command line
	if(wrap MATCHES "^([^ ]+) (.*)$")
		set(cmd "${CMAKE_MATCH_1} >>${out} ${CMAKE_MATCH_2} blitz2:blitz2-compiler ${args}")
	else()
		set(cmd "blitz2:blitz2-compiler >>${out} ${args}")
	endif()
	string(APPEND script
		"Echo \"[compile]\" >${out}\n${cmd}\n"
		"Echo \"rc=$RC\" >>${out}\nEcho \"[executable]\" >>${out}\n"
		"If EXISTS RAM:${name}\n  Echo \"yes\" >>${out}\n"
		"  Copy RAM:${name} TEST:out/${name}.exe QUIET\n"
		"  Delete >NIL: RAM:${name} QUIET\nElse\n  Echo \"no\" >>${out}\nEndIf\n")
endforeach()
if(refs)
	set(jobs "log=TEST:out/tedstub.log\ndefaults=TEST:out/defaults.xtra\nrunerr=off\n")
	foreach(r IN LISTS refs)
		string(REPLACE "|" ";" r "${r}")
		list(GET r 1 name)
		list(GET r 2 source)
		string(APPEND jobs "job=${name}|TEST:src/${source}|TEST:out/${name}.exe\n")
	endforeach()
	file(WRITE ${test}/jobs "${jobs}")
	string(APPEND script "blitz2:tedstub-c TEST:jobs >TEST:out/tedstub.out\n")
endif()
string(APPEND script "Echo \"end\" >TEST:out/end\n")
file(WRITE ${WORK}/run.script "${script}")
execute_process(COMMAND ${AMIGA_RUN} --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc ERROR_VARIABLE run_msg)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
if(rc OR NOT EXISTS ${test}/out/end)
	string(STRIP "${run_msg}" run_msg)
	message(STATUS "compiler-cli.cmake: the emulator session did not end (${WORK}): "
		"amiga_run exit ${rc}: ${run_msg}")
endif()

# the comparison
file(READ ${SRC}/usage.txt usage)
string(REGEX REPLACE "\n$" "" usage "${usage}")
set(failed 0)
foreach(c IN LISTS cases)
	string(REPLACE "|" ";" c "${c}")
	list(GET c 0 name)
	set(out ${test}/out/${name}.txt)
	if(NOT EXISTS ${out})
		message(STATUS "FAIL ${name}: no output")
		math(EXPR failed "${failed} + 1")
		continue()
	endif()
	file(READ ${SRC}/${name}.expect expect)
	string(REPLACE "@USAGE@" "${usage}" expect "${expect}")
	file(WRITE ${WORK}/${name}.expect "${expect}")
	execute_process(COMMAND ${RESULTS} match ${WORK}/${name}.expect ${out}
		RESULT_VARIABLE r ERROR_VARIABLE msg)
	string(STRIP "${msg}" msg)
	if(r)
		message(STATUS "FAIL ${name}: ${msg}")
		math(EXPR failed "${failed} + 1")
	else()
		message(STATUS "ok   ${name}")
	endif()
endforeach()
# the executables that must be the same, and those that must differ
foreach(kind SAME DIFFER)
	string(REPLACE "," ";" pairs "${${kind}}")
	foreach(p IN LISTS pairs)
		string(REPLACE "=" ";" p "${p}")
		list(GET p 0 a)
		list(GET p 1 b)
		set(fa ${test}/out/${a}.exe)
		set(fb ${test}/out/${b}.exe)
		if(NOT EXISTS ${fa} OR NOT EXISTS ${fb})
			message(STATUS "FAIL ${a}=${b}: no executable")
			math(EXPR failed "${failed} + 1")
			continue()
		endif()
		file(SHA256 ${fa} ha)
		file(SHA256 ${fb} hb)
		if(kind STREQUAL "SAME" AND ha STREQUAL hb)
			message(STATUS "ok   ${a}=${b}: the same executable")
		elseif(kind STREQUAL "DIFFER" AND NOT ha STREQUAL hb)
			message(STATUS "ok   ${a}!=${b}: the executables differ")
		else()
			message(STATUS "FAIL ${a} ${b}: ${kind} does not hold")
			math(EXPR failed "${failed} + 1")
		endif()
	endforeach()
endforeach()
if(failed)
	message(FATAL_ERROR "compiler-cli.cmake: ${failed} check(s) failed (outputs in ${test}/out)")
endif()
message(STATUS "compiler-cli.cmake: all checks passed")
