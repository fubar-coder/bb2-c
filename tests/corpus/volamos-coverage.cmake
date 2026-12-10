# volamos-coverage.cmake - the coverage of the host compiles (amiga_emulation.h,
# "Coverage"; tests/README.md, "Compiles on the host"): with
# $AMIGA_EMULATION_COVERAGE a host compile gets the volume TEST:, and the runner
# collects its TEST:cov only for a host result it accepts.  A fake volamos
# (tools/tests/fake_volamos.c) writes the coverage file volamos-fake.cov to
# TEST:cov in every call, a name no compiler writes:
#   MODE=host      the fake runs the real volamos for every compile (skipped,
#                  77, without a real volamos in PATH); the host result is
#                  accepted, so DIR/volamos-fake.cov must exist
#   MODE=fallback  the fake ends the compiles of prev with exit status 98, the
#                  pass compiles in the emulator, so DIR/volamos-fake.cov must
#                  not exist
# DIR is $AMIGA_EMULATION_COVERAGE if set (the coverage configuration), else
# COV.  The command is ARGS ("|" between the arguments) of RUNNER; it must
# return 0 and its output match REGEX.
#   cmake -DRUNNER=corpusrun -DARGS=pass|... -DFAKE_DIR=... -DMODE=host|fallback
#         -DCOV=... -DREGEX=... -P volamos-coverage.cmake
if(MODE STREQUAL "host")
	set(real "")
	string(REPLACE ":" ";" dirs "$ENV{PATH}")
	foreach(d IN LISTS dirs)
		if(NOT d STREQUAL FAKE_DIR AND NOT real AND EXISTS "${d}/volamos" AND NOT IS_DIRECTORY "${d}/volamos")
			set(real "${d}/volamos")
		endif()
	endforeach()
	if(NOT real)
		message("volamos-coverage: no volamos in PATH - skipped")
		cmake_language(EXIT 77)
	endif()
	set(ENV{FAKE_VOLAMOS_REAL} "${real}")
	set(ENV{FAKE_VOLAMOS_MATCH} "/volamos-coverage-matches-no-argument/")
elseif(MODE STREQUAL "fallback")
	set(ENV{FAKE_VOLAMOS_MATCH} "/prev/vol")
	set(ENV{FAKE_VOLAMOS_EXIT} "98")
else()
	message(FATAL_ERROR "volamos-coverage: MODE=host or MODE=fallback")
endif()
if(NOT "$ENV{AMIGA_EMULATION_COVERAGE}" STREQUAL "")
	set(COV "$ENV{AMIGA_EMULATION_COVERAGE}")
endif()
set(ENV{AMIGA_EMULATION_COVERAGE} "${COV}")
set(ENV{FAKE_VOLAMOS_COV} "volamos-fake.cov")
set(ENV{PATH} "${FAKE_DIR}:$ENV{PATH}")
unset(ENV{BB2C_VOLAMOS})
file(REMOVE "${COV}/volamos-fake.cov")
string(REPLACE "|" ";" args "${ARGS}")
execute_process(COMMAND ${RUNNER} ${args} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 77)
	cmake_language(EXIT 77)
endif()
message("${out}${err}")
if(NOT rc EQUAL 0)
	message(FATAL_ERROR "${RUNNER} returned ${rc}, expected 0")
endif()
if(NOT "${out}${err}" MATCHES "${REGEX}")
	message(FATAL_ERROR "the output does not match: ${REGEX}")
endif()
if(MODE STREQUAL "host" AND NOT EXISTS "${COV}/volamos-fake.cov")
	message(FATAL_ERROR "the host compile's coverage was not collected: no ${COV}/volamos-fake.cov")
elseif(MODE STREQUAL "fallback" AND EXISTS "${COV}/volamos-fake.cov")
	message(FATAL_ERROR "a host compile that fell back left ${COV}/volamos-fake.cov")
endif()
