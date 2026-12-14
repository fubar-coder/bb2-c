# dhandler-compile.cmake - the test dhandler_bb2_compile (label release;
# change debugger-c-port, design D9; tests/release/CMakeLists.txt): the
# port's blitz2-compiler still compiles archive/sources/dhandler-2.10/
# dhandler.bb2 (with its .xtra; the debugger module the release shipped
# before the C module of programs/defaultdbug) with the port's acidlibs and
# deflibs, under volamos (found in PATH, at least 0.25.0, not turned off
# with BB2C_VOLAMOS=0; with the port's mathffp.library as tools/lib/volamos
# calls it), else in Amiberry (amiga_run).  A failed compile or a result
# that is no AmigaDOS executable fails; nothing is left at OUT then.
# BROKEN=ON (the twin): the source replaced by the .xtra file (binary
# option data, no program), the compile must fail.
#
#   cmake -DCOMPILER=blitz2-compiler -DLIBS=DIR(acidlibs, deflibs)
#         -DSOURCE=DIR(dhandler.bb2, dhandler.bb2.xtra) -DMATHFFP_DIR=DIR
#         -DAMIGA_RUN=PROGRAM -DWORK=DIR -DOUT=FILE [-DBROKEN=ON] -P dhandler-compile.cmake
foreach(v COMPILER LIBS SOURCE MATHFFP_DIR AMIGA_RUN WORK OUT)
	if(NOT ${v})
		message(FATAL_ERROR "dhandler_bb2_compile: ${v} is needed")
	endif()
endforeach()

# the volume: Blitz2: with the libraries and an empty userlibs drawer, the
# source next to it
file(REMOVE_RECURSE ${WORK})
file(REMOVE ${OUT})
file(MAKE_DIRECTORY ${WORK}/test/b2/userlibs ${WORK}/test/src)
foreach(f acidlibs deflibs)
	file(COPY_FILE ${LIBS}/${f} ${WORK}/test/b2/${f})
endforeach()
file(COPY_FILE ${COMPILER} ${WORK}/test/b2/blitz2-compiler)
foreach(f dhandler.bb2 dhandler.bb2.xtra)
	file(COPY_FILE ${SOURCE}/${f} ${WORK}/test/src/${f})
endforeach()
if(BROKEN)
	# the .xtra (binary option data) in place of the source: no program
	file(COPY_FILE ${SOURCE}/dhandler.bb2.xtra ${WORK}/test/src/dhandler.bb2)
endif()
set(result ${WORK}/test/src/defaultdbug)

# volamos usable?
set(volamos)
if(NOT "$ENV{BB2C_VOLAMOS}" STREQUAL "0")
	find_program(volamos_prog volamos)
	if(volamos_prog AND EXISTS ${MATHFFP_DIR}/mathffp.library)
		execute_process(COMMAND ${volamos_prog} --version OUTPUT_VARIABLE vout ERROR_QUIET)
		string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" vnum "${vout}")
		if(vnum AND vnum VERSION_GREATER_EQUAL 0.25.0)
			set(volamos ${volamos_prog})
		endif()
	endif()
endif()

if(volamos)
	message(STATUS "dhandler_bb2_compile: compiling dhandler.bb2 under ${volamos}")
	file(MAKE_DIRECTORY ${WORK}/volumes)
	execute_process(COMMAND ${volamos} --no-config --volumes-dir ${WORK}/volumes
			--libs-dir ${MATHFFP_DIR} -V TEST:${WORK}/test -a Blitz2:TEST:b2 --stack 40000
			--timeout 300 ${WORK}/test/b2/blitz2-compiler -s TEST:src/dhandler.bb2 -e TEST:src/defaultdbug
		RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
else()
	message(STATUS "dhandler_bb2_compile: compiling dhandler.bb2 in Amiberry (no usable volamos)")
	file(WRITE ${WORK}/run.script "Stack 40000\nAssign Blitz2: TEST:b2\n"
		"TEST:b2/blitz2-compiler >TEST:out.txt -s TEST:src/dhandler.bb2 -e TEST:src/defaultdbug\n"
		"If WARN\n  Echo >TEST:failed \"failed\"\nEndIf\n")
	execute_process(COMMAND ${AMIGA_RUN} --timeout 300 --dir ${WORK} ${WORK}/run.script
		RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
	if(rc EQUAL 77)
		message("dhandler_bb2_compile: the emulator cannot start (skipped)")
		cmake_language(EXIT 77)
	endif()
	if(EXISTS ${WORK}/test/out.txt)
		file(READ ${WORK}/test/out.txt cout)
		string(APPEND out "${cout}")
	endif()
	if(EXISTS ${WORK}/test/failed)
		set(rc 1)
	endif()
endif()
if(rc OR NOT EXISTS ${result})
	message(FATAL_ERROR "dhandler_bb2_compile: the compile of archive/sources/dhandler-2.10/dhandler.bb2 failed (${rc}):\n${out}")
endif()
# an AmigaDOS executable: HUNK_HEADER (000003F3) at its start
file(READ ${result} head LIMIT 4 HEX)
if(NOT head STREQUAL "000003f3")
	message(FATAL_ERROR "dhandler_bb2_compile: ${result} is no AmigaDOS executable (starts with ${head})")
endif()
file(COPY_FILE ${result} ${OUT})
file(SIZE ${OUT} size)
message(STATUS "dhandler_bb2_compile: ${size} bytes")
