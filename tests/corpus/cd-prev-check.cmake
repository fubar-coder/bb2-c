# cd-prev-check.cmake - the comparison of the CD compile with the prev build (corpusrun cd,
# current=, test=, intended=; tests/corpus/CMakeLists.txt, corpus_cd_prev_check) on broken input.
# One CD source is compiled by this build (pass base: its table); then the same source is
# compiled again against tables made from that one:
#   ok        the same table: passes, nothing differs
#   bad       the hash of the executable changed: fails, the row (both sizes) and the entry to
#             quote named
#   intended  the table of bad, the row listed (PREV_INTENDED): passes, reported "(intended)"
#   stale     the table of ok, the row listed: fails, STALE
#   missing   a table with another source only: fails, the row is in one table only
# and the size gate (notlarger=on, grow=; PREV_NOTLARGER, PREV_GROW):
#   grown     the table claims an executable 4 bytes larger, the row listed in intended= only:
#             fails, both sizes and the growth named
#   grow      the same, listed in grow= too: passes, the growth reported
#   growstale the table of ok, listed in grow=: fails, STALE
#   cmake -DCORPUSRUN=... -DWORK=DIR -DPASSES=DIR -DSOURCE=REL -P cd-prev-check.cmake
# (run through with-workdir.cmake: WORK is a new directory)
# (the pass files are in PASSES, made by CMake; exit status 77 = no emulator or no CD)
cmake_minimum_required(VERSION 4.3)

# the pass files of CMake name the files of the test below PASSES: the copies in this run's directory name
# them below WORK (the test runs in a directory of its own, with-workdir.cmake)
set(T ${WORK}/corpus_cd_prev_check)
file(MAKE_DIRECTORY ${T})
foreach(k base ok bad intended stale missing grown grow growstale)
	file(READ ${PASSES}/cd-prevcheck-${k}.pass text)
	string(REPLACE "${PASSES}/corpus_cd_prev_check/" "${T}/" text "${text}")
	string(REPLACE "work=${PASSES}/cd-prevcheck-" "work=${WORK}/cd-prevcheck-" text "${text}")
	file(WRITE ${WORK}/cd-prevcheck-${k}.pass "${text}")
endforeach()
function(run kind)
	execute_process(COMMAND ${CORPUSRUN} cd ${WORK}/cd-prevcheck-${kind}.pass
		RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
	set(rc ${rc} PARENT_SCOPE)
	set(out "${out}${err}" PARENT_SCOPE)
	message("== ${kind}: exit ${rc}\n${out}${err}")
endfunction()
function(expect kind want regex)
	run(${kind})
	if(rc EQUAL 77)
		cmake_language(EXIT 77)
	endif()
	if(NOT rc EQUAL want)
		message(FATAL_ERROR "cd-prev-check: ${kind}: exit ${rc}, expected ${want}")
	endif()
	if(regex AND NOT out MATCHES "${regex}")
		message(FATAL_ERROR "cd-prev-check: ${kind}: the output does not match: ${regex}")
	endif()
endfunction()

expect(base 0 "")
file(READ ${T}/base.tsv table)
if(NOT table MATCHES "${SOURCE}\tok\t")
	message(FATAL_ERROR "cd-prev-check: ${SOURCE} does not compile: ${table}")
endif()
# the tables the runs compare with
foreach(k ok stale growstale)
	file(WRITE ${T}/cur-${k}.tsv "${table}")
endforeach()
# the executable 4 bytes larger in this build's table
if(NOT table MATCHES "${SOURCE}\tok\t\t\t([0-9]+)\t")
	message(FATAL_ERROR "cd-prev-check: no size in ${table}")
endif()
set(size ${CMAKE_MATCH_1})
math(EXPR larger "${size} + 4")
string(REGEX REPLACE "(${SOURCE}\tok\t\t\t)[0-9]+\t" "\\1${larger}\t" grown "${table}")
file(WRITE ${T}/cur-grown.tsv "${grown}")
file(WRITE ${T}/cur-grow.tsv "${grown}")
# the hash of the executable: its first digit changed
string(REGEX REPLACE "(${SOURCE}\tok\t\t\t[0-9]+\t)(.)" "\\1x" bad "${table}")
if(bad STREQUAL table)
	message(FATAL_ERROR "cd-prev-check: no hash to change in ${table}")
endif()
file(WRITE ${T}/cur-bad.tsv "${bad}")
file(WRITE ${T}/cur-intended.tsv "${bad}")
string(REGEX REPLACE "${SOURCE}\t" "OTHER/SOURCE.BB2\t" other "${table}")
file(WRITE ${T}/cur-missing.tsv "${other}")

expect(ok 0 "1 sources, 1 the same as prev, 0 different")
expect(bad 1 "${SOURCE}: DIFFERS \\(prev -> now\\): size ${size} -> ${size}; sha256_masked [0-9a-f]+ -> x[0-9a-f]+;[^\n]*\n[^\n]*prev differs in: PREV_INTENDED=\"corpus_cd_prev_check_prev:${SOURCE}\"")
expect(intended 0 "${SOURCE}: DIFFERS[^\n]*\\(intended\\)")
expect(stale 1 "STALE corpus_cd_prev_check_prev:${SOURCE}: intended, but prev does not differ")
expect(missing 1 "not in the prev table|only in the prev table")
expect(grown 1 "${SOURCE}: DIFFERS \\(prev -> now\\): size ${size} -> ${larger};[^\n]*\\(intended\\), GROWN by 4 bytes \\(not in PREV_GROW\\)\n[^\n]*prev differs in: [^\n]*\nlarger than prev: PREV_GROW=\"corpus_cd_prev_check_prev:${SOURCE}\"")
expect(grow 0 "${SOURCE}: DIFFERS[^\n]*\\(intended\\), grown by 4 bytes \\(intended: PREV_GROW\\)")
expect(growstale 1 "STALE grow=corpus_cd_prev_check_prev:${SOURCE}: in PREV_GROW, but the executable is not larger")
message(STATUS "cd-prev-check: all runs as expected")
