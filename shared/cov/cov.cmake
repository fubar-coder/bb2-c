# Function coverage of the m68k programs (cov.h): the compiler options and
# the recording module, for the coverage configuration (preset amiga-cov).
# A program uses all three: its sources instrumented, the sources that run
# before a4 is loaded excluded, the module linked.  cov_link finds cov.c
# next to this file (CMAKE_CURRENT_FUNCTION_LIST_DIR): it is also called
# from other directories (blitz2_program in programs/ted and
# tests/corpus/amiga), where a variable set here is not visible.

# cov_instrument(TARGET): a hook call at the first entry of every function
# (-once: a guard byte per function in .bss, later calls only test it);
# -g for the line tables cmake/coverage-map.cmake reads from the objects
# (it leaves the code as it is; the release link strips the program)
function(cov_instrument target)
	target_compile_options(${target} PRIVATE -finstrument-functions-once -g)
endfunction()

# cov_exclude(SOURCE...): sources without the hook call, e.g. entry stubs
# that load a4 (the hook addresses its globals relative to a4).  Source
# options come after the target's on the command line.
function(cov_exclude)
	set_source_files_properties(${ARGN} DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		PROPERTIES COMPILE_OPTIONS -fno-instrument-functions)
endfunction()

# cov_link(TARGET NAME): the module, writing TEST:cov/NAME.cov at the end
# (cov.c is compiled with the target's options and excluded itself)
function(cov_link target name)
	target_sources(${target} PRIVATE ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/cov.c)
	target_compile_definitions(${target} PRIVATE COV_PROGRAM="${name}")
	cov_exclude(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/cov.c)
endfunction()

# Line and branch coverage with gcov (gcovw.h; openspec change
# coverage-ted-libs): TED and the Blitz libraries in the coverage
# configuration.  The options (gcov_options, also for cmake/BlitzLibrary.cmake):
# -fprofile-info-section: a pointer to each source's gcov_info object in
# the table that gcovtab.c begins and ends, no constructor and no file
# code of libgcov; -fprofile-update=single: plain counter increments (the
# 68000 has no 64-bit atomics); -fprofile-arcs -ftest-coverage and not
# --coverage, which a later -fno-profile-arcs does not undo.  The writer
# and the table are compiled with the options of the code they are linked
# with, not instrumented (gcov_exclude_options)
function(gcov_options var)
	set(${var} -fprofile-arcs -ftest-coverage -fprofile-info-section=.list__0gcov_2
		-fprofile-update=single PARENT_SCOPE)
endfunction()
function(gcov_exclude_options var)
	set(${var} -fno-profile-arcs -fno-test-coverage PARENT_SCOPE)
endfunction()

# gcov_instrument(TARGET): the target's sources with gcov
function(gcov_instrument target)
	gcov_options(opts)
	target_compile_options(${target} PRIVATE ${opts})
endfunction()

# gcov_link(TARGET NAME): the table, the writer and libgcov's stream code
# in a program on libnix; at its end (libnix's destructor list) it writes
# TEST:cov/NAME-N.gcs (gcovprog.c)
function(gcov_link target name)
	set(srcs ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/gcovw.c ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/gcovtab.c
		${CMAKE_CURRENT_FUNCTION_LIST_DIR}/gcovprog.c)
	gcov_exclude_options(excl)
	target_sources(${target} PRIVATE ${srcs})
	target_compile_definitions(${target} PRIVATE GCOVW_PROGRAM="${name}")
	set_source_files_properties(${srcs} DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		PROPERTIES COMPILE_OPTIONS "-fno-instrument-functions;${excl}")
	target_link_libraries(${target} PRIVATE gcov)
endfunction()
