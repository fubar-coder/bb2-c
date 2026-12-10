# The corpus: blitz2-c against the original blitz2 2.10 (the compiler of
# the CD, docs/v2.10) in Amiberry, with the original and the C libraries
# (TODO.md item 9).
#   amiga/    the m68k programs of the runs: tedstub (blitz2:ted for batch
#             compiles), reqtrap / reqclose (requesters of the compiled
#             programs), reqclosetest (the gate of the requester tests),
#             rcput (rc=N in the session scripts on Kickstart 1.x)
#   tests*/   the test programs (text); tokenised here with tedsrc tok (the TED
#             core), which also refuses lines TED would cut
#   expect/   the expected data, one directory per pass (tools/lib/corpusexpect:
#             NAME.out, NAME.serial; for a program a fix makes differ from
#             the original the pairs NAME.orig.EXT / NAME.fixed-N.EXT;
#             targets corpus-expect-record and corpus-expect-update)
#   runner/   corpusrun (host side): the passes, see runner/README.md
add_subdirectory(amiga)

# --------------------------------------------------------- the sources
set(CORPUS_SRC ${CMAKE_CURRENT_BINARY_DIR}/src)
set(TED_TOKENS ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt)
set(corpus_tokenised)
foreach(dir tests tests-runerr tests-req tests-serial)
	file(GLOB bas CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${dir}/*.bas)
	set(corpus_${dir})
	foreach(b IN LISTS bas)
		get_filename_component(name ${b} NAME_WE)
		set(out ${CORPUS_SRC}/${dir}/${name}.bb2)
		add_custom_command(OUTPUT ${out}
			COMMAND ${CMAKE_COMMAND} -E make_directory ${CORPUS_SRC}/${dir}
			COMMAND ${TEDSRC} tok ${TED_TOKENS} ${b} ${out}
			DEPENDS ${b} ${TED_TOKENS} ${TEDSRC} host_tools
			COMMENT "Tokenising ${dir}/${name}.bas"
			VERBATIM)
		list(APPEND corpus_${dir} ${out})
		list(APPEND corpus_tokenised ${out})
	endforeach()
endforeach()
add_custom_target(corpus_sources ALL DEPENDS ${corpus_tokenised})

# ------------------------------------------------------------ the data
# The files the programs load (sounds, modules): data/NAME.spec -> data/NAME
# in the build directory (mktestdata), staged by the passes corpus and
# corpus_runerr as CORPUS:data/NAME (corpus_pass DATA).  Every
# CORPUS:data/NAME a source names has its description and every
# description is used (check-data.cmake, at configure time).
include(${CMAKE_CURRENT_SOURCE_DIR}/check-data.cmake)
corpus_data_check(${CMAKE_CURRENT_SOURCE_DIR})
set(CORPUS_DATA ${CMAKE_CURRENT_BINARY_DIR}/data)
set(corpus_data_files)
file(GLOB specs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/*.spec)
foreach(spec IN LISTS specs)
	get_filename_component(name ${spec} NAME)
	string(REGEX REPLACE "\\.spec$" "" name "${name}")
	set(out ${CORPUS_DATA}/${name})
	add_custom_command(OUTPUT ${out}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${CORPUS_DATA}
		COMMAND ${MKTESTDATA} ${spec} ${out}
		DEPENDS ${spec} ${MKTESTDATA} host_tools
		COMMENT "Generating corpus data ${name}"
		VERBATIM)
	list(APPEND corpus_data_files ${out})
endforeach()
add_custom_target(corpus_data ALL DEPENDS ${corpus_data_files})
add_dependencies(corpus_sources corpus_data)
# the check with fake trees: a source naming a file without a description,
# a description no source names, and a tree where both agree
foreach(t source spec ok)
	if(t STREQUAL "ok")
		set(test corpus_data_ok)
	else()
		set(test corpus_data_broken_${t})
	endif()
	add_test(NAME ${test} COMMAND ${CMAKE_COMMAND}
		-DROOT=${CMAKE_CURRENT_SOURCE_DIR}/selftest/data-${t}
		-P ${CMAKE_CURRENT_SOURCE_DIR}/check-data.cmake)
endforeach()
set_tests_properties(corpus_data_broken_source PROPERTIES
	PASS_REGULAR_EXPRESSION "t1_missing\\.bas:[ \n]+CORPUS:data/missing\\.med[ \n]+has[ \n]+no[ \n]+description"
	FAIL_REGULAR_EXPRESSION "used\\.8svx")
set_tests_properties(corpus_data_broken_spec PROPERTIES
	PASS_REGULAR_EXPRESSION "unused\\.8svx\\.spec:[ \n]+no[ \n]+corpus[ \n]+source[ \n]+names[ \n]+CORPUS:data/unused\\.8svx")
set_tests_properties(corpus_data_ok PROPERTIES
	PASS_REGULAR_EXPRESSION "the sources of [^\n]*data-ok and their data agree")
# for the equivalence of blitz2-ab3 (tests/ab3)
set_property(GLOBAL PROPERTY CORPUS_SOURCES ${corpus_tokenised})

# ---------------------------------------------------------- the passes
# Every pass runs twice, as two ctest tests with their own pass files:
#
#   NAME           (ctest --preset all, also without the CD) the
#                  configurations clib = blitz2-c with the C
#                  libraries of this build and, with a prev build (BLITZ2_PREV,
#                  cmake/prev.cmake), prev = the compiler and libraries of the
#                  previous commit (its executable must be the one clib
#                  writes: a result the commit changed shows here).  The
#                  output of every configuration must be the committed expected
#                  output (expect/PASS/NAME.out, with the serial tests
#                  NAME.serial: the bytes sent over the serial port).
#   NAME_originals (label originals, ctest --preset originals; needs the CD)
#                  the comparison with the original: ref = the original
#                  compiler (2.10, BLITZ2/BLITZ2 of the CD) with the CD's
#                  libraries, port = blitz2-c with the CD's libraries
#                  (its executable is compared with ref's for information
#                  only), orig-clib = the original
#                  compiler with the C libraries of this build (are they
#                  compatible with the original compiler?).  The output of
#                  all three must be the expected data that applies to
#                  them: for a program a fix makes differ from the original
#                  (the pair NAME.orig.out / NAME.fixed-N.out) ref the
#                  [orig] file, port and orig-clib either, while clib and
#                  prev in NAME the [fixed #N] one.  Skipped without the
#                  CD.
#
# CORPUS_PARALLEL: emulator sessions at the same time (Amiberry's
# control channel is a socket in a private XDG_RUNTIME_DIR only on Linux;
# Windows: numbered named pipes, macOS: a fixed socket under /tmp - 1
# there).
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
	set(parallel_default 3)
else()
	set(parallel_default 1)
endif()
set(CORPUS_PARALLEL ${parallel_default} CACHE STRING
	"corpus: emulator sessions at the same time")
set(CORPUS_TIMEOUT 300 CACHE STRING "corpus: time limit of one emulator session (seconds)")
set(CD_BLITZ2 ${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2)
set(REF_BLITZ2 ${CD_BLITZ2}/BLITZ2)
# the committed expected data, one directory per pass
set(CORPUS_EXPECT ${CMAKE_CURRENT_SOURCE_DIR}/expect)

# CORPUS_UNJUDGED: the programs a pass does not judge in one configuration,
# each entry PASS:CONFIG:NAME|REASON (PASS the ctest name, CONFIG the tag, NAME
# the source; no ';' and no brackets in REASON).  For a combination of an
# unfixed original bug and a fix that no expected file of the program can
# describe (the expect forms allow one fix per program, tests/README.md
# "Corpus"); the pass reports "not judged" and REASON and judges the
# program's other configurations.  An entry naming no pass is an error of
# the configure step (check-unjudged.cmake),
# one naming no configuration or program of the pass an error of the pass
# (exit status 2), one whose output is as expected again is STALE (the pass
# fails, corpus.h unjudged=)
set(CORPUS_UNJUDGED
	"corpus_originals:port:t01_int|the port's compiler with the CD's libraries: a Mod by a negative divisor through the CD's modlib (100000 Mod -7 is 5, #1197 fixed in the C libraries) and Quick Mod 1.5 (the compiler, #1216): neither t01_int.orig.out nor t01_int.fixed-1216.out"
	"corpus_originals:orig-clib:t01_int|the original compiler with the C libraries: Quick Mod 1 (the original's rule) and the C modlib's floor Mod (#1197), 100000 Mod -7 is -2: neither t01_int.orig.out nor t01_int.fixed-1216.out"
	"corpus_runerr_originals:port:t01_int|the port's compiler with the CD's libraries: the Long division by 0 does not trap (the CD's library gives a value, #200, fixed in the C libraries), a Mod by a negative divisor through the CD's modlib (100000 Mod -7 is 5, #1197 fixed in the C libraries) and Quick Mod gives 1.5 (the compiler, #1216): neither t01_int.orig.out nor t01_int.fixed-200.out"
	"corpus_originals:port:t05_proc|the port's compiler with the CD's libraries: fact{10} saturates at the Quick destination (type-system-rework, #1235) and the CD's Print shows $7FFFFFFF as 32767. - neither t05_proc.orig.out nor t05_proc.fixed-199.out"
	"corpus_originals:orig-clib:t05_proc|the original compiler with the C libraries: fact{10} wraps in 16.16 (the original's rule) and the C lmullib is fixed (#199), 24320 - neither t05_proc.orig.out nor t05_proc.fixed-199.out"
	"corpus_runerr_originals:port:t05_proc|the port's compiler with the CD's libraries: fact{10} saturates at the Quick destination (type-system-rework, #1235) and the CD's Print shows $7FFFFFFF as 32767. - neither t05_proc.orig.out nor t05_proc.fixed-199.out"
	"corpus_runerr_originals:orig-clib:t05_proc|the original compiler with the C libraries: fact{10} wraps in 16.16 (the original's rule) and the C lmullib is fixed (#199), 24320 - neither t05_proc.orig.out nor t05_proc.fixed-199.out"
	"corpus_originals:port:t40_print|the port's compiler with the CD's libraries: the port reads 9E+18 as its value (#1294) and the CD's Print shows a whole Quick with a point (#234): neither t40_print.orig.out nor t40_print.fixed-234.out"
	"corpus_originals:orig-clib:t40_print|the original compiler with the C libraries: the original reads 9E+18 as the largest Float (#1294) and the C Print shows a whole Quick without a point (#234): neither t40_print.orig.out nor t40_print.fixed-234.out"
	"corpus_runerr_originals:port:t40_print|the port's compiler with the CD's libraries: the port reads 9E+18 as its value (#1294) and the CD's Print shows a whole Quick with a point (#234): neither t40_print.orig.out nor t40_print.fixed-234.out"
	"corpus_runerr_originals:orig-clib:t40_print|the original compiler with the C libraries: the original reads 9E+18 as the largest Float (#1294) and the C Print shows a whole Quick without a point (#234): neither t40_print.orig.out nor t40_print.fixed-234.out")

# corpus_pass(NAME [RUNTIME_ERRORS] [SERIAL] LAUNCHER TARGET [GATE TARGET]
#             [FIXTURE] SOURCES FILES... [DATA FILES...]): the pass files +
#             ctest
#   RUNTIME_ERRORS  runtime error checking on (else off)
#   SERIAL          a remote end on the host for the serial port
#                   (runner/serial.h)
#   LAUNCHER        the program that starts every test program (reqtrap or
#                   reqclose: they answer the programs' requesters)
#   GATE            run first; the programs only if it returns 0
#   FIXTURE         other tests read the pass's results: the passing run is
#                   published as the fixture NAME / NAME_originals of the
#                   run directory (tests/corpus/runner/rundir.h), and a
#                   cleanup test removes it after its last reader
#   DATA            generated files staged as CORPUS:data/NAME (the data
#                   the programs load, above)
function(corpus_pass name)
	cmake_parse_arguments(PARSE_ARGV 1 arg "RUNTIME_ERRORS;SERIAL;FIXTURE"
		"LAUNCHER;GATE" "SOURCES;DATA")
	set(runtime_errors off)
	set(serial off)
	if(arg_RUNTIME_ERRORS)
		set(runtime_errors on)
	endif()
	if(arg_SERIAL)
		set(serial on)
	endif()
	foreach(kind all originals)
		if(kind STREQUAL "all")
			set(test ${name})
			set(configs 1)
		else()
			set(test ${name}_originals)
			set(configs 3)
		endif()
		set(work ${CMAKE_CURRENT_BINARY_DIR}/${test})
		set(text "# ${test}: generated by tests/corpus/CMakeLists.txt\n")
		string(APPEND text "test=${test}\n")
		if(arg_FIXTURE)
			string(APPEND text "publish=${test}\nrun_dir=${TEST_RUN_DIR}\n")
		endif()
		string(APPEND text "work=${work}\nreport=${work}.txt\nruntime_errors=${runtime_errors}\n"
			"serial=${serial}\ntimeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\n"
			"ted=$<TARGET_FILE:tedstub>\nlauncher=$<TARGET_FILE:${arg_LAUNCHER}>\n")
		# blitz2:defaultdbug only in the originals runs (as the original
		# installation has it): the programs are executables (CREATE
		# EXECUTABLE), which never contain the module, also not with runtime
		# error checking (runerrlib + rundebuglib), so all names none
		if(NOT kind STREQUAL "all")
			string(APPEND text "defaultdbug=${CD_BLITZ2}/DEFAULTDBUG\n")
		endif()
		if(arg_GATE)
			string(APPEND text "gate=$<TARGET_FILE:${arg_GATE}>\n")
		endif()
		if(kind STREQUAL "all")
			# the first configuration is judged against the expected files
			# like the others (corpus.h config=, expect_dir=)
			string(APPEND text
				"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n")
			if(PREV_REQUESTED)
				string(APPEND text
					"config=prev|exe:clib|${PREV_BLITZ2_DIR}/blitz2|${PREV_BLITZ2_DIR}/deflibs|"
					"${PREV_BLITZ2_DIR}/acidlibs\n")
				string(APPEND text "${PREV_INTENDED_LINES}${PREV_SIZE_LINES}")
				set(configs 2)
			endif()
		else()
			string(APPEND text
				"config=ref|ref|${REF_BLITZ2}|${CD_BLITZ2}/DEFLIBS|${CD_BLITZ2}/ACIDLIBS\n"
				"config=port|exeinfo|$<TARGET_FILE:blitz2>|${CD_BLITZ2}/DEFLIBS|${CD_BLITZ2}/ACIDLIBS\n"
				"config=orig-clib|output|${REF_BLITZ2}|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n")
		endif()
		# the expected data (expect/PASS): every configuration's output must
		# be the file that applies to it (targets corpus-expect-record and
		# corpus-expect-update)
		string(APPEND text "expect_dir=${CORPUS_EXPECT}/${name}\n")
		foreach(u IN LISTS CORPUS_UNJUDGED)
			if(u MATCHES "^${test}:")
				string(APPEND text "unjudged=${u}\n")
			endif()
		endforeach()
		foreach(f IN LISTS arg_DATA)
			get_filename_component(n ${f} NAME)
			string(APPEND text "file=data/${n}|${f}\n")
		endforeach()
		foreach(s IN LISTS arg_SOURCES)
			string(APPEND text "source=${s}\n")
		endforeach()
		file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
		set(passfile_${kind} ${work}.pass)
		add_test(NAME ${test} COMMAND ${CORPUSRUN} pass ${work}.pass)
		set_property(GLOBAL APPEND PROPERTY CORPUS_PASS_TESTS ${test})
		# one session per configuration, one after the other if there are not
		# enough emulator slots free, each maybe waiting for one
		math(EXPR limit "${CORPUS_TIMEOUT} * ${configs} + 120 + ${configs} * ${EMULATION_QUEUE_WAIT}")
		if(kind STREQUAL "all")
			set_property(GLOBAL APPEND PROPERTY CORPUS_PASSES ${work}.pass)
			set_tests_properties(${test} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
				TIMEOUT ${limit})
		else()
			set_tests_properties(${test} PROPERTIES LABELS originals SKIP_RETURN_CODE 77
				TIMEOUT ${limit})
		endif()
	endforeach()
	# the targets corpus-expect-update and corpus-expect-record: the pass,
	# its pass files
	set_property(GLOBAL APPEND PROPERTY CORPUS_EXPECT_PASSES
		"${name}|${passfile_all}|${passfile_originals}")
endfunction()

# without runtime error checking: the programs of tests/
corpus_pass(corpus FIXTURE LAUNCHER reqtrap SOURCES ${corpus_tests} DATA ${corpus_data_files})
# the TED A/B tests (tests/ted-ab) use its executables and defaults.xtra:
# ted_ab those of the clib run (fixture corpus), ted_ab_originals those of
# the ref run (fixture corpus_originals); the passing run is published in
# the run directory, the cleanup removes it after the last reader
set_tests_properties(corpus PROPERTIES FIXTURES_SETUP corpus)
set_tests_properties(corpus_originals PROPERTIES FIXTURES_SETUP corpus_originals)
foreach(fx corpus corpus_originals)
	if(fx STREQUAL "corpus")
		set(fx_label emulator)
	else()
		set(fx_label originals)
	endif()
	add_test(NAME ${fx}_cleanup COMMAND ${CORPUSRUN} drop --run-dir ${TEST_RUN_DIR} ${fx})
	set_tests_properties(${fx}_cleanup PROPERTIES FIXTURES_CLEANUP ${fx} LABELS ${fx_label})
endforeach()
# with runtime error checking: tests/ and the programs that trigger runtime
# errors on purpose (tests-runerr/, they would crash without the checks)
corpus_pass(corpus_runerr RUNTIME_ERRORS LAUNCHER reqtrap
	SOURCES ${corpus_tests} ${corpus_tests-runerr} DATA ${corpus_data_files})
# requester tests: programs that call blocking requesters run through
# reqclose (the programs say in ENV:REQCLOSE what to answer), behind the
# gate reqclosetest (if the closer does not work, they would block)
corpus_pass(corpus_req RUNTIME_ERRORS LAUNCHER reqclose GATE reqclosetest
	SOURCES ${corpus_tests-req})
# serial tests: the programs talk to a remote end on the host over the
# emulated serial port (runner/serial.h); the bytes they send over it are
# compared as well - without and with runtime error checking, and the
# reference must send the same in both
corpus_pass(corpus_serial SERIAL LAUNCHER reqtrap SOURCES ${corpus_tests-serial})
corpus_pass(corpus_serial_runerr RUNTIME_ERRORS SERIAL LAUNCHER reqtrap
	SOURCES ${corpus_tests-serial})
# an entry of CORPUS_UNJUDGED names one of the passes above
# (check-unjudged.cmake).  corpus_unjudged_check_broken: an entry of a pass
# that does not exist must fail the check
include(${CMAKE_CURRENT_SOURCE_DIR}/check-unjudged.cmake)
get_property(corpus_pass_tests GLOBAL PROPERTY CORPUS_PASS_TESTS)
corpus_check_unjudged("${CORPUS_UNJUDGED}" "${corpus_pass_tests}")
add_test(NAME corpus_unjudged_check COMMAND ${CMAKE_COMMAND}
	"-DENTRIES=corpus_x:port:t01_int|r;corpus_y_originals:ref:t02_float|s"
	"-DPASSES=corpus_x;corpus_y_originals"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/check-unjudged.cmake)
set_tests_properties(corpus_unjudged_check PROPERTIES
	PASS_REGULAR_EXPRESSION "check-unjudged: every entry names a pass")
add_test(NAME corpus_unjudged_check_broken COMMAND ${CMAKE_COMMAND}
	"-DENTRIES=corpus_x:port:t01_int|r;corpus_runer_originals:port:t01_int|s"
	"-DPASSES=corpus_x;corpus_runerr_originals"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/check-unjudged.cmake)
set_tests_properties(corpus_unjudged_check_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "CORPUS_UNJUDGED: corpus_runer_originals:port:t01_int\\|s: no corpus pass[ \n]+corpus_runer_originals"
	FAIL_REGULAR_EXPRESSION "every entry names a pass")
# the reference sends the same with and without runtime error checking: both
# passes judge its serial bytes against their committed NAME.serial, so the
# committed files of the two passes must be equal.  The twin compares a file
# that differs (the program's output): the check must fail on it
file(GLOB serial_files RELATIVE ${CORPUS_EXPECT}/corpus_serial CONFIGURE_DEPENDS
	${CORPUS_EXPECT}/corpus_serial/*.serial)
foreach(f IN LISTS serial_files)
	add_test(NAME corpus_serial_expect_same_${f} COMMAND ${CMAKE_COMMAND} -E compare_files
		${CORPUS_EXPECT}/corpus_serial/${f} ${CORPUS_EXPECT}/corpus_serial_runerr/${f})
endforeach()
add_test(NAME corpus_serial_expect_same_broken COMMAND ${CMAKE_COMMAND} -E compare_files
	${CORPUS_EXPECT}/corpus_serial/t64_serialrx.serial
	${CORPUS_EXPECT}/corpus_serial_runerr/t64_serialrx.out)
set_tests_properties(corpus_serial_expect_same_broken PROPERTIES WILL_FAIL TRUE)

# The expression matrix (OpenSpec change expression-type-matrix,
# tools/exprmatrix): its description tests-exprmatrix/matrix.txt and the
# measured values tests-exprmatrix/measured.tsv; the target
# expr-matrix-update writes its tests (tests of the BASIC test model in
# tests/bug-orig: exprmatrix/, compiler/compiler-expr-*,
# regression/compiler-expr-refused-*; the AmiBlitz3 tests in
# tests/ab3/model/exprmatrix) and tests-exprmatrix/left-out.txt; the host
# test exprmatrix_committed compares them with a fresh generation.
set(exprmatrix_dir ${CMAKE_CURRENT_SOURCE_DIR}/tests-exprmatrix)
add_custom_target(expr-matrix-update
	COMMAND ${EXPRMATRIX} expect ${exprmatrix_dir}/matrix.txt ${exprmatrix_dir}/measured.tsv
		-o ${PROJECT_SOURCE_DIR}
	DEPENDS host_tools
	USES_TERMINAL
	COMMENT "The expression matrix's tests from tests/corpus/tests-exprmatrix -> the source tree"
	VERBATIM)

# The expected data (expect/PASS) are written by two targets (not ALL, not
# tests; reviewed with git diff tests/corpus/expect; tests/README.md,
# "Corpus"):
#   corpus-expect-record  from the original (record.cmake): every pass's ref
#       twice (corpusrun pass --observe ref, the second with a Stack 16384
#       bytes larger: another memory layout), accepted by results
#       corpus-accept only if both agree ("test not deterministic" names the
#       program, its files stay); writes NAME.out / NAME.serial, or the
#       [orig] file of a pair (the [fixed #N] file stays).  Needs Amiberry
#       and the CD.
#       CORPUS_RECORD_FILTER: only these passes or programs (PASS or
#       PASS:NAME, separated by ,).
#   corpus-expect-update  from the port (update.cmake): clib's outputs; a
#       changed unqualified file is refused unless CORPUS_UPDATE_FIX names
#       the program (PASS:NAME#N, separated by ,: it becomes the pair
#       NAME.orig.EXT / NAME.fixed-N.EXT).
get_property(expect_passes GLOBAL PROPERTY CORPUS_EXPECT_PASSES)
list(JOIN expect_passes "\n" expect_passes)
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/corpus-expect.list CONTENT "${expect_passes}\n")
set(CORPUS_UPDATE_FIX "" CACHE STRING
	"corpus-expect-update: programs a fix makes differ from the original (PASS:NAME#N, separated by ,)")
set(CORPUS_RECORD_FILTER "" CACHE STRING
	"corpus-expect-record: only these passes or programs (PASS or PASS:NAME, separated by ,; empty: all)")
set(CORPUS_RECORD_PARALLEL 2 CACHE STRING
	"corpus-expect-record: passes recorded at the same time (two emulator sessions each)")
set(what "")
if(CORPUS_UPDATE_FIX)
	set(what " (FIX ${CORPUS_UPDATE_FIX})")
endif()
add_custom_target(corpus-expect-update
	COMMAND ${CMAKE_COMMAND} -E env AMIGA_EMULATION_OWNER=${CMAKE_BINARY_DIR}
		${CMAKE_COMMAND} -DCORPUSRUN=${CORPUSRUN} -DLIST=${CMAKE_CURRENT_BINARY_DIR}/corpus-expect.list
		"-DFIX=${CORPUS_UPDATE_FIX}" -P ${CMAKE_CURRENT_SOURCE_DIR}/update.cmake
	DEPENDS blitz2 acidlibs deflibs tedstub reqtrap reqclose reqclosetest corpus_sources
		host_tools
	USES_TERMINAL
	COMMENT "The corpus through the port's blitz2 and C libraries -> tests/corpus/expect${what}"
	VERBATIM)
set(what "")
if(CORPUS_RECORD_FILTER)
	set(what " (filter ${CORPUS_RECORD_FILTER})")
endif()
add_custom_target(corpus-expect-record
	COMMAND ${CMAKE_COMMAND} -E env AMIGA_EMULATION_OWNER=${CMAKE_BINARY_DIR}
		${CMAKE_COMMAND} -DLIST=${CMAKE_CURRENT_BINARY_DIR}/corpus-expect.list
		-DEXPECT=${CORPUS_EXPECT} -DRESULTS=${RESULTS} -DCORPUSRUN=${CORPUSRUN}
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/corpus-expect-record "-DFILTER=${CORPUS_RECORD_FILTER}"
		-DPARALLEL=${CORPUS_RECORD_PARALLEL} -P ${CMAKE_CURRENT_SOURCE_DIR}/record.cmake
	DEPENDS tedstub reqtrap reqclose reqclosetest corpus_sources host_tools
	USES_TERMINAL
	COMMENT "The corpus through the original (two runs each) -> tests/corpus/expect${what}"
	VERBATIM)
# the orchestration of the record with fake runs (no emulator): a program
# written, one not deterministic refused with its file unchanged, a pair's
# [orig] files written and its [fixed #N] files kept, a program the filter
# leaves out untouched, a failed run fails the target
add_test(NAME corpus_record_target COMMAND ${CMAKE_COMMAND} -DRESULTS=${RESULTS}
	-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/record.cmake
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/corpus_record_target
	-P ${CMAKE_CURRENT_SOURCE_DIR}/selftest/record-target.cmake)
set_tests_properties(corpus_record_target PROPERTIES
	PASS_REGULAR_EXPRESSION "record-target: all runs as expected")
# the update on a pass of t01_int whose expected output is wrong (in the
# build directory): refused without FIX, the pair with it
set(work ${CMAKE_CURRENT_BINARY_DIR}/corpus_update_fix)
string(CONCAT text "# corpus_update_fix: generated by tests/corpus/CMakeLists.txt\n"
	"test=corpus_update_fix\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=1\nted=$<TARGET_FILE:tedstub>\n"
	"launcher=$<TARGET_FILE:reqtrap>\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"expect_dir=${work}/expect/corpus\nsource=${CORPUS_SRC}/tests/t01_int.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME corpus_update_fix COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass
	-DDIR=${work}/expect/corpus -DWRONG=${CMAKE_CURRENT_SOURCE_DIR}/selftest/wrong/t01_int.out
	-DRIGHT=${CORPUS_EXPECT}/corpus/t01_int.fixed-1216.out
	-P ${CMAKE_CURRENT_SOURCE_DIR}/selftest/update-check.cmake)
math(EXPR limit "${CORPUS_TIMEOUT} * 3 + 120 + 3 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(corpus_update_fix PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	TIMEOUT ${limit} PASS_REGULAR_EXPRESSION "update-check: all updates as expected")
# the run directories (runner/runwork.h, #1020): corpus_parallel runs one
# pass five times at the same time in the same work directory, started 0,
# 1, 2, 2.5 and 3 s after each other (a runner that emptied the directory
# under another gave a wrong verdict: the runners before #1020 fail it);
# each must pass.  corpus_min_free: a work directory with too
# little free space (min_free= more than any disk has) is an error before
# any session (exit status 2, no emulator needed), and the run leaves no
# directory
set(work ${CMAKE_CURRENT_BINARY_DIR}/corpus_parallel)
string(CONCAT text "# corpus_parallel: generated by tests/corpus/CMakeLists.txt\n"
	"test=corpus_parallel\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=1\nted=$<TARGET_FILE:tedstub>\n"
	"launcher=$<TARGET_FILE:reqtrap>\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"expect_dir=${CORPUS_EXPECT}/corpus\nsource=${CORPUS_SRC}/tests/t01_int.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME corpus_parallel COMMAND ${CMAKE_COMMAND} "-DCMD=${CORPUSRUN};pass;${work}.pass"
	-DWANT=0 "-DDELAYS=0;1;2;2.5;3" -DLOG=${work}
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/parallel-runs.cmake)
# five sessions, one after the other if the emulator slots are taken
math(EXPR limit "${CORPUS_TIMEOUT} * 5 + 120 + 5 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(corpus_parallel PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	TIMEOUT ${limit} PASS_REGULAR_EXPRESSION "parallel-runs: [0-9]+ runs, each as alone")
set(work ${CMAKE_CURRENT_BINARY_DIR}/corpus_min_free)
string(REPLACE "corpus_parallel" "corpus_min_free" mtext "${text}")
file(GENERATE OUTPUT ${work}.pass CONTENT "${mtext}min_free=1000000000000\n")
add_test(NAME corpus_min_free COMMAND ${CMAKE_COMMAND} "-DCMD=${CORPUSRUN};pass;${work}.pass"
	-DWANT=2 "-DREGEX=corpus: no space left in [^\n]*/corpus_min_free \\(" -DWORK=${work}
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
set_tests_properties(corpus_min_free PROPERTIES
	PASS_REGULAR_EXPRESSION "runner-exit: as expected")
# corpus_no_amiberry: a PATH without Amiberry is a skipped run (exit status
# 77, the message names Amiberry), not a session that "exited early" (exit
# status 2); no emulator needed, and the run leaves no directory.  The
# same with a runner that must fail: the status 2 does not match (the test
# corpus_no_amiberry_broken expects the failure of the check, WANT=2).
# each variant has a work directory, a PATH directory and a pass file of its own: ctest runs
# the two at the same time, and one that shared them saw the other's run directory
# (the check for none left) or removed the PATH directory under it
foreach(variant "" _broken)
	set(work ${CMAKE_CURRENT_BINARY_DIR}/corpus_no_amiberry${variant})
	string(REPLACE "corpus_parallel" "corpus_no_amiberry${variant}" ntext "${text}")
	file(GENERATE OUTPUT ${work}.pass CONTENT "${ntext}")
	if(variant STREQUAL "")
		set(want 77)
	else()
		set(want 2)
	endif()
	add_test(NAME corpus_no_amiberry${variant} COMMAND ${CMAKE_COMMAND}
		"-DCMD=${CORPUSRUN};pass;${work}.pass" -DWANT=${want} "-DREGEX=amiberry not found in PATH"
		-DWORK=${work} -DPATH_DIR=${work}-path
		-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
endforeach()
set_tests_properties(corpus_no_amiberry PROPERTIES
	PASS_REGULAR_EXPRESSION "runner-exit: as expected")
set_tests_properties(corpus_no_amiberry_broken PROPERTIES WILL_FAIL TRUE)

# --------------------------------------------- the CD (corpusrun cd, runner/)
# Every .bb2/.bb of the CD compiled (not run) as bb2's bb2corpus did: with
# the sources' .xtra, assigns to directories of the CD, in the directory of
# a relative INCLUDE.  The reference (target blitz2-cd-reference, not ALL:
# needs the CD and Amiberry) is the original blitz2 2.10, its table goes
# to tests/data/blitz2-cd.tsv; ctest corpus_cd compiles with blitz2-c and
# compares (result, error line and message, size, hash with the trap
# blocks zeroed).  CORPUS_CD_TIMEOUT: one session (all remaining jobs of a
# worker; the next session goes on).
set(CORPUS_CD_TIMEOUT 120 CACHE STRING "corpus_cd: time limit of one emulator session (seconds)")
set(CD_DIR ${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1)
set(CD_TABLE ${PROJECT_SOURCE_DIR}/tests/data/blitz2-cd.tsv)

# cd_pass(NAME BLITZ2 OUTPUT [REFERENCE]): the pass file
function(cd_pass name blitz2 output)
	set(work ${CMAKE_CURRENT_BINARY_DIR}/${name})
	set(text "# ${name}: generated by tests/corpus/CMakeLists.txt\n")
	string(APPEND text "work=${work}\noutput=${output}\ncd=${CD_DIR}\n"
		"tokens=${TED_TOKENS}\nblitz2=${blitz2}\n"
		"deflibs=${CD_BLITZ2}/DEFLIBS\nacidlibs=${CD_BLITZ2}/ACIDLIBS\n"
		"defaultdbug=${CD_BLITZ2}/DEFAULTDBUG\nted=$<TARGET_FILE:tedstub>\n"
		"timeout=${CORPUS_CD_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\n")
	# volumes the .xtra residents and the INCLUDEs use (bb2corpus ASSIGNS);
	# blitz2: is the compiler directory, then the CD's
	foreach(a blitz2|BLITZ2 blitzlibs|EXTRAS/BLITZLIBS blitzlibs|BUM10A/BLITZLIBS
			libincs|EXTRAS/BLITZLIBS blitzincs|EXTRAS/BLITZLIBS
			includes|BUI5/MAKEFILE/INCLUDES)
		string(APPEND text "assign=${a}\n")
	endforeach()
	if(ARGN)
		string(APPEND text "reference=${ARGN}\nreport=${work}.txt\n")
	endif()
	string(APPEND text "${CD_PASS_EXTRA}")
	file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
endfunction()

cd_pass(cd-reference ${REF_BLITZ2} ${CMAKE_CURRENT_BINARY_DIR}/cd-reference.tsv)
add_custom_target(blitz2-cd-reference
	COMMAND ${CORPUSRUN} cd ${CMAKE_CURRENT_BINARY_DIR}/cd-reference.pass
	COMMAND ${RESULTS} cd-reference ${CMAKE_CURRENT_BINARY_DIR}/cd-reference.tsv ${CD_TABLE} ${CD_TABLE}
	DEPENDS tedstub host_tools
	USES_TERMINAL
	COMMENT "The CD through the original blitz2 2.10 -> tests/data/blitz2-cd.tsv (note rows kept)"
	VERBATIM)

# ctest blitz2_cd_reference (label originals, preset originals): the same
# run of the original, the table made from it must be the committed one
# (cd-reference-check.cmake); the check with broken input: a fresh run
# with another hash than the table (no emulator), and the same one passes
set(cd_check ${CMAKE_CURRENT_SOURCE_DIR}/cd-reference-check.cmake)
add_test(NAME blitz2_cd_reference COMMAND ${CMAKE_COMMAND} -DCORPUSRUN=${CORPUSRUN}
	-DRESULTS=${RESULTS} -DPASS=${CMAKE_CURRENT_BINARY_DIR}/cd-reference.pass
	-DFRESH=${CMAKE_CURRENT_BINARY_DIR}/cd-reference.tsv -DTABLE=${CD_TABLE}
	-DOUT=${CMAKE_CURRENT_BINARY_DIR}/cd-reference-check.tsv -P ${cd_check})
math(EXPR limit "3600 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(blitz2_cd_reference PROPERTIES LABELS originals SKIP_RETURN_CODE 77
	TIMEOUT ${limit})
foreach(t same|cd-table.tsv wrong|cd-fresh-wrong.tsv)
	string(REPLACE "|" ";" t "${t}")
	list(GET t 0 name)
	list(GET t 1 fresh)
	add_test(NAME blitz2_cd_reference_check_${name} COMMAND ${CMAKE_COMMAND} -DNO_RUN=ON
		-DRESULTS=${RESULTS} -DFRESH=${CMAKE_CURRENT_SOURCE_DIR}/selftest/${fresh}
		-DTABLE=${CMAKE_CURRENT_SOURCE_DIR}/selftest/cd-table.tsv
		-DOUT=${CMAKE_CURRENT_BINARY_DIR}/cd-reference-check-${name}.tsv -P ${cd_check})
endforeach()
set_tests_properties(blitz2_cd_reference_check_same PROPERTIES
	PASS_REGULAR_EXPRESSION "cd-table.tsv[ \n]+is the original's")
set_tests_properties(blitz2_cd_reference_check_wrong PROPERTIES
	PASS_REGULAR_EXPRESSION "the original's run differs[ \n]+from[ \n]+[^ \n]*cd-table.tsv")

# the table from the port's result (after a fix changed a result): the note
# rows keep their note, or lose it where the port's result (executable or
# error line) is the CD's again
cd_pass(cd-update $<TARGET_FILE:blitz2> ${CMAKE_CURRENT_BINARY_DIR}/cd-update.tsv)
add_custom_target(blitz2-cd-update
	COMMAND ${CORPUSRUN} cd ${CMAKE_CURRENT_BINARY_DIR}/cd-update.pass
	COMMAND ${RESULTS} cd-update ${CMAKE_CURRENT_BINARY_DIR}/cd-update.tsv ${CD_TABLE} ${CD_TABLE}
	DEPENDS blitz2 tedstub host_tools
	USES_TERMINAL
	COMMENT "The CD through the port's blitz2 -> tests/data/blitz2-cd.tsv (note rows kept)"
	VERBATIM)

cd_pass(corpus_cd $<TARGET_FILE:blitz2> ${CMAKE_CURRENT_BINARY_DIR}/corpus_cd.tsv ${CD_TABLE})
add_test(NAME corpus_cd COMMAND ${CORPUSRUN} cd ${CMAKE_CURRENT_BINARY_DIR}/corpus_cd.pass)
math(EXPR limit "3600 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(corpus_cd PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# only with BLITZ2_AB3: the same with blitz2-ab3 (BB2 mode: the editor is tedstub), against the
# same table - spec ab3-compat/bb2-equivalence for the CD's sources - for a
# representative subset of the CD's sources (the user's guideline "tests cover the code
# paths, not every combination", round test-runtime of 2026-12-05): cd-ab3-subset.txt, chosen
# by the coverage of blitz2-ab3 (its header says how); CORPUS_CD_AB3_FULL compiles them all.
# corpus_cd (blitz2) stays complete.  The pass key only= (corpusrun cd) selects them and cuts the
# table to compare with to them.
set(corpus_cd_kinds cd)
if(BLITZ2_AB3)
	list(APPEND corpus_cd_kinds cd_ab3)
	set(CORPUS_CD_AB3_FULL OFF CACHE BOOL
		"corpus_cd_ab3, corpus_cd_ab3_prev: compile every source of the CD, not the representative subset (cd-ab3-subset.txt)")
	file(READ ${CD_TABLE} cd_table_text)
	string(REGEX MATCHALL "\n[^\t\n]+" cd_table_paths "${cd_table_text}")
	list(TRANSFORM cd_table_paths STRIP)
	test_subset_keys(cd_ab3_subset ${CMAKE_CURRENT_SOURCE_DIR}/cd-ab3-subset.txt)
	test_subset_check("a source of the CD's table" ${CMAKE_CURRENT_SOURCE_DIR}/cd-ab3-subset.txt
		"${cd_ab3_subset}" "${cd_table_paths}")
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cd-ab3-subset.txt)
	set(cd_ab3_only)
	if(NOT CORPUS_CD_AB3_FULL)
		foreach(k IN LISTS cd_ab3_subset)
			string(APPEND cd_ab3_only "only=${k}\n")
		endforeach()
	endif()
	set(CD_PASS_EXTRA "${cd_ab3_only}")
	cd_pass(corpus_cd_ab3 $<TARGET_FILE:blitz2-ab3> ${CMAKE_CURRENT_BINARY_DIR}/corpus_cd_ab3.tsv ${CD_TABLE})
	set(CD_PASS_EXTRA)
	add_test(NAME corpus_cd_ab3 COMMAND ${CORPUSRUN} cd ${CMAKE_CURRENT_BINARY_DIR}/corpus_cd_ab3.pass)
	set_tests_properties(corpus_cd_ab3 PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
endif()

# With a prev build (BLITZ2_PREV, cmake/prev.cmake) the same sources are compiled by the
# previous commit's compiler with the same (the CD's) libraries: corpus_cd_prev and
# corpus_cd_ab3_prev (label emulator, tests/README.md "The prev build") compare their
# table row by row, every field - the size and the hash of the executable too - with the
# one corpus_cd / corpus_cd_ab3 wrote (pass key current=).  A difference fails unless
# PREV_INTENDED names the source (corpus_cd_prev:PATH).  The table they compare with is
# the result of the test they follow (fixtures corpus_cd_table, corpus_cd_ab3_table: a
# run of corpus_cd_prev alone runs corpus_cd first); the two pairs run at the same time
# (corpus_cd_ab3_prev only with BLITZ2_AB3).
if(PREV_REQUESTED)
	foreach(v IN LISTS corpus_cd_kinds)
		if(v STREQUAL "cd")
			set(prev_blitz2 ${PREV_BLITZ2_DIR}/blitz2)
		else()
			set(prev_blitz2 ${PREV_BLITZ2_DIR}/blitz2-ab3)
		endif()
		set(name corpus_${v}_prev)
		set(work ${CMAKE_CURRENT_BINARY_DIR}/${name})
		set(CD_PASS_EXTRA "test=${name}\ncurrent=${CMAKE_CURRENT_BINARY_DIR}/corpus_${v}.tsv\nreport=${work}.txt\n${PREV_INTENDED_LINES}${PREV_SIZE_LINES}")
		if(v STREQUAL "cd_ab3")
			string(APPEND CD_PASS_EXTRA "${cd_ab3_only}")
		endif()
		cd_pass(${name} ${prev_blitz2} ${work}.tsv)
		set(CD_PASS_EXTRA)
		prev_register(${name})
		add_test(NAME ${name} COMMAND ${CORPUSRUN} cd ${work}.pass)
		set_tests_properties(${name} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit}
			FIXTURES_REQUIRED corpus_${v}_table)
		set_tests_properties(corpus_${v} PROPERTIES FIXTURES_SETUP corpus_${v}_table)
	endforeach()
endif()

# corpus_cd_prev_check (label emulator, needs the CD; no prev build needed): the comparison
# with the prev build on broken input - tables made from this build's own compile of one CD
# source (cd-prev-check.cmake: the same table, a changed hash, a listed difference, a stale
# entry, a row in one table only; the size gate: a larger executable, the same listed in
# PREV_GROW, a stale PREV_GROW entry)
set(cdprev_source BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2)
set(cdprev_work ${CMAKE_CURRENT_BINARY_DIR}/corpus_cd_prev_check)
foreach(kind base ok bad intended stale missing grown grow growstale)
	set(CD_PASS_EXTRA "source=${cdprev_source}|${cdprev_work}/${kind}.exe\n")
	if(NOT kind STREQUAL "base")
		string(APPEND CD_PASS_EXTRA "test=corpus_cd_prev_check_prev\ncurrent=${cdprev_work}/cur-${kind}.tsv\n"
			"report=${cdprev_work}/${kind}.txt\n")
	endif()
	if(kind MATCHES "^(intended|stale|grown|grow)$")
		string(APPEND CD_PASS_EXTRA "intended=corpus_cd_prev_check_prev:${cdprev_source}\n")
	endif()
	if(kind MATCHES "^grow")
		string(APPEND CD_PASS_EXTRA "notlarger=on\n")
	endif()
	if(kind MATCHES "^grow(stale)?$")
		string(APPEND CD_PASS_EXTRA "grow=corpus_cd_prev_check_prev:${cdprev_source}\n")
	endif()
	cd_pass(cd-prevcheck-${kind} $<TARGET_FILE:blitz2> ${cdprev_work}/${kind}.tsv)
endforeach()
set(CD_PASS_EXTRA)
add_test(NAME corpus_cd_prev_check COMMAND ${CMAKE_COMMAND} -DCORPUSRUN=${CORPUSRUN}
	-DWORK=${cdprev_work} -DPASSES=${CMAKE_CURRENT_BINARY_DIR} -DSOURCE=${cdprev_source}
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/cd-prev-check.cmake
	-P ${WITH_WORKDIR})
math(EXPR limit "9 * 120 + 120 + 9 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(corpus_cd_prev_check PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	TIMEOUT ${limit} PASS_REGULAR_EXPRESSION "cd-prev-check: all runs as expected")

# ---------------------------------- the expected data with broken input
# Every check of the expected data (tools/lib/corpusexpect) needs a test on
# deliberately broken input: one small pass (the source t01_int) against an
# expected directory made here, in the build directory, from the committed
# expected output of t01_int (right: the port's, t01_int.fixed-1216.out;
# orig: the original's, t01_int.orig.out) and selftest/wrong/t01_int.out
# (one line wrong); portcd: the port's output with the CD's libraries
# (their modlib's Mod by a negative divisor, #1197: 100000 Mod -7 is 5).
# The malformed ones need no emulator: the directory is
# read before any session (exit status 2 and the file names).
#   corpus_expect_fixed_regressed  clib gives the [orig] value: the
#       [fixed #1] file fails (label emulator: no CD needed)
#   corpus_originals_orig_changed  ref differs from the [orig] file, port
#       (with the CD's libraries) matches the [fixed #1] one (portcd; label
#       originals)
#   corpus_originals_exe_differs  port's executable (here with the C
#       libraries) differs from ref's, the output is as expected (ref the
#       [orig] file, port the [fixed #1] one): passes, the difference
#       reported (label originals)
#   corpus_originals_exe_differs_output  the same with a wrong expected
#       output: fails on the output (label originals)
#   corpus_expect_unjudged  clib with a wrong expected output and an
#       unjudged= entry for it: not judged, passes (label emulator)
#   corpus_expect_unjudged_stale  the entry for an output as expected: STALE,
#       fails (label emulator)
#   corpus_expect_unjudged_unknown, corpus_expect_unjudged_config  an entry
#       naming no program or no configuration of the pass: an error before
#       any session
set(selftest ${CMAKE_CURRENT_SOURCE_DIR}/selftest)
set(selftest_expect ${CMAKE_CURRENT_BINARY_DIR}/selftest-expect)
file(READ ${CORPUS_EXPECT}/corpus/t01_int.fixed-1216.out t01_right)
file(READ ${CORPUS_EXPECT}/corpus/t01_int.orig.out t01_orig)
file(READ ${selftest}/wrong/t01_int.out t01_wrong)
string(REPLACE "-700000 -14285 -2 2" "-700000 -14285 5 2" t01_portcd "${t01_right}")
file(REMOVE_RECURSE ${selftest_expect})
# corpus_selftest_dir(NAME FILE|CONTENT...): the directory NAME, CONTENT
# right (the port's output), orig (the original's), portcd (the port's with
# the CD's libraries), wrong or a text
function(corpus_selftest_dir name)
	file(MAKE_DIRECTORY ${selftest_expect}/${name})
	foreach(f IN LISTS ARGN)
		string(REPLACE "|" ";" f "${f}")
		list(GET f 0 file)
		list(GET f 1 what)
		if(what STREQUAL "right")
			set(what "${t01_right}")
		elseif(what STREQUAL "orig")
			set(what "${t01_orig}")
		elseif(what STREQUAL "portcd")
			set(what "${t01_portcd}")
		elseif(what STREQUAL "wrong")
			set(what "${t01_wrong}")
		endif()
		file(WRITE ${selftest_expect}/${name}/${file} "${what}")
	endforeach()
endfunction()
corpus_selftest_dir(both t01_int.out|right t01_int.orig.out|wrong t01_int.fixed-1.out|right)
corpus_selftest_dir(two-fixed t01_int.orig.out|wrong t01_int.fixed-1.out|right
	t01_int.fixed-2.out|right)
corpus_selftest_dir(qualifier t01_int.new.out|right)
corpus_selftest_dir(equal t01_int.orig.out|right t01_int.fixed-1.out|right)
corpus_selftest_dir(lone t01_int.fixed-1.out|right)
corpus_selftest_dir(missing t02_float.out|right)
corpus_selftest_dir(exe-plain t01_int.out|right
	"t01_int.exe|0000000000000000000000000000000000000000000000000000000000000000\n")
corpus_selftest_dir(exe-pair t01_int.out|right
	"t01_int.orig.exe|0000000000000000000000000000000000000000000000000000000000000000\n"
	"t01_int.fixed-1.exe|1111111111111111111111111111111111111111111111111111111111111111\n")
corpus_selftest_dir(wrong-out t01_int.out|wrong)
corpus_selftest_dir(regressed t01_int.orig.out|right t01_int.fixed-1.out|wrong)
corpus_selftest_dir(orig-changed t01_int.orig.out|wrong t01_int.fixed-1.out|portcd)
corpus_selftest_dir(unlisted t01_int.orig.out|orig t01_int.fixed-1.out|right)
corpus_selftest_dir(right t01_int.out|right)

# corpus_expect_selftest(NAME WANT REGEX DIR CONFIGS LABEL [LINE...]): the
# pass with the configurations CONFIGS (clib or ref-port or ref-port-clib),
# each LINE another line of its pass file
function(corpus_expect_selftest name want regex dir configs label)
	set(work ${CMAKE_CURRENT_BINARY_DIR}/${name})
	string(CONCAT text "# ${name}: generated by tests/corpus/CMakeLists.txt\ntest=${name}\n"
		"work=${work}\nreport=${work}.txt\nruntime_errors=off\ntimeout=${CORPUS_TIMEOUT}\n"
		"parallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\n"
		"launcher=$<TARGET_FILE:reqtrap>\n")
	if(configs STREQUAL "clib")
		string(APPEND text
			"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n")
		set(n 1)
	else()
		string(APPEND text "defaultdbug=${CD_BLITZ2}/DEFAULTDBUG\n"
			"config=ref|ref|${REF_BLITZ2}|${CD_BLITZ2}/DEFLIBS|${CD_BLITZ2}/ACIDLIBS\n")
		if(configs STREQUAL "ref-port-clib")
			# port with the C libraries: another executable than ref's
			string(APPEND text
				"config=port|exeinfo|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n")
		else()
			string(APPEND text
				"config=port|exeinfo|$<TARGET_FILE:blitz2>|${CD_BLITZ2}/DEFLIBS|${CD_BLITZ2}/ACIDLIBS\n")
		endif()
		set(n 2)
	endif()
	string(APPEND text "expect_dir=${selftest_expect}/${dir}\nsource=${CORPUS_SRC}/tests/t01_int.bb2\n")
	foreach(line IN LISTS ARGN)
		string(APPEND text "${line}\n")
	endforeach()
	file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
	add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass
		-DWANT=${want} "-DREGEX=${regex}" -P ${CMAKE_CURRENT_SOURCE_DIR}/want-report.cmake)
	if(label)
		math(EXPR limit "${CORPUS_TIMEOUT} * ${n} + 120 + ${n} * ${EMULATION_QUEUE_WAIT}")
		set_tests_properties(${name} PROPERTIES LABELS ${label} SKIP_RETURN_CODE 77
			TIMEOUT ${limit})
	endif()
endfunction()
corpus_expect_selftest(corpus_expect_malformed_both 2
	"selftest-expect/both/t01_int.out and t01_int.orig.out: an unqualified and a qualified file"
	both clib "")
corpus_expect_selftest(corpus_expect_malformed_two_fixed 2
	"selftest-expect/two-fixed/t01_int.fixed-1.out and t01_int.fixed-2.out: two fixed files"
	two-fixed clib "")
corpus_expect_selftest(corpus_expect_malformed_qualifier 2
	"selftest-expect/qualifier/t01_int.new.out: unknown qualifier .new." qualifier clib "")
corpus_expect_selftest(corpus_expect_malformed_equal 2
	"selftest-expect/equal/t01_int.orig.out and t01_int.fixed-1.out: a pair of equal files"
	equal clib "")
corpus_expect_selftest(corpus_expect_malformed_lone 2
	"selftest-expect/lone/t01_int.fixed-1.out: without its .orig. file" lone clib "")
corpus_expect_selftest(corpus_expect_malformed_missing 2
	"no [^\n]*selftest-expect/missing/t01_int.out \\(the expected output" missing clib "")
corpus_expect_selftest(corpus_expect_malformed_exe 2
	"selftest-expect/exe-plain/t01_int.exe: unknown observation .exe" exe-plain clib "")
corpus_expect_selftest(corpus_expect_malformed_exe_pair 2
	"selftest-expect/exe-pair/t01_int.fixed-1.exe: unknown observation .exe" exe-pair clib "")
corpus_expect_selftest(corpus_expect_fixed_regressed 1
	"clib: OUTPUT DIFFERS\n  clib: [^\n]*regressed/t01_int.fixed-1.out line 1: expected \"667 1801 -699678 -3\", got \"667 1801 -699678 -2\"\n1 checks, 1 with differences"
	regressed clib emulator)
corpus_expect_selftest(corpus_originals_orig_changed 1
	"ref: OUTPUT DIFFERS; port: exe differs \\(informational: [0-9a-f]+, [0-9a-f]+\\), output as expected \\(matched \\[fixed #1\\]\\)\n  ref: [^\n]*orig-changed/t01_int.orig.out line 1: expected \"667 1801 -699678 -3\", got \"667 1801 -699678 -2\"\n1 checks, 1 with differences"
	orig-changed ref-port originals)
corpus_expect_selftest(corpus_originals_exe_differs 0
	"ref: output as expected \\(matched \\[orig\\]\\); port: exe differs \\(informational: [0-9a-f]+, [0-9a-f]+\\), output as expected \\(matched \\[fixed #1\\]\\)\n1 checks, 0 with differences"
	unlisted ref-port-clib originals)
corpus_expect_selftest(corpus_originals_exe_differs_output 1
	"ref: OUTPUT DIFFERS; port: exe differs \\(informational: [0-9a-f]+, [0-9a-f]+\\), OUTPUT DIFFERS\n[^\n]*wrong-out/t01_int.out line 1[^\n]*\n[^\n]*wrong-out/t01_int.out line 1[^\n]*\n1 checks, 1 with differences"
	wrong-out ref-port-clib originals)
corpus_expect_selftest(corpus_expect_unjudged 0
	"clib: not judged\n  clib: t01_int is not judged in this configuration: a test of unjudged=\n1 checks, 0 with differences"
	wrong-out clib emulator "unjudged=corpus_expect_unjudged:clib:t01_int|a test of unjudged=")
corpus_expect_selftest(corpus_expect_unjudged_stale 1
	"clib: not judged\n[^\n]*\nSTALE unjudged=corpus_expect_unjudged_stale:clib:t01_int: its output is as expected[^\n]*\n1 checks, 1 with differences"
	right clib emulator "unjudged=corpus_expect_unjudged_stale:clib:t01_int|a test of unjudged=")
corpus_expect_selftest(corpus_expect_unjudged_unknown 2
	"unjudged=corpus_expect_unjudged_unknown:clib:t02_float: the pass has no program t02_float"
	right clib "" "unjudged=corpus_expect_unjudged_unknown:clib:t02_float|a test of unjudged=")
corpus_expect_selftest(corpus_expect_unjudged_config 2
	"unjudged=corpus_expect_unjudged_config:port:t01_int: the pass has no configuration port"
	right clib "" "unjudged=corpus_expect_unjudged_config:port:t01_int|a test of unjudged=")

# patchblocktest (tests/corpus/amiga/patchblock.h, the patches of reqtrap and
# teddrive): a patch removed while another task is still inside it; the
# removal waits for that task.  patchblock_broken: the same with a removal
# that does not wait (the argument nowait) must be reported as wrong
math(EXPR limit "120 + ${EMULATION_QUEUE_WAIT}")
add_test(NAME patchblock COMMAND ${CMAKE_COMMAND}
	-DAMIGA_RUN=${AMIGA_RUN} -DPROGRAM=$<TARGET_FILE:patchblocktest> -DWANT_RC=0
	"-DREGEX=inside: expected - count 1\n[^\n]*removed: expected - count 0\n[^\n]*helper: expected\n[^\n]*ring: expected\n[^\n]*vector: expected\n[^\n]*patchblocktest: OK"
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/patchblock
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/patchblock-test.cmake -P ${WITH_WORKDIR})
add_test(NAME patchblock_broken COMMAND ${CMAKE_COMMAND}
	-DAMIGA_RUN=${AMIGA_RUN} -DPROGRAM=$<TARGET_FILE:patchblocktest> -DARGS=nowait -DWANT_RC=5
	"-DREGEX=removed: MISMATCH - count 1\n[^\n]*helper: expected\n[^\n]*ring: expected\n[^\n]*vector: expected\n[^\n]*patchblocktest: FAIL"
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/patchblock_broken
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/patchblock-test.cmake -P ${WITH_WORKDIR})
set_tests_properties(patchblock patchblock_broken PROPERTIES LABELS emulator
	SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# patchflagstest (tests/corpus/amiga/patchflagstest.c): a PB_THRU patch hands
# back the condition codes of its stub (a caller branches on them without a
# test, as ciatrklib does after Examine), on the 68020 (a1200) and the 68000
# (a500: Kickstart 1.3, a500-204: Kickstart 2.04).  patchflagstest_*_broken:
# the same with the old return path of the trampoline (argument old), which
# ends in the flags of its count: the flags lines with Z clear must fail
set(patchflags_ok "flags 00: expected\n[^\n]*flags 01: expected\n[^\n]*flags 02: expected\n[^\n]*flags 04: expected\n[^\n]*flags 08: expected\n[^\n]*flags 0F: expected\n[^\n]*regs: expected\n[^\n]*removed: expected\n[^\n]*patchflagstest: OK")
set(patchflags_bad "flags 00: MISMATCH\n[^\n]*flags 01: MISMATCH\n[^\n]*flags 02: MISMATCH\n[^\n]*flags 04: expected\n[^\n]*flags 08: MISMATCH\n[^\n]*flags 0F: MISMATCH\n[^\n]*regs: expected\n[^\n]*removed: expected\n[^\n]*patchflagstest: FAIL")
foreach(m a1200 a500 a500-204)
	string(REPLACE "-" "_" mn ${m})
	add_test(NAME patchflags_${mn} COMMAND ${CMAKE_COMMAND}
		-DAMIGA_RUN=${AMIGA_RUN} -DPROGRAM=$<TARGET_FILE:patchflagstest> -DRCPUT=$<TARGET_FILE:rcput> -DMACHINE=${m} -DWANT_RC=0
		"-DREGEX=${patchflags_ok}"
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/patchflags_${mn}
		-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/patchblock-test.cmake -P ${WITH_WORKDIR})
	add_test(NAME patchflags_${mn}_broken COMMAND ${CMAKE_COMMAND}
		-DAMIGA_RUN=${AMIGA_RUN} -DPROGRAM=$<TARGET_FILE:patchflagstest> -DARGS=old -DRCPUT=$<TARGET_FILE:rcput> -DMACHINE=${m} -DWANT_RC=5
		"-DREGEX=${patchflags_bad}"
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/patchflags_${mn}_broken
		-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/patchblock-test.cmake -P ${WITH_WORKDIR})
	set_tests_properties(patchflags_${mn} patchflags_${mn}_broken PROPERTIES LABELS emulator
		SKIP_RETURN_CODE 77 TIMEOUT ${limit})
endforeach()

# reqtraptest (tests/corpus/amiga/reqtraptest.c): a task raises the DOS
# requester "Software Failure" (a message nobody took in its process port)
# inside reqtrap's patch; the handler must make no DOS call there (reqtrap
# -harden: the option of the writer process and the answer Suspend, the tests
# pass it as LAUNCHER_ARGS; without it reqtrap writes in the caller).  One
# requester line, answered "Suspend" (1), then the program's line.
# reqtrap_stray_broken: the same through reqtrapdirect (the old handlers, the
# caller writes, 2 levels at most) shows the requester line twice and the
# count of the one not recorded; the regex of the right behaviour (one line)
# does not match that output.  reqclose_stray: the same through reqclose.
set(reqtrap_one "^REQUESTER: EasyRequest title \"Software Failure\" text \"[^\"]*\" gadgets \"Suspend\\|Reboot\" -> answered 1\nreqtraptest: the helper is stopped inside Lock\nrc=0\n")
math(EXPR limit "120 + ${EMULATION_QUEUE_WAIT}")
foreach(spec reqtrap_stray:reqtrap reqclose_stray:reqclose)
	string(REPLACE ":" ";" parts ${spec})
	list(GET parts 0 tname)
	list(GET parts 1 launcher)
	add_test(NAME ${tname} COMMAND ${CMAKE_COMMAND}
		-DAMIGA_RUN=${AMIGA_RUN} -DLAUNCHER=$<TARGET_FILE:${launcher}>
		-DPROGRAM=$<TARGET_FILE:reqtraptest> -DLAUNCHER_ARGS=-harden -DWANT_RC=0 "-DREGEX=${reqtrap_one}"
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${tname}
		-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/reqtrap-test.cmake -P ${WITH_WORKDIR})
endforeach()
# the broken twin: the same check must not match (several requester lines)
add_test(NAME reqtrap_stray_broken COMMAND ${CMAKE_COMMAND}
	-DAMIGA_RUN=${AMIGA_RUN} -DLAUNCHER=$<TARGET_FILE:reqtrapdirect>
	-DPROGRAM=$<TARGET_FILE:reqtraptest> -DLAUNCHER_ARGS=-harden -DWANT_RC=0
	"-DREGEX=REQUESTER: [^>]*-> answered 1\nREQUESTER: [^>]*-> answered 1\nreqtraptest: the helper is stopped inside Lock\nreqtrap: 1 requesters not recorded"
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/reqtrap_stray_broken
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/reqtrap-test.cmake -P ${WITH_WORKDIR})
set_tests_properties(reqtrap_stray reqclose_stray reqtrap_stray_broken PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# ----------------------- the compile-only comparison with prev, with broken input
# The passes compiler_prev, bug_orig_ID_prev, blitz2_ID_prev, site_examples_compile
# (cmake/prev.cmake, tests/site-examples) are corpus passes with run=off, the
# configurations clib and prev (exe:clib) and PREV_INTENDED.  These run the same kind of
# pass in a build without a prev build, on the source prev-include (selftest/prev-include.bas): its
# include file is the same for both configurations, or another file (the corpus program
# t02_float) for prev, which gives another compile result.  The check must find the
# difference where there is one and none where there is none:
#   compiler_selftest_same_prev     the same include: passes, nothing differs
#   compiler_selftest_differs_prev  another include: fails (exit 1) and names the
#                                   source and the line to quote in the commit message
#   compiler_selftest_intended_prev the difference is listed (PREV_INTENDED): passes,
#                                   reported "(intended)"
#   compiler_selftest_stale_prev    the same include and the source listed: fails, STALE
#   compiler_selftest_unlisted_prev another source listed (a typo, never judged): fails,
#                                   the difference unlisted and the entry STALE
# The size gate (notlarger=on, PREV_NOTLARGER): clib includes prev-include-grown.inc (a longer
# string), prev prev-include.inc, so this build's executable is the larger one:
#   compiler_selftest_grown_prev    listed in PREV_INTENDED only: fails, naming the source and
#                                   both sizes
#   compiler_selftest_grow_prev     listed in PREV_GROW too: passes, the growth reported
#   compiler_selftest_grow_stale_prev  the same include, listed in PREV_GROW: fails, STALE
#   compiler_selftest_grow_malformed_prev  grow=ON: refused before any session (exit 2)
set(prev_selftest_sources)
foreach(f prev-include.bas prev-include.inc prev-include-grown.inc)
	string(REGEX REPLACE "\\.bas$" ".bb2" out ${f})
	set(out ${CMAKE_CURRENT_BINARY_DIR}/selftest-src/${out})
	add_custom_command(OUTPUT ${out}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/selftest-src
		COMMAND ${TEDSRC} tok ${TED_TOKENS} ${CMAKE_CURRENT_SOURCE_DIR}/selftest/${f} ${out}
		DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/selftest/${f} ${TED_TOKENS} ${TEDSRC} host_tools
		COMMENT "Tokenising tests/corpus/selftest/${f}"
		VERBATIM)
	list(APPEND prev_selftest_sources ${out})
endforeach()
add_custom_target(corpus_prev_selftest_sources ALL DEPENDS ${prev_selftest_sources})
# compiler_prev_selftest(NAME WANT REGEX INTENDED INCLUDE [LINES]): INCLUDE same, other (prev's
# include another file) or grown (clib's include the longer one); LINES more lines of the pass
function(compiler_prev_selftest name want regex intended include)
	set(work ${CMAKE_CURRENT_BINARY_DIR}/${name})
	set(src ${CMAKE_CURRENT_BINARY_DIR}/selftest-src)
	set(clib_inc ${src}/prev-include.inc)
	if(include STREQUAL "other")
		set(prev_inc ${CORPUS_SRC}/tests/t02_float.bb2)
	else()
		set(prev_inc ${src}/prev-include.inc)
	endif()
	if(include STREQUAL "grown")
		set(clib_inc ${src}/prev-include-grown.inc)
	endif()
	string(CONCAT text "# ${name}: generated by tests/corpus/CMakeLists.txt\ntest=${name}\nwork=${work}\n"
		"report=${work}.txt\nruntime_errors=off\ntimeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\n"
		"ted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
		"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
		"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
		"file=src/prev-include.inc|${clib_inc}|clib\n"
		"file=src/prev-include.inc|${prev_inc}|prev\n"
		"source=${src}/prev-include.bb2\n")
	if(intended)
		string(APPEND text "intended=${intended}\n")
	endif()
	if(ARGC GREATER 5)
		string(APPEND text "${ARGV5}")
	endif()
	file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
	add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass
		-DWANT=${want} "-DREGEX=${regex}" -P ${CMAKE_CURRENT_SOURCE_DIR}/want-report.cmake)
	math(EXPR limit "${CORPUS_TIMEOUT} * 2 + 120 + 2 * ${EMULATION_QUEUE_WAIT}")
	set_tests_properties(${name} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
endfunction()
compiler_prev_selftest(compiler_selftest_same_prev 0
	"prev-include[^\n]*prev: result same, exe identical\n1 checks, 0 with differences" "" same)
compiler_prev_selftest(compiler_selftest_differs_prev 1
	"prev-include[^\n]*prev: [^\n]*DIFFERS[^\n]*\nprev differs in: PREV_INTENDED=\"compiler_selftest_differs_prev:prev-include\"\n1 checks, 1 with differences"
	"" other)
compiler_prev_selftest(compiler_selftest_intended_prev 0
	"prev-include[^\n]*prev: [^\n]*DIFFERS[^\n]*\\(intended\\)\nprev differs in: PREV_INTENDED=\"compiler_selftest_intended_prev:prev-include\"\n1 checks, 0 with differences"
	"compiler_selftest_intended_prev:prev-include" other)
compiler_prev_selftest(compiler_selftest_stale_prev 1
	"STALE compiler_selftest_stale_prev:prev-include: intended, but prev does not differ"
	"compiler_selftest_stale_prev:prev-include" same)
compiler_prev_selftest(compiler_selftest_unlisted_prev 1
	"prev-include[^\n]*DIFFERS[^\n]*\nSTALE compiler_selftest_unlisted_prev:no-such-source: intended[^\n]*\nprev differs in: PREV_INTENDED=\"compiler_selftest_unlisted_prev:prev-include\""
	"compiler_selftest_unlisted_prev:no-such-source" other)
compiler_prev_selftest(compiler_selftest_grown_prev 1
	"prev-include[^\n]*prev: RESULT DIFFERS [^\n]*, EXE DIFFERS \\(clib [0-9]+, prev [0-9]+ bytes\\) \\(intended\\), GROWN by [0-9]+ bytes \\(not in PREV_GROW\\)\nprev differs in: PREV_INTENDED=\"compiler_selftest_grown_prev:prev-include\"\nlarger than prev: PREV_GROW=\"compiler_selftest_grown_prev:prev-include\"\n1 checks, 1 with differences"
	"compiler_selftest_grown_prev:prev-include" grown "notlarger=on\n")
compiler_prev_selftest(compiler_selftest_grow_prev 0
	"prev-include[^\n]*prev: RESULT DIFFERS [^\n]*, EXE DIFFERS \\(clib [0-9]+, prev [0-9]+ bytes\\) \\(intended\\), grown by [0-9]+ bytes \\(intended: PREV_GROW\\)\nprev differs in: [^\n]*\nlarger than prev: PREV_GROW=\"compiler_selftest_grow_prev:prev-include\"\n1 checks, 0 with differences"
	"compiler_selftest_grow_prev:prev-include" grown "notlarger=on\ngrow=compiler_selftest_grow_prev:prev-include\n")
compiler_prev_selftest(compiler_selftest_grow_stale_prev 1
	"prev-include[^\n]*prev: result same, exe identical\nSTALE grow=compiler_selftest_grow_stale_prev:prev-include: in PREV_GROW, but the executable is not larger"
	"" same "notlarger=on\ngrow=compiler_selftest_grow_stale_prev:prev-include\n")
compiler_prev_selftest(compiler_selftest_grow_malformed_prev 2
	"line [0-9]+: grow=PREV_GROW entry \"ON\": not TEST:NAME"
	"" grown "notlarger=on\ngrow=ON\n")
set_tests_properties(compiler_selftest_grow_malformed_prev PROPERTIES LABELS "")

# The session of prev that ends without a result (the previous compiler crashes or hangs) is a
# difference like any other: named in PREV_INTENDED it passes (reported "(intended)"), not named
# it fails.  The fake compiler of prev is hangstub (tests/corpus/amiga/hangstub.c, never ends,
# session timeout 10), so the tests do not depend on a bug of the compiler:
#   compiler_selftest_lost_intended_prev  listed: passes
#   compiler_selftest_lost_unnamed_prev   not listed: fails and names the source
function(compiler_prev_lost_selftest name want regex intended)
	set(work ${CMAKE_CURRENT_BINARY_DIR}/${name})
	string(CONCAT text "# ${name}: generated by tests/corpus/CMakeLists.txt\ntest=${name}\nwork=${work}\n"
		"report=${work}.txt\nruntime_errors=off\ntimeout=10\nparallel=${CORPUS_PARALLEL}\n"
		"ted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
		"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
		"config=prev|exe:clib|$<TARGET_FILE:hangstub>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
		"source=${CORPUS_SRC}/tests/t02_float.bb2\n")
	if(intended)
		string(APPEND text "intended=${intended}\n")
	endif()
	file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
	add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass
		-DWANT=${want} "-DREGEX=${regex}" -P ${CMAKE_CURRENT_SOURCE_DIR}/want-report.cmake)
	math(EXPR limit "30 * 2 + 120 + 2 * ${EMULATION_QUEUE_WAIT}")
	set_tests_properties(${name} PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
endfunction()
compiler_prev_lost_selftest(compiler_selftest_lost_intended_prev 0
	"session prev: [^\n]*\nt02_float[^\n]*no RESULT[^\n]*\\(intended\\)\nprev differs in: PREV_INTENDED=\"compiler_selftest_lost_intended_prev:t02_float\"\n1 checks, 0 with differences"
	"compiler_selftest_lost_intended_prev:t02_float")
compiler_prev_lost_selftest(compiler_selftest_lost_unnamed_prev 1
	"session prev: [^\n]*\nt02_float[^\n]*no RESULT[^\n]*\nprev differs in: PREV_INTENDED=\"compiler_selftest_lost_unnamed_prev:t02_float\"\n1 checks, 1 with differences"
	"")

# The host compile of a comparison with the prev build falls back as a whole (OpenSpec change
# volamos-compile-only, one runtime per comparison): a fake volamos first in PATH
# (tools/tests/fake_volamos.c) ends the compile of the configuration prev with exit status 98, so
# both configurations compile again in emulator sessions and the comparison judges those; with
# coverage (tests/corpus/volamos-coverage.cmake) the coverage file the fake writes to TEST:cov of
# the host compiles is not collected
set(work ${CMAKE_CURRENT_BINARY_DIR}/volamos_fallback_98)
string(CONCAT text "# volamos_fallback_98: generated by tests/corpus/CMakeLists.txt\n"
	"test=volamos_fallback_98\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"source=${CORPUS_SRC}/tests/t02_float.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME volamos_fallback_98 COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} "-DARGS=pass|${work}.pass"
	-DFAKE_DIR=${FAKE_VOLAMOS_DIR} -DMODE=fallback -DCOV=${work}-coverage
	"-DREGEX=corpus: prev: volamos failed \\(exit 98[^\n]*: the pass compiles in the emulator\n.*corpus: clib: emulator session\n.*corpus: prev: emulator session\n.*t02_float[^\n]*prev: result same, exe identical\n1 checks, 0 with differences"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/volamos-coverage.cmake)
math(EXPR limit "${CORPUS_TIMEOUT} * 2 + 120 + 2 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(volamos_fallback_98 PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# The coverage of a host compile whose result the pass accepts (tests/corpus/volamos-coverage.cmake):
# the fake volamos writes a coverage file to TEST:cov of every compile and runs the real volamos
# (skipped without one); the pass compiles on the host only and collects that file
set(work ${CMAKE_CURRENT_BINARY_DIR}/volamos_coverage_host)
string(CONCAT text "# volamos_coverage_host: generated by tests/corpus/CMakeLists.txt\n"
	"test=volamos_coverage_host\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"source=${CORPUS_SRC}/tests/t02_float.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME volamos_coverage_host COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} "-DARGS=pass|${work}.pass"
	-DFAKE_DIR=${FAKE_VOLAMOS_DIR} -DMODE=host -DCOV=${work}-coverage
	"-DREGEX=corpus: clib: volamos \\(host\\)\n.*corpus: prev: volamos \\(host\\)\n.*t02_float[^\n]*prev: result same, exe identical\n1 checks, 0 with differences"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/volamos-coverage.cmake)
set_tests_properties(volamos_coverage_host PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# The host limit of a host compile (OpenSpec change volamos-compile-only, a compile slower than
# the host limit): the fake volamos waits 60 s in the compile of prev, the pass's host_limit=2
# stops it after 2 s, and both configurations compile again in emulator sessions
set(work ${CMAKE_CURRENT_BINARY_DIR}/volamos_fallback_slow)
string(CONCAT text "# volamos_fallback_slow: generated by tests/corpus/CMakeLists.txt\n"
	"test=volamos_fallback_slow\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nhost_limit=2\nparallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\nrun=off\n"
	"host_compile=on\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"source=${CORPUS_SRC}/tests/t02_float.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME volamos_fallback_slow COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass -DWANT=0
	"-DREGEX=corpus: prev: volamos stopped \\(longer than the host limit of 2 s\\): the pass compiles in the emulator\n.*corpus: clib: emulator session\n.*corpus: prev: emulator session\n.*t02_float[^\n]*prev: result same, exe identical\n1 checks, 0 with differences"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/want-report.cmake)
set_tests_properties(volamos_fallback_slow PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit}
	ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${FAKE_VOLAMOS_DIR};BB2C_VOLAMOS=unset:;FAKE_VOLAMOS_SLEEP=set:60;FAKE_VOLAMOS_MATCH=set:/prev/vol")

# volamos' own time limit (the session's, below the host limit only for a pass whose timeout= is at
# or below it): exit status 97 for the compile of prev is a session that hit its limit, the compile
# has no result and the intended= entry names it; clib compiles under the real volamos
# (tests/corpus/volamos-timeout.cmake; skipped without volamos)
set(work ${CMAKE_CURRENT_BINARY_DIR}/compiler_selftest_volamos_timeout_prev)
string(CONCAT text "# compiler_selftest_volamos_timeout_prev: generated by tests/corpus/CMakeLists.txt\n"
	"test=compiler_selftest_volamos_timeout_prev\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"source=${CORPUS_SRC}/tests/t02_float.bb2\nintended=compiler_selftest_volamos_timeout_prev:t02_float\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME compiler_selftest_volamos_timeout_prev COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN} -DPASS=${work}.pass
	-DFAKE_DIR=${FAKE_VOLAMOS_DIR}
	"-DREGEX=corpus: clib: volamos \\(host\\)\n.*session prev: timeout [^\n]*\nt02_float[^\n]*no RESULT[^\n]*\\(intended\\)\n.*1 checks, 0 with differences\n.*@stat v=1 test=compiler_selftest_volamos_timeout_prev config=prev machine=volamos snapshot=host [^\n]*end=timeout"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/volamos-timeout.cmake)
set_tests_properties(compiler_selftest_volamos_timeout_prev PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# the previous commit has no libraries for this pass (a commit that adds a variant or a userlib
# the example needs): prev is not judged and the pass goes on with clib (the report says so)
set(work ${CMAKE_CURRENT_BINARY_DIR}/compiler_selftest_noprevlibs_prev)
string(CONCAT text "# compiler_selftest_noprevlibs_prev: generated by tests/corpus/CMakeLists.txt\n"
	"test=compiler_selftest_noprevlibs_prev\nwork=${work}\nreport=${work}.txt\nruntime_errors=off\n"
	"timeout=${CORPUS_TIMEOUT}\nparallel=${CORPUS_PARALLEL}\nted=$<TARGET_FILE:tedstub>\nrun=off\nhost_compile=on\n"
	"config=clib|ref|$<TARGET_FILE:blitz2>|${BLITZ2_DIR}/deflibs|${BLITZ2_DIR}/acidlibs\n"
	"config=prev|exe:clib|$<TARGET_FILE:blitz2>|${work}-none/deflibs|${work}-none/acidlibs\n"
	"source=${CORPUS_SRC}/tests/t02_float.bb2\n")
file(GENERATE OUTPUT ${work}.pass CONTENT "${text}")
add_test(NAME compiler_selftest_noprevlibs_prev COMMAND ${CMAKE_COMMAND} -DRUNNER=${CORPUSRUN}
	-DPASS=${work}.pass -DWANT=0
	"-DREGEX=corpus: prev: libraries or userlibs of the previous commit are missing - not judged\n"
	-P ${CMAKE_CURRENT_SOURCE_DIR}/want-report.cmake)
set_tests_properties(compiler_selftest_noprevlibs_prev PROPERTIES LABELS emulator
	SKIP_RETURN_CODE 77 TIMEOUT ${CORPUS_TIMEOUT})

# prev_check_entries (cmake/prev-check-entries.cmake: the test part of a PREV_INTENDED entry must be
# a corpus pass, ted_ab or a registered comparison) with broken input: a mistyped name and the name
# of a test that is left out (bug_orig_compiler_maxs_libjsr_prev is not registered) are refused and
# named; registered names and the old kinds pass
set(prev_entries_registered "compiler_prev;bug_orig_compiler_x_prev;ab3_cli_prev")
function(prev_entries_test kind entries regex)
	add_test(NAME prev_entries_${kind} COMMAND ${CMAKE_COMMAND} "-DENTRIES=${entries}"
		"-DREGISTERED=${prev_entries_registered}"
		-P ${PROJECT_SOURCE_DIR}/cmake/prev-check-entries-test.cmake)
	if(regex)
		set_tests_properties(prev_entries_${kind} PROPERTIES PASS_REGULAR_EXPRESSION "${regex}"
			FAIL_REGULAR_EXPRESSION "all entries name a registered test")
	else()
		set_tests_properties(prev_entries_${kind} PROPERTIES
			PASS_REGULAR_EXPRESSION "all entries name a registered test")
	endif()
endfunction()
prev_entries_test(ok "compiler_prev:a;bug_orig_compiler_x_prev:b;corpus:t01_int;ted_ab:open;libs/x.obj" "")
prev_entries_test(typo "compiler_prevv:a" "entry \"compiler_prevv:a\": no test \"compiler_prevv\"")
prev_entries_test(excluded "bug_orig_compiler_maxs_libjsr_prev:x"
	"entry \"bug_orig_compiler_maxs_libjsr_prev:x\": no test")
prev_entries_test(site "site_examples_rnu:x" "entry \"site_examples_rnu:x\": no test")
# the same for PREV_GROW (prev_check_grow and prev_check_entries ... PREV_GROW): the form of an entry
# (no ON, no library file, no ted_ab entry), its test, and PREV_NOTLARGER
function(prev_grow_entries_test kind entries notlarger regex)
	add_test(NAME prev_entries_grow_${kind} COMMAND ${CMAKE_COMMAND} "-DENTRIES=${entries}"
		"-DREGISTERED=${prev_entries_registered}" -DGROW=ON -DNOTLARGER=${notlarger}
		-P ${PROJECT_SOURCE_DIR}/cmake/prev-check-entries-test.cmake)
	if(regex)
		set_tests_properties(prev_entries_grow_${kind} PROPERTIES PASS_REGULAR_EXPRESSION "${regex}"
			FAIL_REGULAR_EXPRESSION "all entries name a registered test")
	else()
		set_tests_properties(prev_entries_grow_${kind} PROPERTIES
			PASS_REGULAR_EXPRESSION "all entries name a registered test")
	endif()
endfunction()
prev_grow_entries_test(ok "compiler_prev:a;corpus:t01_int;bug_orig_compiler_x_prev:b" ON "")
prev_grow_entries_test(on "ON" ON "PREV_GROW entry \"ON\": not TEST:NAME")
prev_grow_entries_test(library "libs/x.obj" ON "PREV_GROW entry \"libs/x.obj\": not TEST:NAME")
prev_grow_entries_test(ted_ab "ted_ab:open" ON "PREV_GROW entry \"ted_ab:open\": not TEST:NAME")
prev_grow_entries_test(typo "compiler_prevv:a" ON "PREV_GROW entry \"compiler_prevv:a\": no test")
prev_grow_entries_test(notlarger_off "compiler_prev:a" OFF "PREV_GROW=compiler_prev:a: needs PREV_NOTLARGER=ON")

# the bundles of corpusrun case (tests/corpus/runner/caserun.h, "The bundles";
# bundle-selftest.cmake): a bundle of a passing, a hanging, a failing and a
# passing case, ended by the hang check in the middle; a bundle of an open
# bug's REPRODUCED; then the case tests: served for the clean ones, alone for
# the failing, the hanging and a source changed after the bundle; the verdicts
# equal those of the runs alone.  Eight sessions, one at a time.
math(EXPR limit "8 * ${BASIC_TEST_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
add_test(NAME corpusrun_bundle COMMAND ${CMAKE_COMMAND} -DCORPUSRUN=${CORPUSRUN} -DENV=${BASIC_TEST_ENV} -DAB3=${BLITZ2_AB3}
	-DSRC=${PROJECT_SOURCE_DIR}/tests/corpus/runner/bundle-selftest
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/corpusrun_bundle
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/bundle-selftest.cmake)
set_tests_properties(corpusrun_bundle PROPERTIES LABELS emulator TIMEOUT ${limit}
	PASS_REGULAR_EXPRESSION "bundle-selftest: as expected" SKIP_REGULAR_EXPRESSION "bundle-selftest: skipped")
# a bundle without Amiberry (a PATH without it): skipped before any session
# (exit status 77), nothing stored, no run directory left; no emulator needed
add_test(NAME corpusrun_bundle_no_amiberry COMMAND ${CMAKE_COMMAND}
	"-DCMD=${CORPUSRUN};case;--env;${BASIC_TEST_ENV};--bundle;selftest_bundle_no_amiberry;--member;t_passes;${PROJECT_SOURCE_DIR}/tests/corpus/runner/bundle-selftest/passes.test.bas;one"
	-DWANT=77 "-DREGEX=amiberry not found in PATH - skipped\n.*t_passes: not stored \\(skipped: no emulator\\)\nselftest_bundle_no_amiberry: 1 members, 0 stored\n"
	-DWORK=${BASIC_TEST_WORK}/selftest_bundle_no_amiberry -DPATH_DIR=${CMAKE_CURRENT_BINARY_DIR}/corpusrun_bundle_no_amiberry-path
	-DRUN_ENV=${CMAKE_CURRENT_BINARY_DIR}/corpusrun_bundle_no_amiberry-run
	-P ${PROJECT_SOURCE_DIR}/tests/corpus/runner/runner-exit.cmake)
set_tests_properties(corpusrun_bundle_no_amiberry PROPERTIES PASS_REGULAR_EXPRESSION "runner-exit: as expected")
