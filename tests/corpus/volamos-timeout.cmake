# volamos-timeout.cmake - volamos' own time limit (OpenSpec change
# volamos-compile-only, spec testing/host-compile "volamos ends a compile
# at the session's limit"; the runner's shorter host limit is
# volamos_fallback_slow): the compile of the configuration prev ends with
# volamos' exit
# status 97, which the pass judges as an emulator session that hit its
# limit: the compile has no result, and the pass's intended= entry names it.
# A fake volamos (tools/tests/fake_volamos.c) gives the 97 for prev and runs
# the real volamos for clib; without a real volamos in PATH the test is
# skipped (77).
#   cmake -DRUNNER=corpusrun -DPASS=... -DFAKE_DIR=... -DREGEX=... -P volamos-timeout.cmake
set(real "")
string(REPLACE ":" ";" dirs "$ENV{PATH}")
foreach(d IN LISTS dirs)
	if(NOT d STREQUAL FAKE_DIR AND NOT real AND EXISTS "${d}/volamos" AND NOT IS_DIRECTORY "${d}/volamos")
		set(real "${d}/volamos")
	endif()
endforeach()
if(NOT real)
	message("volamos-timeout: no volamos in PATH - skipped")
	cmake_language(EXIT 77)
endif()
set(ENV{FAKE_VOLAMOS_REAL} "${real}")
set(ENV{FAKE_VOLAMOS_MATCH} "/prev/vol")
set(ENV{FAKE_VOLAMOS_EXIT} "97")
set(ENV{PATH} "${FAKE_DIR}:$ENV{PATH}")
unset(ENV{BB2C_VOLAMOS})
execute_process(COMMAND ${RUNNER} pass ${PASS} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
	message(FATAL_ERROR "${RUNNER} pass returned ${rc}, expected 0")
endif()
if(NOT "${out}${err}" MATCHES "${REGEX}")
	message(FATAL_ERROR "the output does not match: ${REGEX}")
endif()
