# tests of lib/, with inputs built in memory (testutil.hpp): snitch programs
# (C++20), one per file
foreach(t hunk biglib hunkcheck vasmlisting sha256 checklabels asmcmp mktestdata bblines
		bbdetok statline outmatch oracletable prevcmp previntended epcheck rpcheck bytepatch
		blitzlib blitztokens checkdata bb22 blitzres tedfont cmdref cdtable bugorigcmp
		teststats covmap covsel hdf corpusexpect perfbudget amiga_emulation siteexamples
		testtoml testconf testpp testjudge testreg exprmatrix toklist ffpref)
	add_executable(test_${t} test_${t}.cpp)
	target_link_libraries(test_${t} PRIVATE lib_${t} lib_hunk snitch::snitch)
	target_compile_options(test_${t} PRIVATE -Wall -Wextra)
	set_target_properties(test_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME ${t} COMMAND test_${t})
endforeach()

# the unit table and the placement of a unit's closure (lib/libunits,
# shared/libunits): constructed input here; the built test library
# libs/tests/unitlib ("[files]") in the m68k build's test libunits_files
add_executable(test_libunits test_libunits.cpp)
target_link_libraries(test_libunits PRIVATE lib_libunits lib_hunk snitch::snitch)
target_compile_options(test_libunits PRIVATE -Wall -Wextra)
set_target_properties(test_libunits PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME libunits COMMAND test_libunits "~[files]")

# the replies of Amiberry 8.5 the crash check reads, recorded (change crash-detection)
target_compile_definitions(test_amiga_emulation PRIVATE
	AMIGA_EMULATION_REPLIES="${CMAKE_CURRENT_SOURCE_DIR}/data/amiga_emulation")

# lib/volamos against a fake volamos (fake_volamos.c, a host program built as `volamos` in a
# directory of its own; the emulator tests volamos_fallback_* put it first in PATH too):
# finding it, its version (below the minimum, unreadable: broken input), the argument lists,
# the ends of a call
add_executable(fake_volamos fake_volamos.c)
set_target_properties(fake_volamos PROPERTIES OUTPUT_NAME volamos
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fake-volamos)
add_executable(test_volamos test_volamos.cpp)
target_link_libraries(test_volamos PRIVATE lib_volamos snitch::snitch)
target_compile_definitions(test_volamos PRIVATE FAKE_VOLAMOS_DIR="${CMAKE_CURRENT_BINARY_DIR}/fake-volamos")
set_target_properties(test_volamos PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_dependencies(test_volamos fake_volamos)
add_test(NAME volamos COMMAND test_volamos)

# the C FFP (lib/ffp) against the ROM's mathffp.library: every result and condition code of
# the committed reference data (tests/data/ffp-rom-reference.bin, tools/ffpref)
get_filename_component(ffp_repo ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
add_executable(test_ffp test_ffp.cpp)
target_link_libraries(test_ffp PRIVATE lib_ffp lib_ffpref snitch::snitch)
target_compile_definitions(test_ffp PRIVATE FFP_REFERENCE="${ffp_repo}/tests/data/ffp-rom-reference.bin")
target_compile_options(test_ffp PRIVATE -Wall -Wextra)
set_target_properties(test_ffp PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME ffp COMMAND test_ffp)

# the expression matrix's model, classes and committed tests (lib/exprmatrix; exprmatrix is
# in the list above): snitch programs
foreach(t exprmatrix_model exprmatrix_classify exprmatrix_expect)
	add_executable(test_${t} test_${t}.cpp)
	target_link_libraries(test_${t} PRIVATE lib_exprmatrix snitch::snitch)
	target_compile_options(test_${t} PRIVATE -Wall -Wextra)
	set_target_properties(test_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME ${t} COMMAND test_${t})
endforeach()
# the model's rules of type-system-rework with a deliberately wrong expectation
# (the hidden case [tsr-broken]): must fail
add_test(NAME exprmatrix_model_tsr_broken COMMAND test_exprmatrix_model "[tsr-broken]")
set_tests_properties(exprmatrix_model_tsr_broken PROPERTIES WILL_FAIL TRUE)

# the readable tables of the type rules of an expression (lib/exprtype_tables):
# the classes of the page of type-system-rework, the model's against the
# compiler's; the tables of the flow against exprtype.tsv, the rows of
# exprtype.c's decisions
get_filename_component(tests_repo ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
add_executable(test_exprtables test_exprtables.cpp)
target_link_libraries(test_exprtables PRIVATE lib_exprtype_tables snitch::snitch)
target_compile_definitions(test_exprtables PRIVATE
	EXPRTYPE_TSV="${tests_repo}/programs/blitz2/tests/host/exprtype.tsv")
target_compile_options(test_exprtables PRIVATE -Wall -Wextra)
set_target_properties(test_exprtables PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME exprtables COMMAND test_exprtables)
# the token list (lib/toklist; toklist is in the list above): also the
# compiler's own list, programs/blitz2/src/toklist.h
target_compile_definitions(test_toklist PRIVATE TOKLIST_H="${tests_repo}/programs/blitz2/src/toklist.h")

# the matrix of the run configuration of the Blitz tests (lib/testconf;
# testconf is in the list above): snitch programs
foreach(t testmatrix testassert)
	add_executable(test_${t} test_${t}.cpp)
	target_link_libraries(test_${t} PRIVATE lib_testconf snitch::snitch)
	target_compile_options(test_${t} PRIVATE -Wall -Wextra)
	set_target_properties(test_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME ${t} COMMAND test_${t})
endforeach()
# the preprocessor's test also holds the example of tests/README.md
target_compile_definitions(test_testpp PRIVATE
	TESTPP_README="${CMAKE_CURRENT_SOURCE_DIR}/../../tests/README.md"
	TESTPP_NUMBERING="${CMAKE_CURRENT_SOURCE_DIR}/../../tests/blitz2/model-numbering.test.bas")
# the form of the Blitz test sources (lib/testpp, testform.c)
add_executable(test_testform test_testform.cpp)
target_link_libraries(test_testform PRIVATE lib_testpp snitch::snitch)
target_compile_options(test_testform PRIVATE -Wall -Wextra)
set_target_properties(test_testform PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME testform COMMAND test_testform)
# the driver of a run (lib/testpp, testdriver.c)
add_executable(test_testdriver test_testdriver.cpp)
target_link_libraries(test_testdriver PRIVATE lib_testpp snitch::snitch)
target_compile_options(test_testdriver PRIVATE -Wall -Wextra)
set_target_properties(test_testdriver PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME testdriver COMMAND test_testdriver)
# the examples of tests/README.md, "The run configuration"
add_executable(test_testconf_readme test_testconf_readme.cpp)
target_link_libraries(test_testconf_readme PRIVATE lib_testconf snitch::snitch)
target_compile_definitions(test_testconf_readme PRIVATE
	TESTCONF_README="${CMAKE_CURRENT_SOURCE_DIR}/../../tests/README.md")
target_compile_options(test_testconf_readme PRIVATE -Wall -Wextra)
set_target_properties(test_testconf_readme PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME testconf_readme COMMAND test_testconf_readme)
# the file of the measured COST (lib/teststats, testcosts.c) is tested with the statistics
target_link_libraries(test_teststats PRIVATE lib_testcosts)

# the judge of the library tests (lib/libscmp; libscmp), the raw block
# observations (NAME.bin; libscmp_bin) and the order of the expected data's
# writers (libscmp_sorted; libscmp_sort): snitch programs
foreach(t libscmp libscmp_bin libscmp_sort)
	add_executable(test_${t} test_${t}.cpp)
	target_link_libraries(test_${t} PRIVATE lib_libscmp snitch::snitch)
	target_compile_options(test_${t} PRIVATE -Wall -Wextra)
	set_target_properties(test_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME ${t} COMMAND test_${t})
endforeach()

# the sessions' supervisors (no emulator: the test is its own fake Amiberry)
add_executable(test_amiga_emulation_supervisor test_amiga_emulation_supervisor.cpp)
target_link_libraries(test_amiga_emulation_supervisor PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_supervisor PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_supervisor PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_supervisor COMMAND test_amiga_emulation_supervisor)
# the label emulator keeps it out of the host preset: it needs 40 s (its limits
# are real seconds), more than the rest of the host tests together; it runs
# in host_emulator, so in all, emulator and coverage, and needs no Amiberry
set_tests_properties(amiga_emulation_supervisor PROPERTIES LABELS emulator)

# collecting the coverage files of a session (no emulator)
add_executable(test_amiga_emulation_cov test_amiga_emulation_cov.cpp)
target_link_libraries(test_amiga_emulation_cov PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_include_directories(test_amiga_emulation_cov PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../shared/cov)
target_compile_options(test_amiga_emulation_cov PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_cov PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_cov COMMAND test_amiga_emulation_cov)

add_executable(test_blitzlib_compare test_blitzlib_compare.cpp)
target_link_libraries(test_blitzlib_compare PRIVATE lib_blitzlib lib_hunk snitch::snitch)
target_compile_options(test_blitzlib_compare PRIVATE -Wall -Wextra)
set_target_properties(test_blitzlib_compare PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitzlib_compare COMMAND test_blitzlib_compare)

# with the emulator (label emulator; skipped without Amiberry or the
# emulation data in amiga-emulation/): four runs, in parallel as far as
# emulator slots are free, else one after the other - four sessions and
# the one of the orphan check, each maybe waiting for a slot
add_executable(test_amiga_emulation_run test_amiga_emulation_run.cpp)
target_link_libraries(test_amiga_emulation_run PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_run PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_run PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_run COMMAND test_amiga_emulation_run)
math(EXPR limit "300 + 5 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_run PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# a program that halts the emulated CPU: the session ends as halt, long
# before its limit
add_executable(test_amiga_emulation_halt test_amiga_emulation_halt.cpp)
target_link_libraries(test_amiga_emulation_halt PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_halt PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_halt PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_halt COMMAND test_amiga_emulation_halt)
math(EXPR limit "120 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_halt PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# the crash check in the mode on: crashing programs (a division by zero, one in the first
# instruction after a restore, an address error on the a500, a dead-end alert, a recoverable one
# with end_on_alert) end their sessions as crash soon after; a program's own trap code, a
# recoverable alert, a session without the check and a job that ends in the grace do not
add_executable(test_amiga_emulation_crash test_amiga_emulation_crash.cpp)
target_link_libraries(test_amiga_emulation_crash PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_crash PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_crash PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_crash COMMAND test_amiga_emulation_crash)
math(EXPR limit "400 + 9 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_crash PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# the hang check (params.hang_after): a program that loops for ever ends its
# session as a timeout after hang_after seconds of silence; a job that
# keeps writing, or a session without hang_after, does not
add_executable(test_amiga_emulation_hang test_amiga_emulation_hang.cpp)
target_link_libraries(test_amiga_emulation_hang PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_hang PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_hang PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_hang COMMAND test_amiga_emulation_hang)
math(EXPR limit "300 + 3 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_hang PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# the A500 machines (Kickstart 1.3), one run after the other
add_executable(test_amiga_emulation_a500 test_amiga_emulation_a500.cpp)
target_link_libraries(test_amiga_emulation_a500 PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_a500 PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_a500 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_a500 COMMAND test_amiga_emulation_a500)
math(EXPR limit "200 + 2 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_a500 PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# the snapshot mode (save, restore in a new process, a changed hardfile, a
# corrupted state, cold), in a slot directory of its own while it holds
# one of the shared slots
add_executable(test_amiga_emulation_snapshot test_amiga_emulation_snapshot.cpp)
target_link_libraries(test_amiga_emulation_snapshot PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_snapshot PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_snapshot PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
get_filename_component(emulation_dir ${AMIGA_EMULATION_DIR} ABSOLUTE)
target_compile_definitions(test_amiga_emulation_snapshot PRIVATE
	TEST_EMULATION_DIR="${emulation_dir}")
add_test(NAME amiga_emulation_snapshot COMMAND test_amiga_emulation_snapshot)
math(EXPR limit "360 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_snapshot PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})
# two sessions joined in start order: the first hangs until its limit, the
# second (first-save) runs its job meanwhile; it holds two shared slots
add_executable(test_amiga_emulation_join_order test_amiga_emulation_join_order.cpp)
target_link_libraries(test_amiga_emulation_join_order PRIVATE lib_amiga_emulation lib_hunk snitch::snitch)
target_compile_options(test_amiga_emulation_join_order PRIVATE -Wall -Wextra)
set_target_properties(test_amiga_emulation_join_order PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME amiga_emulation_join_order COMMAND test_amiga_emulation_join_order)
math(EXPR limit "120 + 2 * ${EMULATION_QUEUE_WAIT}")
set_tests_properties(amiga_emulation_join_order PROPERTIES
	LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# the .xtra model of shared/xtra (lib_xtra): snitch programs, one per file
foreach(t xtra_load xtra_blitz2 xtra_bb22 xtra_ab3 xtra_ab3_update xtra_ab3_binary
		xtra_mode)
	add_executable(test_${t} test_${t}.cpp)
	target_link_libraries(test_${t} PRIVATE lib_xtra snitch::snitch)
	target_compile_options(test_${t} PRIVATE -Wall -Wextra)
	set_target_properties(test_${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME ${t} COMMAND test_${t})
endforeach()

# the command line of blitz2-ab3 (shared/ab3job, lib_ab3job)
add_executable(test_ab3args test_ab3args.cpp)
target_link_libraries(test_ab3args PRIVATE lib_ab3job snitch::snitch)
target_compile_options(test_ab3args PRIVATE -Wall -Wextra)
set_target_properties(test_ab3args PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME ab3args COMMAND test_ab3args)

# the tokeniser of shared/tokenizer (lib_tokenizer)
add_executable(test_tokenizer test_tokenizer.cpp)
target_link_libraries(test_tokenizer PRIVATE lib_tokenizer snitch::snitch)
target_compile_options(test_tokenizer PRIVATE -Wall -Wextra)
set_target_properties(test_tokenizer PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME tokenizer COMMAND test_tokenizer)

# the codec of the Blitz test library's result file (shared/basictest,
# lib_basictest)
add_executable(test_basictest test_basictest.cpp)
target_link_libraries(test_basictest PRIVATE lib_basictest snitch::snitch)
target_compile_options(test_basictest PRIVATE -Wall -Wextra)
set_target_properties(test_basictest PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME basictest COMMAND test_basictest)
# the macro text of the drivers (shared/basictest/macros.bas)
add_executable(test_basictest_macros test_basictest_macros.cpp)
target_link_libraries(test_basictest_macros PRIVATE snitch::snitch)
target_compile_definitions(test_basictest_macros PRIVATE
	BASICTEST_MACROS="${CMAKE_CURRENT_SOURCE_DIR}/../../shared/basictest/macros.bas")
target_compile_options(test_basictest_macros PRIVATE -Wall -Wextra)
set_target_properties(test_basictest_macros PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME basictest_macros COMMAND test_basictest_macros)
# the result file examples of tests/README.md (lib_basictest)
add_executable(test_basictest_readme test_basictest_readme.cpp)
target_link_libraries(test_basictest_readme PRIVATE lib_basictest snitch::snitch)
target_compile_definitions(test_basictest_readme PRIVATE
	BASICTEST_README="${CMAKE_CURRENT_SOURCE_DIR}/../../tests/README.md")
target_compile_options(test_basictest_readme PRIVATE -Wall -Wextra)
set_target_properties(test_basictest_readme PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME basictest_readme COMMAND test_basictest_readme)

# the check of SNAP:waitjob (static_assert in amiga_emulation.c) with
# waiters assembled the wrong way
add_test(NAME amiga_emulation_waiter_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DVASM=${AMIGA_EMULATION_VASM} -DSRC=${CMAKE_CURRENT_SOURCE_DIR}/../lib/amiga_emulation
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/waiter-broken -DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/waiter_broken.cmake
	-P ${WITH_WORKDIR})

# testinfo stats on a run with sessions ended by the crash check (end=crash, crash=V5) and a
# broken crash= value (broken input): the crash counted in its column, the broken line reported
# (exit status 1, "problems", on stderr before the tables), the rest counted
add_test(NAME testinfo_stats_crash COMMAND testinfo stats ${CMAKE_CURRENT_SOURCE_DIR}/data/testinfo/crash.xml)
set_tests_properties(testinfo_stats_crash PROPERTIES PASS_REGULAR_EXPRESSION
	"output line 3: bad @stat line \\(crash: not V and a vector or A and 8 hex digits\\).*problems in 1 of 1 files.*compiler_constdiv_byte +ref +1 +restored +4\\.1 +4\\.1 +0\\.0 +0 +1 +30 +REPRODUCED.*compiler_constdiv_byte +port +1 +restored ")

# amiga_run --purge-snapshots [OWNER] (by hand): without a slot directory
# it does nothing and succeeds; without OWNER it takes
# $AMIGA_EMULATION_OWNER, unset the snapshots without owner; an empty
# OWNER or a second argument is a usage error.  The purge itself:
# test_amiga_emulation (snapshot_purge).
add_test(NAME amiga_run_purge_no_dir COMMAND amiga_run --purge-snapshots /no/such/build)
set_tests_properties(amiga_run_purge_no_dir PROPERTIES
	ENVIRONMENT XDG_RUNTIME_DIR=${CMAKE_CURRENT_BINARY_DIR}/purge-no-such-runtime-dir
	PASS_REGULAR_EXPRESSION "no snapshot directory, nothing to purge")
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/purge-runtime-dir/amiga-emulation-slots)
add_test(NAME amiga_run_purge_default_owner COMMAND amiga_run --purge-snapshots)
set_tests_properties(amiga_run_purge_default_owner PROPERTIES
	ENVIRONMENT "XDG_RUNTIME_DIR=${CMAKE_CURRENT_BINARY_DIR}/purge-runtime-dir;AMIGA_EMULATION_OWNER=/no/such/build"
	PASS_REGULAR_EXPRESSION "0 snapshots of /no/such/build removed")
add_test(NAME amiga_run_purge_no_owner COMMAND ${CMAKE_COMMAND} -E env --unset=AMIGA_EMULATION_OWNER
	XDG_RUNTIME_DIR=${CMAKE_CURRENT_BINARY_DIR}/purge-runtime-dir $<TARGET_FILE:amiga_run> --purge-snapshots)
set_tests_properties(amiga_run_purge_no_owner PROPERTIES
	PASS_REGULAR_EXPRESSION "0 snapshots of no owner removed")
add_test(NAME amiga_run_purge_empty_owner COMMAND amiga_run --purge-snapshots "")
set_tests_properties(amiga_run_purge_empty_owner PROPERTIES WILL_FAIL ON)
add_test(NAME amiga_run_purge_two_owners COMMAND amiga_run --purge-snapshots /a /b)
set_tests_properties(amiga_run_purge_two_owners PROPERTIES WILL_FAIL ON)

# covsel's tests embed the rules of testinfo select (tools/testinfo/rules.txt)
target_compile_definitions(test_covsel PRIVATE COVSEL_RULES="${CMAKE_CURRENT_SOURCE_DIR}/../testinfo/rules.txt")

# blitzlib cmdref on a file that is no library: an error, exit status 1
add_test(NAME cmdref_not_a_library COMMAND blitzlib cmdref --group acidlibs --name x
	${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt)
set_tests_properties(cmdref_not_a_library PROPERTIES WILL_FAIL TRUE)

# results prev (the library files against the prev build) on two small build
# directories made here: cur differs from prev in libs/acidlibs/2dlib.obj
foreach(b cur prev)
	file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/${b}/blitz2/acidlibs "acidlibs")
	file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/${b}/libs/acidlibs/gfxlib.obj "gfxlib")
endforeach()
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/cur/libs/acidlibs/2dlib.obj "changed")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/prev/libs/acidlibs/2dlib.obj "2dlib")
set(prevcmp_dirs ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/cur ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/prev)
# a difference that is not intended fails and names the file
add_test(NAME prevcmp_changed COMMAND results prev ${prevcmp_dirs})
set_tests_properties(prevcmp_changed PROPERTIES WILL_FAIL ON)
add_test(NAME prevcmp_changed_names COMMAND results prev ${prevcmp_dirs})
set_tests_properties(prevcmp_changed_names PROPERTIES
	PASS_REGULAR_EXPRESSION "DIFFERS libs/acidlibs/2dlib.obj\n")
# ... passes when it is intended (all, or the file named)
add_test(NAME prevcmp_intended_all COMMAND results prev --all ${prevcmp_dirs})
add_test(NAME prevcmp_intended_file
	COMMAND results prev --intended libs/acidlibs/2dlib.obj ${prevcmp_dirs})
# an intended entry for a file that is the same fails
add_test(NAME prevcmp_stale COMMAND results prev --intended libs/acidlibs/2dlib.obj
	--intended libs/acidlibs/gfxlib.obj ${prevcmp_dirs})
set_tests_properties(prevcmp_stale PROPERTIES WILL_FAIL ON)
add_test(NAME prevcmp_stale_names COMMAND results prev --intended libs/acidlibs/2dlib.obj
	--intended libs/acidlibs/gfxlib.obj ${prevcmp_dirs})
set_tests_properties(prevcmp_stale_names PROPERTIES
	PASS_REGULAR_EXPRESSION "STALE libs/acidlibs/gfxlib.obj")
# no prev build: the message (the exit status 77 skips prev_results)
add_test(NAME prevcmp_no_prev COMMAND results prev ${CMAKE_CURRENT_BINARY_DIR}/prevcmp/cur
	${CMAKE_CURRENT_BINARY_DIR}/prevcmp/no-such-build)
set_tests_properties(prevcmp_no_prev PROPERTIES PASS_REGULAR_EXPRESSION "no-such-build: no prev build")
# an entry of the corpus or ted_ab (PREV_INTENDED, lib/previntended) is
# checked for its syntax and otherwise left to those tests: it does not make
# a library file stale; a malformed one is refused
add_test(NAME prevcmp_corpus_entry COMMAND results prev --intended libs/acidlibs/2dlib.obj
	--intended corpus:t01 --intended ted_ab:open:Cc-Pc ${prevcmp_dirs})
add_test(NAME prevcmp_malformed_entry COMMAND results prev --intended corpus:
	--intended libs/acidlibs/2dlib.obj ${prevcmp_dirs})
set_tests_properties(prevcmp_malformed_entry PROPERTIES WILL_FAIL ON)
add_test(NAME prevcmp_malformed_entry_names COMMAND results prev --intended corpuss:t01 ${prevcmp_dirs})
set_tests_properties(prevcmp_malformed_entry_names PROPERTIES
	PASS_REGULAR_EXPRESSION "PREV_INTENDED entry \"corpuss:t01\": unknown test")

# results exe-same: "NA" is the trap #1 word (4E41), so a text file stands for an executable.
# The same code with other trap blocks is the same; other code, another length or a file
# that is not there is not
set(exesame ${CMAKE_CURRENT_BINARY_DIR}/exesame)
file(WRITE ${exesame}/a.exe "xxNA12345678yy")
file(WRITE ${exesame}/b.exe "xxNA87654321yy")
file(WRITE ${exesame}/code.exe "xxNA12345678yz")
file(WRITE ${exesame}/short.exe "xxNA12345678y")
add_test(NAME exesame_trap_block COMMAND results exe-same ${exesame}/a.exe ${exesame}/b.exe)
add_test(NAME exesame_code COMMAND results exe-same ${exesame}/a.exe ${exesame}/code.exe)
set_tests_properties(exesame_code PROPERTIES WILL_FAIL ON)
add_test(NAME exesame_code_offset COMMAND results exe-same ${exesame}/a.exe ${exesame}/code.exe)
set_tests_properties(exesame_code_offset PROPERTIES
	PASS_REGULAR_EXPRESSION "\\(14 and 14 bytes\\), first at offset 13")
add_test(NAME exesame_length COMMAND results exe-same ${exesame}/a.exe ${exesame}/short.exe)
set_tests_properties(exesame_length PROPERTIES WILL_FAIL ON)
add_test(NAME exesame_missing COMMAND results exe-same ${exesame}/a.exe ${exesame}/none.exe)
set_tests_properties(exesame_missing PROPERTIES
	PASS_REGULAR_EXPRESSION "cannot read [^\n]*none.exe")

# results libs-compare (the judge of the library tests, lib/libscmp) on
# fake runs and expected data made here: the right run passes, each broken
# run or expected file fails with its message (the logic in detail:
# test_libscmp.cpp)
set(lc ${CMAKE_CURRENT_BINARY_DIR}/libscmp)
set(lc_head "# capture prog 1\n")
set(lc_exp "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1 [orig]\t$00000001\n"
	"r|find||1 [fixed #7]\t$00000000\nBLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/exp/prog.txt ${lc_exp})
file(WRITE ${lc}/exp/other.txt "# capture other 1\nr|c||1\t$0\n")
file(WRITE ${lc}/run-right/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000000\n"
	"BLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/run-right/other.txt "# capture other 1\nr|c||1\t$0\n")
file(WRITE ${lc}/run-orig/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000001\n"
	"BLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/run-value/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000004\nr|find||1\t$00000000\n"
	"BLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/run-missing/prog.txt "${lc_head}r|find||1\t$00000000\nBLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/run-added/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000000\n"
	"BLOCK:2\t4096 0BADF00D first=x\nr|new||1\t$5\n")
file(WRITE ${lc}/run-block/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000000\n"
	"BLOCK:2\t4096 0BADF00E first=x\n")
file(WRITE ${lc}/run-fixed/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000001\n"
	"BLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/exp-malformed/prog.txt "${lc_exp}r|ldiv d0|$7 $2|1\t$00000003\n")
file(WRITE ${lc}/exp-ambiguous/prog.txt "${lc_exp}r|find||1\t$00000000\n")
file(WRITE ${lc}/exp-qualifier/prog.txt "${lc_exp}r|c||1 [fix #7]\t$0\n")
add_test(NAME libs_compare_right COMMAND results libs-compare ${lc}/run-right ${lc}/exp --set obj)
add_test(NAME libs_compare_right_orig COMMAND results libs-compare ${lc}/run-orig ${lc}/exp --set orig
	--only prog)
# the filter: other differs, prog alone passes
add_test(NAME libs_compare_only COMMAND results libs-compare ${lc}/run-value ${lc}/exp --set obj
	--only other)
set_tests_properties(libs_compare_only PROPERTIES WILL_FAIL ON)
add_test(NAME libs_compare_only_names COMMAND results libs-compare ${lc}/run-value ${lc}/exp --set obj
	--only other)
set_tests_properties(libs_compare_only_names PROPERTIES PASS_REGULAR_EXPRESSION "other: no output of the run")
# a broken input: fails (exit status 1 or 2) and names the case (RE)
function(libs_compare_wrong name run exp set re)
	add_test(NAME libs_compare_wrong_${name} COMMAND results libs-compare ${lc}/${run} ${lc}/${exp}
		--set ${set} --only prog)
	set_tests_properties(libs_compare_wrong_${name} PROPERTIES WILL_FAIL ON)
	add_test(NAME libs_compare_wrong_${name}_names COMMAND results libs-compare ${lc}/${run}
		${lc}/${exp} --set ${set} --only prog)
	set_tests_properties(libs_compare_wrong_${name}_names PROPERTIES PASS_REGULAR_EXPRESSION "${re}")
endfunction()
libs_compare_wrong(value run-value exp obj
	"prog: r\\|ldiv d0\\|\\$7 \\$2\\|1: expected \\$00000003, got \\$00000004")
libs_compare_wrong(missing run-missing exp obj
	"prog: r\\|ldiv d0\\|\\$7 \\$2\\|1: missing \\(expected \\$00000003\\)")
libs_compare_wrong(added run-added exp obj "prog: r\\|new\\|\\|1: added \\(got \\$5\\)")
libs_compare_wrong(block run-block exp obj
	"prog: BLOCK:2 \\(observations 4097..8192\\): expected 4096 0BADF00D first=x, got 4096 0BADF00E")
# the port regressed: the [fixed #7] case fails
libs_compare_wrong(fixed run-fixed exp obj
	"prog: r\\|find\\|\\|1 \\[fixed #7\\]: expected \\$00000000, got \\$00000001")
# the original's value changed: the [orig] case fails
libs_compare_wrong(orig run-right exp orig
	"prog: r\\|find\\|\\|1 \\[orig\\]: expected \\$00000001, got \\$00000000")
libs_compare_wrong(malformed run-right exp-malformed obj
	"exp-malformed/prog.txt:6: duplicate key r\\|ldiv d0\\|\\$7 \\$2\\|1 \\(first at line 2\\)")
libs_compare_wrong(ambiguous run-right exp-ambiguous obj
	"exp-ambiguous/prog.txt:6: r\\|find\\|\\|1 is unqualified and qualified")
libs_compare_wrong(qualifier run-right exp-qualifier obj "exp-qualifier/prog.txt:6: unknown qualifier")
# a block place without the run's NAME.bin (the raw block file: its
# records are tested from memory in test_libscmp_bin.cpp); libs-dump of a
# block no NAME.bin has
file(WRITE ${lc}/run-nobin/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000000\n"
	"BLOCK:2\t4096 in prog.bin\n")
libs_compare_wrong(nobin run-nobin exp obj
	"run-nobin/prog.txt:4: a block case in prog.bin, which is missing")
add_test(NAME libs_dump_none COMMAND results libs-dump ${lc}/run-nobin BLOCK:2)
set_tests_properties(libs_dump_none PROPERTIES WILL_FAIL ON)
add_test(NAME libs_dump_none_names COMMAND results libs-dump ${lc}/run-nobin BLOCK:2)
set_tests_properties(libs_dump_none_names PROPERTIES PASS_REGULAR_EXPRESSION
	"libs-dump BLOCK:2: in no NAME.bin of [^\n]*run-nobin")

# results libs-accept on two recording runs that differ in one case: "test
# not deterministic" names the case, and the expected data (a copy of
# exp/prog.txt) stays as it was; a run with a lost register is refused
file(WRITE ${lc}/accept/exp/prog.txt ${lc_exp})
file(WRITE ${lc}/accept/run2/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|find||1\t$00000002\n"
	"BLOCK:2\t4096 0BADF00D first=x\n")
file(WRITE ${lc}/accept/lost/prog.txt "${lc_head}r|ldiv d0|$7 $2|1\t$00000003\nr|ldiv||1\tlost d3\n")
add_test(NAME libs_accept_nondeterministic COMMAND results libs-accept ${lc}/run-orig ${lc}/accept/run2
	${lc}/accept/exp --only prog)
set_tests_properties(libs_accept_nondeterministic PROPERTIES FIXTURES_SETUP libs_accept_nd
	PASS_REGULAR_EXPRESSION "test not deterministic: prog\nprog: r\\|find\\|\\|1: run 1 \\$00000001, run 2 \\$00000002\n.*libs-accept: nothing written")
add_test(NAME libs_accept_nondeterministic_unchanged COMMAND ${CMAKE_COMMAND} -E compare_files
	${lc}/accept/exp/prog.txt ${lc}/exp/prog.txt)
set_tests_properties(libs_accept_nondeterministic_unchanged PROPERTIES FIXTURES_REQUIRED libs_accept_nd)
add_test(NAME libs_accept_lost COMMAND results libs-accept ${lc}/accept/lost ${lc}/accept/lost
	${lc}/accept/exp --only prog)
set_tests_properties(libs_accept_lost PROPERTIES WILL_FAIL ON)
add_test(NAME libs_accept_lost_names COMMAND results libs-accept ${lc}/accept/lost ${lc}/accept/lost
	${lc}/accept/exp --only prog)
set_tests_properties(libs_accept_lost_names PROPERTIES
	PASS_REGULAR_EXPRESSION "prog: r\\|ldiv\\|\\|1: lost d3: the original does not keep a stated register")

# results libs-update --new N (the expected data of a program of the port
# only, in detail: test_libscmp.cpp accept_dirs): an issue number 0 is
# refused before anything is read
add_test(NAME libs_update_new_wrong COMMAND results libs-update ${lc}/run-right ${lc}/new-exp
	--only prog --new 0)
set_tests_properties(libs_update_new_wrong PROPERTIES WILL_FAIL ON)
add_test(NAME libs_update_new_wrong_names COMMAND results libs-update ${lc}/run-right ${lc}/new-exp
	--only prog --new 0)
set_tests_properties(libs_update_new_wrong_names PROPERTIES PASS_REGULAR_EXPRESSION
	"libs-update: --new 0: not an issue number")

# results libs-sort (the writers' order, in detail: test_libscmp_sort.cpp)
# on a malformed file: refused with its line, nothing written
file(WRITE ${lc}/sort/prog.txt "${lc_head}r|c||1\t$0\nr|c||1 [fixed #7]\t$5\n")
add_test(NAME libs_sort_malformed COMMAND results libs-sort ${lc}/sort)
set_tests_properties(libs_sort_malformed PROPERTIES WILL_FAIL ON)
add_test(NAME libs_sort_malformed_names COMMAND results libs-sort ${lc}/sort)
set_tests_properties(libs_sort_malformed_names PROPERTIES PASS_REGULAR_EXPRESSION
	"sort/prog.txt:3: r\\|c\\|\\|1 is unqualified and qualified[^\n]*\n0 files written, 0 unchanged")

# results fix-scope (design D12): the fix's own pair passes; a changed
# unqualified case, a changed case of another issue and a change without a
# "Fixes #N" line are named; a malformed file fails.  fix_scope_target: the
# target's script (cmake/fix-scope.cmake) on a throwaway git repository
# (the library expected data, a bug-orig test and the corpus expected data).
file(WRITE ${lc}/scope/base/prog.txt "${lc_head}r|c||1\t$0\nr|d||1\t$1\nr|p||1 [orig]\t$3\n"
	"r|p||1 [fixed #8]\t$4\n")
file(WRITE ${lc}/scope/own/prog.txt "${lc_head}r|c||1 [orig]\t$0\nr|c||1 [fixed #7]\t$5\nr|d||1\t$1\n"
	"r|p||1 [orig]\t$3\nr|p||1 [fixed #8]\t$4\n")
file(WRITE ${lc}/scope/other/prog.txt "${lc_head}r|c||1 [orig]\t$0\nr|c||1 [fixed #7]\t$5\nr|d||1\t$2\n"
	"r|p||1 [orig]\t$3\nr|p||1 [fixed #8]\t$6\n")
file(WRITE ${lc}/scope/malformed/prog.txt "${lc_head}r|c||1\t$0\nr|c||1 [fixed #7]\t$5\n")
file(WRITE ${lc}/scope/log.txt "fix: c\n\nFixes #7\n")
file(WRITE ${lc}/scope/nolog.txt "fix: c\n\nNo issue.\n")
add_test(NAME fix_scope_own COMMAND results fix-scope --log ${lc}/scope/log.txt ${lc}/scope/base
	${lc}/scope/own)
# --fixes more than once: every one is an issue of the branch
add_test(NAME fix_scope_two_fixes COMMAND results fix-scope --fixes 9 --fixes 7 ${lc}/scope/base
	${lc}/scope/own)
set_tests_properties(fix_scope_two_fixes PROPERTIES PASS_REGULAR_EXPRESSION
	"cases changed in 1 programs, 0 not of the issues #9, #7\n")
# the same cases in another order (a re-sort with libs-sort): no case
# changed, also without a "Fixes #N" line
file(WRITE ${lc}/scope/reordered/prog.txt "${lc_head}r|p||1 [fixed #8]\t$4\nr|d||1\t$1\n"
	"r|p||1 [orig]\t$3\nr|c||1\t$0\n")
add_test(NAME fix_scope_reordered COMMAND results fix-scope --log ${lc}/scope/nolog.txt
	${lc}/scope/base ${lc}/scope/reordered)
set_tests_properties(fix_scope_reordered PROPERTIES PASS_REGULAR_EXPRESSION
	"fix-scope: 0 cases changed in 0 programs, 0 not of the issues")
# a case of the original only ([orig #N], the fix of #469 in
# rwe_popupwinlib): the fix's own case with "Fixes #469"; an [orig] case
# that becomes [orig #469] with its value changes no case, also without a
# "Fixes #N" line
file(WRITE ${lc}/scope/orig-n/base/prog.txt "${lc_head}r|b||1\t$1\nr|w||1\t$2\n")
file(WRITE ${lc}/scope/orig-n/fix/prog.txt "${lc_head}r|b||1 [orig]\t$1\nr|b||1 [fixed #469]\t$3\n"
	"r|w||1 [orig #469]\t$2\n")
file(WRITE ${lc}/scope/orig-n/was/prog.txt "${lc_head}r|b||1 [orig]\t$1\nr|b||1 [fixed #469]\t$3\n"
	"r|w||1 [orig]\t$2\n")
add_test(NAME fix_scope_orig_n COMMAND results fix-scope --fixes 469 ${lc}/scope/orig-n/base
	${lc}/scope/orig-n/fix)
set_tests_properties(fix_scope_orig_n PROPERTIES PASS_REGULAR_EXPRESSION
	"fix-scope: 5 cases changed in 1 programs, 0 not of the issues #469\n")
add_test(NAME fix_scope_orig_n_other COMMAND results fix-scope --fixes 7 ${lc}/scope/orig-n/base
	${lc}/scope/orig-n/fix)
set_tests_properties(fix_scope_orig_n_other PROPERTIES PASS_REGULAR_EXPRESSION
	"prog: r\\|w\\|\\|1 \\[orig #469\\]: added \\(\\$2\\)\n")
add_test(NAME fix_scope_orig_n_requalified COMMAND results fix-scope --log ${lc}/scope/nolog.txt
	${lc}/scope/orig-n/was ${lc}/scope/orig-n/fix)
set_tests_properties(fix_scope_orig_n_requalified PROPERTIES PASS_REGULAR_EXPRESSION
	"fix-scope: 0 cases changed in 0 programs, 0 not of the issues")
foreach(t
		"unqualified;--fixes;7;other;prog: r\\|d\\|\\|1: changed \\(\\$1 -> \\$2\\)"
		"other_issue;--fixes;7;other;prog: r\\|p\\|\\|1 \\[fixed #8\\]: changed \\(\\$4 -> \\$6\\)"
		"no_fixes;--log;${lc}/scope/nolog.txt;own;prog: r\\|c\\|\\|1 \\[fixed #7\\]: added \\(\\$5\\)"
		"malformed;--fixes;7;malformed;malformed/prog.txt:3: r\\|c\\|\\|1 is unqualified and qualified")
	list(GET t 0 name)
	list(GET t 1 opt)
	list(GET t 2 arg)
	list(GET t 3 branch)
	list(GET t 4 re)
	add_test(NAME fix_scope_wrong_${name} COMMAND results fix-scope ${opt} ${arg} ${lc}/scope/base
		${lc}/scope/${branch})
	set_tests_properties(fix_scope_wrong_${name} PROPERTIES WILL_FAIL ON)
	add_test(NAME fix_scope_wrong_${name}_names COMMAND results fix-scope ${opt} ${arg} ${lc}/scope/base
		${lc}/scope/${branch})
	set_tests_properties(fix_scope_wrong_${name}_names PROPERTIES PASS_REGULAR_EXPRESSION "${re}")
endforeach()
# the same for the bug-orig tests (--bug-orig: trees of tests/bug-orig,
# lib/bugorigcmp): base has the open tests t1 and t3 and t2 fixed by #8;
# the fix of #7 adds "; @fixed-orig #7" to t1 and changes its ID.expect (passes
# with Fixes #7); the same with t2's ID.expect changed too, or t3's (an open
# test), names that test's case; without a "Fixes #N" line every changed
# case is named; a malformed ID.expect fails.
set(bo ${lc}/bug-orig)
set(bo_orig "# the original\n[session]\ndone\n[run]\n42\nrc=0\n")
function(bo_tree tree)
	cmake_parse_arguments(PARSE_ARGV 1 a "" "T1_HEAD;T1_EXPECT;T2_EXPECT;T3_EXPECT" "")
	file(REMOVE_RECURSE ${bo}/${tree})
	file(WRITE ${bo}/${tree}/compiler/t1.bas "; t1\n${a_T1_HEAD}Print 41\n")
	file(WRITE ${bo}/${tree}/compiler/t1.expect "${a_T1_EXPECT}")
	file(WRITE ${bo}/${tree}/compiler/t1.orig "${bo_orig}")
	file(WRITE ${bo}/${tree}/libs/t2.bas "; t2\n; @fixed-orig #8\nPrint 41\n")
	file(WRITE ${bo}/${tree}/libs/t2.expect "${a_T2_EXPECT}")
	file(WRITE ${bo}/${tree}/libs/t2.orig "${bo_orig}")
	file(WRITE ${bo}/${tree}/libs/t3.bas "; t3\nPrint 41\n")
	file(WRITE ${bo}/${tree}/libs/t3.expect "${a_T3_EXPECT}")
	file(WRITE ${bo}/${tree}/libs/t3.orig "${bo_orig}")
	file(WRITE ${bo}/${tree}/selftest/junk.bas "; not a test of the tree\n")
endfunction()
set(e41 "[run]\n41\nrc=0\n")
set(e43 "[run]\n43\nrc=0\n")
bo_tree(base T1_EXPECT "${e41}" T2_EXPECT "${e41}" T3_EXPECT "${e41}")
bo_tree(own T1_HEAD "; @fixed-orig #7\n" T1_EXPECT "${e43}" T2_EXPECT "${e41}" T3_EXPECT "${e41}")
bo_tree(other_fixed T1_HEAD "; @fixed-orig #7\n" T1_EXPECT "${e43}" T2_EXPECT "${e43}" T3_EXPECT "${e41}")
bo_tree(other_open T1_HEAD "; @fixed-orig #7\n" T1_EXPECT "${e43}" T2_EXPECT "${e41}" T3_EXPECT "${e43}")
bo_tree(malformed T1_HEAD "; @fixed-orig #7\n" T1_EXPECT "junk\n" T2_EXPECT "${e41}" T3_EXPECT "${e41}")
add_test(NAME fix_scope_bug_orig_own COMMAND results fix-scope --bug-orig --log ${lc}/scope/log.txt
	${bo}/base ${bo}/own)
set_tests_properties(fix_scope_bug_orig_own PROPERTIES PASS_REGULAR_EXPRESSION
	"fix-scope: bug-orig: [0-9]+ cases changed, 0 not of the issues #7\n")
foreach(t
		"other_fixed;--fixes;7;other_fixed;bug-orig: t2\\|run\\|\\|1 \\[fixed #8\\]: changed \\(\"41\\\\x0Arc=0\\\\x0A\" -> \"43\\\\x0Arc=0\\\\x0A\"\\)"
		"other_open;--fixes;7;other_open;bug-orig: t3\\|run\\|\\|1: changed"
		"no_fixes;--log;${lc}/scope/nolog.txt;own;bug-orig: t1\\|run\\|\\|1 \\[fixed #7\\]: added"
		"malformed;--fixes;7;malformed;malformed/compiler/t1\\.expect:1: text before the first \\[section\\]")
	list(GET t 0 name)
	list(GET t 1 opt)
	list(GET t 2 arg)
	list(GET t 3 branch)
	list(GET t 4 re)
	add_test(NAME fix_scope_bug_orig_wrong_${name} COMMAND results fix-scope --bug-orig ${opt} ${arg}
		${bo}/base ${bo}/${branch})
	set_tests_properties(fix_scope_bug_orig_wrong_${name} PROPERTIES WILL_FAIL ON)
	add_test(NAME fix_scope_bug_orig_wrong_${name}_names COMMAND results fix-scope --bug-orig ${opt}
		${arg} ${bo}/base ${bo}/${branch})
	set_tests_properties(fix_scope_bug_orig_wrong_${name}_names PROPERTIES PASS_REGULAR_EXPRESSION "${re}")
endforeach()
# the same for the corpus (--corpus: the expected data tests/corpus/expect,
# lib/corpusexpect): the fix of #6 turns corpus_runerr/t124_bitmaperr.out
# into its pair (passes with Fixes #6); the same with corpus/t01_int.out
# changed names corpus|t01_int|out|1; a new program is named as added; a
# malformed directory fails.
set(ce ${lc}/corpus)
function(ce_tree tree)
	cmake_parse_arguments(PARSE_ARGV 1 a "PAIR;NEW;MALFORMED" "T01" "")
	file(REMOVE_RECURSE ${ce}/${tree})
	file(WRITE ${ce}/${tree}/corpus/t01_int.out "${a_T01}")
	if(a_PAIR)
		file(WRITE ${ce}/${tree}/corpus_runerr/t124_bitmaperr.orig.out "requester\n\nrc=0\n")
		file(WRITE ${ce}/${tree}/corpus_runerr/t124_bitmaperr.fixed-6.out "requester\ntext\nrc=0\n")
	else()
		file(WRITE ${ce}/${tree}/corpus_runerr/t124_bitmaperr.out "requester\n\nrc=0\n")
	endif()
	if(a_NEW)
		file(WRITE ${ce}/${tree}/corpus/t900_new.out "new\nrc=0\n")
	endif()
	if(a_MALFORMED)
		file(WRITE ${ce}/${tree}/corpus/t01_int.orig.out "x\n")
	endif()
endfunction()
ce_tree(base T01 "1\nrc=0\n")
ce_tree(own PAIR T01 "1\nrc=0\n")
ce_tree(other PAIR T01 "2\nrc=0\n")
ce_tree(new PAIR NEW T01 "1\nrc=0\n")
ce_tree(malformed PAIR MALFORMED T01 "1\nrc=0\n")
add_test(NAME fix_scope_corpus_own COMMAND results fix-scope --corpus --fixes 6 ${ce}/base ${ce}/own)
set_tests_properties(fix_scope_corpus_own PROPERTIES PASS_REGULAR_EXPRESSION
	"fix-scope: corpus: 3 cases changed, 0 not of the issues #6\n")
foreach(t
		"other;other;corpus: corpus\\|t01_int\\|out\\|1: changed \\(bytes 7 fnv [0-9A-F]+ -> bytes 7 fnv [0-9A-F]+\\)"
		"new;new;corpus: corpus\\|t900_new\\|out\\|1: added \\(bytes 9 fnv [0-9A-F]+\\)"
		"malformed;malformed;malformed/corpus/t01_int\\.out and t01_int\\.orig\\.out: an unqualified and a qualified file")
	list(GET t 0 name)
	list(GET t 1 branch)
	list(GET t 2 re)
	add_test(NAME fix_scope_corpus_wrong_${name} COMMAND results fix-scope --corpus --fixes 6
		${ce}/base ${ce}/${branch})
	set_tests_properties(fix_scope_corpus_wrong_${name} PROPERTIES WILL_FAIL ON)
	add_test(NAME fix_scope_corpus_wrong_${name}_names COMMAND results fix-scope --corpus --fixes 6
		${ce}/base ${ce}/${branch})
	set_tests_properties(fix_scope_corpus_wrong_${name}_names PROPERTIES PASS_REGULAR_EXPRESSION "${re}")
endforeach()
add_test(NAME fix_scope_target COMMAND ${CMAKE_COMMAND} -DRESULTS=$<TARGET_FILE:results>
	-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/fix-scope.cmake
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/fix-scope-target
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/fix_scope_target.cmake -P ${WITH_WORKDIR})

# results bug-orig-accept (the recorded original of a bug-orig test from
# two recording runs, lib/bugorigcmp; its logic: test_bugorigcmp.cpp) on
# files: written, unchanged, refused (not deterministic, a wildcard that a
# run does not match) and malformed, the committed file unchanged then
add_test(NAME bug_orig_accept COMMAND ${CMAKE_COMMAND} -DRESULTS=$<TARGET_FILE:results>
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/bug-orig-accept
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/bug_orig_accept.cmake -P ${WITH_WORKDIR})
set_tests_properties(bug_orig_accept PROPERTIES PASS_REGULAR_EXPRESSION "bug_orig_accept: all runs as expected")

# the command-line shell of the host programs (tools/lib/cli): cli::run
add_executable(test_cli test_cli.cpp)
target_link_libraries(test_cli PRIVATE lib_cli snitch::snitch)
target_compile_options(test_cli PRIVATE -Wall -Wextra)
set_target_properties(test_cli PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME cli COMMAND test_cli)

# the checks of the help and README of the host programs
# (cmake/check-help.cmake, cmake/check-readme.cmake) on a fake
# program with the subcommands alpha and beta: correct, and broken on
# purpose - each broken case must fail with its message
add_executable(fake_cli11 fake_cli11.cpp)
target_link_libraries(fake_cli11 PRIVATE lib_cli)
target_compile_options(fake_cli11 PRIVATE -Wall -Wextra)
set_target_properties(fake_cli11 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_executable(fake_cli11_broken fake_cli11.cpp)   # beta -h writes to stderr
target_link_libraries(fake_cli11_broken PRIVATE lib_cli)
target_compile_options(fake_cli11_broken PRIVATE -Wall -Wextra)
target_compile_definitions(fake_cli11_broken PRIVATE FAKE_BROKEN)
set_target_properties(fake_cli11_broken PROPERTIES OUTPUT_NAME fake_cli11
	CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fake-broken)
set(fake $<TARGET_FILE:fake_cli11>)
add_test(NAME help_check_ok COMMAND ${CMAKE_COMMAND} -DPROGRAM=${fake}
	-DSUBCOMMANDS=alpha,beta -P ${HOST_CHECK_HELP})
add_test(NAME help_check_stderr COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:fake_cli11_broken>
	-DSUBCOMMANDS=alpha,beta -P ${HOST_CHECK_HELP})
set_tests_properties(help_check_stderr PROPERTIES
	PASS_REGULAR_EXPRESSION "fake_cli11 beta --help: output on stderr")
add_test(NAME help_check_unlisted COMMAND ${CMAKE_COMMAND} -DPROGRAM=${fake}
	-DSUBCOMMANDS=alpha -P ${HOST_CHECK_HELP})
set_tests_properties(help_check_unlisted PROPERTIES
	PASS_REGULAR_EXPRESSION "subcommand beta has no help test")
add_test(NAME help_check_missing COMMAND ${CMAKE_COMMAND} -DPROGRAM=${fake}
	-DSUBCOMMANDS=alpha,beta,gamma -P ${HOST_CHECK_HELP})
set_tests_properties(help_check_missing PROPERTIES
	PASS_REGULAR_EXPRESSION "fake_cli11 gamma --help: exit status 2, not 0")
set(readme ${CMAKE_CURRENT_SOURCE_DIR}/fake-readme)
foreach(c ok missing changed stale)
	add_test(NAME readme_check_${c} COMMAND ${CMAKE_COMMAND} -DPROGRAM=${fake}
		-DREADME=${readme}/${c}.md -DSUBCOMMANDS=alpha,beta -P ${HOST_CHECK_README})
endforeach()
# (CMake wraps long messages: [ \n]+ between the words)
set_tests_properties(readme_check_missing PROPERTIES PASS_REGULAR_EXPRESSION
	"help[ \n]+of[ \n]+`fake_cli11[ \n]+beta`[ \n]+is[ \n]+missing[ \n]+or[ \n]+out[ \n]+of[ \n]+date")
set_tests_properties(readme_check_changed PROPERTIES PASS_REGULAR_EXPRESSION
	"help[ \n]+of[ \n]+`fake_cli11[ \n]+alpha`[ \n]+is[ \n]+missing.*usage[ \n]+block[ \n]+`Usage:[ \n]+fake_cli11[ \n]+alpha[ \n]+\\[OPTIONS\\][ \n]+FILE`[ \n]+is[ \n]+no[ \n]+longer")
set_tests_properties(readme_check_stale PROPERTIES PASS_REGULAR_EXPRESSION
	"usage[ \n]+block[ \n]+`Usage:[ \n]+fake_cli11[ \n]+gamma[ \n]+FILE`[ \n]+is[ \n]+no[ \n]+longer[ \n]+printed")

# the wrapper that gives a test script a work directory of its own
# (cmake/with-workdir.cmake): arguments, pass, fail, skip, BB2C_TEST_RUN; the
# test runs itself through the wrapper
set(with_workdir ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/with-workdir.cmake)
add_test(NAME with_workdir COMMAND ${CMAKE_COMMAND} -DWRAPPER=${with_workdir}
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/with_workdir.cmake
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/with-workdir -P ${with_workdir})
set_tests_properties(with_workdir PROPERTIES
	PASS_REGULAR_EXPRESSION "with_workdir: all cases as expected")
