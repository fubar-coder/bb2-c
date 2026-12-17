# The memory measurement on the 1 MB A500 (spec testing/memory-measurement;
# tests/README.md, "The memory test"): the port's blitz2, started from the
# CLI on the a500 machine with 512 KB chip + 512 KB slow memory (Kickstart
# 1.3), loads a source and CREATE EXECUTABLEs it; memdrv samples the free
# memory.  Two sources: memsrc.bas (tokenised here) and the CD's ZOMBIES.BB2.
#   memory_a500_run     (fixture) the two sessions; the samples into this
#                       directory (memory-SOURCE.log) and the table memory.txt
#   memory_a500         the criterion: for each source the port's total free
#                       memory after the start with the source loaded and
#                       after CREATE EXECUTABLE is at most the tolerance below
#                       its reference value in budgets.txt, and its compile
#                       finishes (the lowest point of the compile is logged
#                       in memory.txt, not judged)
#   memory_a500_broken  the judgement with the port's figures lowered by
#                       1 MB: it must report the shortfall at both
#                       points of both sources
# Needs the CD (the zombies source, DEFAULTDBUG; label originals); without it
# or the emulator: skipped.

# memdrv: linked with libnix13 like launchdrive (libnix20 does not start on
# Kickstart 1.x), checked after every link (cmake/checklink-ks13.cmake)
add_executable(memdrv memdrv.c)
target_compile_options(memdrv PRIVATE -Wall -Wno-pointer-sign)
own_warnings(memdrv)
set_target_properties(memdrv PROPERTIES SUFFIX "")
# dbgmodel.h: the debugger window's text model (step dbgtext)
target_include_directories(memdrv PRIVATE ${PROJECT_SOURCE_DIR}/programs/defaultdbug/src)
target_link_libraries(memdrv PRIVATE nix13 gcc)
target_link_options(memdrv PRIVATE -Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/memdrv.map)
add_custom_command(TARGET memdrv POST_BUILD
	COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
		${CMAKE_CURRENT_BINARY_DIR}/memdrv.map memdrv
	VERBATIM)

# the source, tokenised as TED saves it
set(memory_src ${CMAKE_CURRENT_BINARY_DIR}/memsrc.bb2)
add_custom_command(OUTPUT ${memory_src}
	COMMAND ${TEDSRC} tok ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${CMAKE_CURRENT_SOURCE_DIR}/memsrc.bas ${memory_src}
	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/memsrc.bas ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${TEDSRC} host_tools
	COMMENT "Tokenising tests/memory/memsrc.bas"
	VERBATIM)
add_custom_target(memory_source ALL DEPENDS ${memory_src})

set(MEMORY_TIMEOUT 900 CACHE STRING "memory_a500_run: time limit of one emulator session (seconds)")
math(EXPR memory_limit "2 * (${MEMORY_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT})")
set(memory_args -DAMIGA_RUN=${AMIGA_RUN} -DBYTEPATCH=${BYTEPATCH} -DMEMDRV=$<TARGET_FILE:memdrv>
	-DPORT_DIR=${BLITZ2_DIR} -DCD=${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2
	-DSOURCE=${memory_src}
	-DZOMBIES_DIR=${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2_PDDISK_1/ZOMBIES
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/work
	-DSAMPLES=${CMAKE_CURRENT_BINARY_DIR} -DTIMEOUT=${MEMORY_TIMEOUT})
add_test(NAME memory_a500_run COMMAND ${CMAKE_COMMAND} -DMODE=run ${memory_args}
	-P ${CMAKE_CURRENT_SOURCE_DIR}/memory.cmake)
set_tests_properties(memory_a500_run PROPERTIES LABELS originals SKIP_RETURN_CODE 77
	TIMEOUT ${memory_limit} FIXTURES_SETUP memory_a500 RESOURCE_LOCK memory_a500)
add_test(NAME memory_a500 COMMAND ${CMAKE_COMMAND} -DMODE=judge
	-DSAMPLES=${CMAKE_CURRENT_BINARY_DIR} -DBUDGETS=${CMAKE_CURRENT_SOURCE_DIR}/budgets.txt
	-P ${CMAKE_CURRENT_SOURCE_DIR}/memory.cmake)
set_tests_properties(memory_a500 PROPERTIES LABELS originals SKIP_RETURN_CODE 77
	FIXTURES_REQUIRED memory_a500 RESOURCE_LOCK memory_a500)
set(memory_broken_regex "")
foreach(src memsrc zombies)
	string(APPEND memory_broken_regex "\n${src}: after the start with the source loaded: the port has [0-9.]+ KB \\([0-9]+ bytes\\) less free memory than its reference value [^\n]*"
		"\n${src}: after CREATE EXECUTABLE: the port has [0-9.]+ KB \\([0-9]+ bytes\\) less free memory than its reference value [^\n]*")
endforeach()
# the broken expectation: the port's figures 1 MB lower must miss both points of both sources
add_test(NAME memory_a500_broken COMMAND ${CMAKE_COMMAND} -DMODE=judge -DOFFSET=1048576
	-DSAMPLES=${CMAKE_CURRENT_BINARY_DIR} -DBUDGETS=${CMAKE_CURRENT_SOURCE_DIR}/budgets.txt
	-P ${CMAKE_CURRENT_SOURCE_DIR}/memory.cmake)
set_tests_properties(memory_a500_broken PROPERTIES LABELS originals SKIP_RETURN_CODE 77
	FIXTURES_REQUIRED memory_a500 RESOURCE_LOCK memory_a500
	PASS_REGULAR_EXPRESSION "${memory_broken_regex}")
