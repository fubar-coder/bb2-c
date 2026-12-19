# TED A/B: the original TED against TED-C in Amiberry, driven by scripts
# (TODO.md item 5).
#   amiga/    the m68k tools: teddrive (plays a script against TED),
#             teddrivetest (its self-test, gate D), tedprobe (gate 0)
#   scripts/  the tests (NAME.drv, directives: runner/tedab.h) and the
#             gate D scripts (gate-*.drv); NAME.expect: text of @expect tok,
#             tokenised here with tedsrc tok
#   src/      sources of @source E / S
#   lint/     scripts only for the lint of a directive (fixed: correct,
#             fixed-wrong: broken on purpose), never run
#   runner/   tedab (host side): runs the tests, see runner/README.md
#   host/     host tests of the tools (built by host/CMakeLists.txt)
add_subdirectory(amiga)

set(TED_TOKENS ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt)
set(TED_AB_EXPECT ${CMAKE_CURRENT_BINARY_DIR}/expect)
file(GLOB expects CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/scripts/*.expect)
set(ted_ab_tokenised)
foreach(e IN LISTS expects)
	get_filename_component(name ${e} NAME)
	set(out ${TED_AB_EXPECT}/${name}.bb2)
	add_custom_command(OUTPUT ${out}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${TED_AB_EXPECT}
		COMMAND ${TEDSRC} tok ${TED_TOKENS} ${e} ${out}
		DEPENDS ${e} ${TED_TOKENS} ${TEDSRC} host_tools
		COMMENT "Tokenising scripts/${name}"
		VERBATIM)
	list(APPEND ted_ab_tokenised ${out})
endforeach()
add_custom_target(ted_ab_expect ALL DEPENDS ${ted_ab_tokenised})

# Two passes (spec testing/original-comparisons):
#   ted_ab            (label emulator, preset all) TED-C under blitz2-c with
#                     the port's libraries (combination Cc; Pc on top with
#                     the prev build, the previous commit's TED, compiler and
#                     libraries, compared with Cc; its @expect corpus is the
#                     executable of the corpus run with the prev build),
#                     judged by the scripts' expectations; the T sources,
#                     the expectations "corpus"
#                     and the default .xtra come from the clib run of ctest
#                     corpus (a fixture, ctest runs it first).  Needs no CD:
#                     without it the scripts that read it (@source K,
#                     @expect cd) are left out (NOCD in the report)
#   ted_ab_originals  (label originals, preset originals) the original TED
#                     under the original compiler against TED-C under
#                     blitz2-c with the CD's
#                     libraries (TED_AB_COMBOS, the reference first), from
#                     the ref run of ctest corpus_originals; needs the CD and
#                     the reference build of ted.s (fixture
#                     originals_refbuild builds it); the executable of the
#                     port's compiler (Cc) is compared with the original's for
#                     information only (exe_info=1)
# TED_AB_BUDGET: estimated run time (@est) per session; boot and gates come
# on top, TED_AB_TIMEOUT is the session's limit.
set(TED_AB_COMBOS "R5,Cc" CACHE STRING "ted_ab_originals: the combinations, the reference first")
set(ted_ab_combos Cc)
set(ted_ab_prev)
if(PREV_REQUESTED)
	string(APPEND ted_ab_combos ",Pc")
	string(CONCAT ted_ab_prev "ted_prev=${PREV_BLITZ2_DIR}/ted\n"
		"blitz2_prev=${PREV_BLITZ2_DIR}/blitz2\nlibs_prev=${PREV_BLITZ2_DIR}\n"
		"corpus_out_prev=run:corpus/prev/vol/out\n"
		"${PREV_INTENDED_LINES}")
endif()
set(TED_AB_FILTER "" CACHE STRING "ted_ab: only these tests (globs, comma separated)")
# a representative subset (the user's guideline "tests cover the code paths, not every
# combination", round test-runtime of 2026-12-05): subset-skip.txt names the scripts left
# out (the 29-cmp-* ones that only add other programs to the same TED path; its header says
# which stay and why); TED_AB_FULL runs every one, a script named exactly in TED_AB_FILTER
# runs all the same
set(TED_AB_FULL OFF CACHE BOOL "ted_ab, ted_ab_originals: run every script, not the representative subset (subset-skip.txt)")
file(GLOB subset_scripts CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/scripts/*.drv)
set(ted_ab_scripts)
foreach(f IN LISTS subset_scripts)
	get_filename_component(n ${f} NAME_WE)
	list(APPEND ted_ab_scripts ${n})
endforeach()
test_subset_keys(ted_ab_skip_keys ${CMAKE_CURRENT_SOURCE_DIR}/subset-skip.txt)
test_subset_check("a script of ted_ab" ${CMAKE_CURRENT_SOURCE_DIR}/subset-skip.txt
	"${ted_ab_skip_keys}" "${ted_ab_scripts}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/subset-skip.txt)
set(ted_ab_skip)
if(NOT TED_AB_FULL)
	list(JOIN ted_ab_skip_keys "," ted_ab_skip)
endif()
set(TED_AB_TIMEOUT 120 CACHE STRING "ted_ab: time limit of one emulator session (seconds)")
set(TED_AB_BUDGET 60 CACHE STRING "ted_ab: estimated run time per session (seconds)")
# its sessions at the same time: more than the corpus passes (ted_ab is the
# longest test of the preset all; the emulator slots limit it anyway); 1
# where CORPUS_PARALLEL is 1 (no private control socket per session)
if(CORPUS_PARALLEL GREATER 1)
	set(ted_ab_parallel_default 5)
else()
	set(ted_ab_parallel_default 1)
endif()
set(TED_AB_PARALLEL ${ted_ab_parallel_default} CACHE STRING
	"ted_ab: emulator sessions at the same time")
set(work ${CMAKE_CURRENT_BINARY_DIR}/ted_ab)
# the keys both passes share
string(CONCAT common
	"run_dir=${TEST_RUN_DIR}\n"
	"scripts=${CMAKE_CURRENT_SOURCE_DIR}/scripts\nsrc=${CMAKE_CURRENT_SOURCE_DIR}/src\n"
	"filter=${TED_AB_FILTER}\nskip=${ted_ab_skip}\n"
	"corpus_src=${CMAKE_BINARY_DIR}/tests/corpus/src/tests\n"
	"expect_dir=${TED_AB_EXPECT}\n"
	"cd=${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1\n"
	"oracle=${PROJECT_SOURCE_DIR}/tests/data/ted-oracle.sha256\n"
	"fonts=${CMAKE_BINARY_DIR}/programs/ted/fonts\n"
	"teddrive=$<TARGET_FILE:teddrive>\nteddrivetest=$<TARGET_FILE:teddrivetest>\n"
	"tedprobe=$<TARGET_FILE:tedprobe>\nreqtrap=$<TARGET_FILE:reqtrap>\n"
	"inject=$<TARGET_FILE:inject>\n"
	"ted_ref=${CMAKE_BINARY_DIR}/programs/ted/ref/ted\nted_c=$<TARGET_FILE:ted>\n"
	"blitz2_ref=${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2/BLITZ2\n"
	"blitz2_c=$<TARGET_FILE:blitz2>\nparallel=${TED_AB_PARALLEL}\n")
# the combinations of one test stay together in a session (two in
# ted_ab_originals, one or two in ted_ab): TED_AB_BUDGET and TED_AB_TIMEOUT
# are those of two
string(CONCAT text "# ted_ab: generated by tests/ted-ab/CMakeLists.txt\n"
	"work=${work}\nreport=${work}.txt\n${common}"
	"combos=${ted_ab_combos}\n${ted_ab_prev}libs=${BLITZ2_DIR}\n"
	"corpus_out=run:corpus/clib/vol/out\n"
	"timeout=${TED_AB_TIMEOUT}\nbudget=${TED_AB_BUDGET}\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
string(CONCAT orig_text "# ted_ab_originals: generated by tests/ted-ab/CMakeLists.txt\n"
	"work=${work}_originals\nreport=${work}_originals.txt\n${common}"
	"combos=${TED_AB_COMBOS}\n"
	"userlib=${CMAKE_BINARY_DIR}/variants/${BLITZ_DEFAULT_VARIANT}/userlibs/literal/literallib.obj\n"
	"corpus_out=run:corpus_originals/ref/vol/out\nexe_info=1\n"
	"timeout=${TED_AB_TIMEOUT}\nbudget=${TED_AB_BUDGET}\n")
file(GENERATE OUTPUT ${work}_originals.pass CONTENT "${orig_text}")

# ted_ab_lint: the scripts against teddrive's syntax, their directives and
# sources (no emulator); ted_ab: the runs
add_test(NAME ted_ab_lint COMMAND ${TEDAB} lint ${work}.pass)
# the lint of the directive @fixed-orig #NNN PAIR... (runner/tedab.h): lint/fixed
# a correct script (the sample of tests/README.md), lint/fixed-wrong scripts
# broken on purpose, each refused with its message
foreach(dir fixed fixed-wrong)
	file(GENERATE OUTPUT ${work}-lint-${dir}.pass
		CONTENT "${text}scripts=${CMAKE_CURRENT_SOURCE_DIR}/lint/${dir}\n")
endforeach()
add_test(NAME ted_ab_lint_fixed COMMAND ${TEDAB} lint ${work}-lint-fixed.pass)
set_tests_properties(ted_ab_lint_fixed PROPERTIES
	PASS_REGULAR_EXPRESSION "^tedab lint: 1 tests, 0 problems\n$")
add_test(NAME ted_ab_lint_fixed_wrong COMMAND ${TEDAB} lint ${work}-lint-fixed-wrong.pass)
set_tests_properties(ted_ab_lint_fixed_wrong PROPERTIES PASS_REGULAR_EXPRESSION
	"^a-no-pair line 4: @fixed-orig #NNN PAIR[^\n]*\nb-bad-pair line 5: @fixed-orig: Cc-R5 is no compared pair[^\n]*\nc-not-run: @fixed-orig #123 R5-Cc: a combination not in @combos[^\n]*\nd-twice line 5: @fixed-orig: pair R5-Cc named twice\ne-old-name line 4: @fixed is now @fixed-orig \\(@fixed-orig #NNN PAIR\\.\\.\\.\\)\ntedab lint: 0 tests, 5 problems\n$")
# the burst `keys CODE N [QUAL]`: N beyond 12 and a code that is no hex
# number are refused (lint/keys-wrong)
file(GENERATE OUTPUT ${work}-lint-keys-wrong.pass
	CONTENT "${text}scripts=${CMAKE_CURRENT_SOURCE_DIR}/lint/keys-wrong\n")
add_test(NAME ted_ab_lint_keys_wrong COMMAND ${TEDAB} lint ${work}-lint-keys-wrong.pass)
set_tests_properties(ted_ab_lint_keys_wrong PROPERTIES PASS_REGULAR_EXPRESSION
	"^a-keys.drv: line 9: keys: N is 1 to 12\na-keys.drv: line 10: keys: bad number '7x'\ntedab lint: 1 tests, 2 problems\n$")
# a script that reads the corpus run (@expect corpus, @xtra norunerr) is refused
# in a pass without one (corpus_out=-); with the corpus run's directory the
# same scripts are fine
file(GENERATE OUTPUT ${work}-lint-dash.pass CONTENT "${text}scripts=${CMAKE_CURRENT_SOURCE_DIR}/lint/corpus-dash\ncorpus_out=-\n")
file(GENERATE OUTPUT ${work}-lint-dash-ok.pass CONTENT "${text}scripts=${CMAKE_CURRENT_SOURCE_DIR}/lint/corpus-dash\n")
add_test(NAME ted_ab_lint_corpus_dash COMMAND ${TEDAB} lint ${work}-lint-dash.pass)
set_tests_properties(ted_ab_lint_corpus_dash PROPERTIES PASS_REGULAR_EXPRESSION
	"^a-expect: reads the corpus run[^\n]*corpus_out=-\nb-xtra: reads the corpus run[^\n]*corpus_out=-\ntedab lint: 1 tests, 2 problems\n$")
add_test(NAME ted_ab_lint_corpus_dash_ok COMMAND ${TEDAB} lint ${work}-lint-dash-ok.pass)
set_tests_properties(ted_ab_lint_corpus_dash_ok PROPERTIES
	PASS_REGULAR_EXPRESSION "^tedab lint: 3 tests, 0 problems\n$")
# skip= leaves tests out of the selection (the three scripts of lint/corpus-dash, one a
# test: a name, a glob, and a name that the filter names exactly - that one runs all the same)
foreach(v name|skip=a-expect|2 glob|skip=a-*,b-*|1 exact|filter=a-expect\nskip=a-expect|1)
	string(REPLACE "|" ";" v "${v}")
	list(GET v 0 kind)
	list(GET v 1 keys)
	list(GET v 2 count)
	file(GENERATE OUTPUT ${work}-lint-skip-${kind}.pass
		CONTENT "${text}scripts=${CMAKE_CURRENT_SOURCE_DIR}/lint/corpus-dash\n${keys}\n")
	add_test(NAME ted_ab_lint_skip_${kind} COMMAND ${TEDAB} lint ${work}-lint-skip-${kind}.pass)
	set_tests_properties(ted_ab_lint_skip_${kind} PROPERTIES
		PASS_REGULAR_EXPRESSION "^tedab lint: ${count} tests, 0 problems\n$")
endforeach()
# a reader whose input is not there (the corpus run did not run, or another
# BB2C_TEST_RUN): exit status 2 before any session, the message names the
# variable (runner-exit.cmake; the second without a run directory at all)
# (the two tests have a work directory and a pass file each: ctest runs them at the same time)
foreach(v "" _env)
	file(GENERATE OUTPUT ${work}_fixture_missing${v}.pass CONTENT
		"${text}work=${work}_fixture_missing${v}\nreport=${work}_fixture_missing${v}.txt\nfilter=00-start\nrun_dir=${work}_fixture_missing${v}.run\n")
endforeach()
add_test(NAME ted_ab_fixture_missing COMMAND ${CMAKE_COMMAND} "-DCMD=${TEDAB};run;${work}_fixture_missing.pass"
	-DWANT=2 "-DREGEX=tedab run: no fixture data [^\n]*_fixture_missing.run/corpus/clib/vol/out: [^\n]*BB2C_TEST_RUN"
	-DWORK=${work}_fixture_missing -P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
set_tests_properties(ted_ab_fixture_missing PROPERTIES PASS_REGULAR_EXPRESSION "runner-exit: as expected")
add_test(NAME ted_ab_fixture_missing_env COMMAND ${CMAKE_COMMAND} "-DCMD=${TEDAB};run;${work}_fixture_missing_env.pass"
	-DWANT=2 "-DREGEX=tedab run: no fixture data [^\n]*_fixture_missing.env/corpus/clib/vol/out: [^\n]*BB2C_TEST_RUN"
	-DRUN_ENV=${work}_fixture_missing.env
	-DWORK=${work}_fixture_missing_env -P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
set_tests_properties(ted_ab_fixture_missing_env PROPERTIES PASS_REGULAR_EXPRESSION "runner-exit: as expected")
add_test(NAME ted_ab COMMAND ${TEDAB} run ${work}.pass)
math(EXPR limit "3600 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(ted_ab PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	FIXTURES_REQUIRED corpus TIMEOUT ${limit})
# the run directories (tests/corpus/runner/runwork.h, #1020):
# ted_ab_parallel runs the pass of 00-start five times at the same time in
# the same work directory, started 0, 1, 3, 5 and 8 s after each other (a
# runner that emptied the directory under another gave TIMEOUT, NOTRUN or
# "gates FAILED": the runners before #1020 fail it); each must pass.
# ted_ab_min_free:
# too little free space (min_free= more than any disk has) is an error
# before any session (exit status 2, no emulator needed), and the run
# leaves no directory
foreach(t parallel min_free)
	string(CONCAT ptext "${text}work=${work}_${t}\nreport=${work}_${t}.txt\nfilter=00-start\n"
		"corpus_out=-\ncorpus_out_prev=-\n")
	if(t STREQUAL "min_free")
		string(APPEND ptext "min_free=1000000000000\n")
	endif()
	file(GENERATE OUTPUT ${work}_${t}.pass CONTENT "${ptext}")
endforeach()
add_test(NAME ted_ab_parallel COMMAND ${CMAKE_COMMAND} "-DCMD=${TEDAB};run;${work}_parallel.pass"
	-DWANT=0 "-DDELAYS=0;1;3;5;8" -DLOG=${work}_parallel
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/parallel-runs.cmake)
# five sessions, one after the other if the emulator slots are taken
math(EXPR limit "${TED_AB_TIMEOUT} * 5 + 120 + 5 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(ted_ab_parallel PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	TIMEOUT ${limit}
	PASS_REGULAR_EXPRESSION "parallel-runs: [0-9]+ runs, each as alone")
add_test(NAME ted_ab_min_free COMMAND ${CMAKE_COMMAND} "-DCMD=${TEDAB};run;${work}_min_free.pass"
	-DWANT=2 "-DREGEX=tedab run: no space left in [^\n]*/ted_ab_min_free \\(" -DWORK=${work}_min_free
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
set_tests_properties(ted_ab_min_free PROPERTIES PASS_REGULAR_EXPRESSION "runner-exit: as expected")
add_test(NAME ted_ab_originals COMMAND ${TEDAB} run ${work}_originals.pass)
set_tests_properties(ted_ab_originals PROPERTIES LABELS originals SKIP_RETURN_CODE 77
	FIXTURES_REQUIRED "corpus_originals;originals_refbuild" TIMEOUT ${limit})
