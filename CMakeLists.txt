cmake_minimum_required(VERSION 4.3)

# Blitz Basic 2 in C: the compiler (blitz2), the editor (ted) and the
# libraries blitz2 reads (acidlibs, deflibs), built for AmigaOS with the
# m68k-amigaos-gcc.  The m68k toolchain is the default, also for IDEs that
# configure without a preset.
#
# BLITZ2_HOST=ON (preset native): only the host side (host/: the tools and
# the host tests) with the native compiler, as a project of its own - the
# m68k build has it as ExternalProject (build/<preset>/host), which an IDE
# does not see; this profile is for working on, running and debugging the
# host code in an IDE (docs/development.md, "IDE").
option(BLITZ2_HOST "only the host side (tools, host tests) with the native compiler" OFF)
if(BLITZ2_HOST)
	cmake_minimum_required(VERSION 4.3)
	project(blitzbasic2_native LANGUAGES C CXX)
	include(cmake/ccache.cmake)
	enable_testing()
	add_subdirectory(host)
	return()
endif()
if(NOT CMAKE_TOOLCHAIN_FILE)
	set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/cmake/m68k-amigaos.cmake)
endif()

project(blitzbasic2 VERSION 1.95 LANGUAGES C CXX)
# the release version (change first-release, Q8; project() takes numbers
# only): the names of the packages (cmake/release.cmake), their ReadMe and
# the $VER: strings of blitz2, ted and blitz2-compiler (BB2C_VERSION)
set(BB2C_RELEASE_VERSION 2.10-c2)
include(cmake/emulation-queue.cmake)
include(cmake/warnings.cmake)          # own_warnings()
include(cmake/bug-orig-order.cmake)
include(cmake/test-cost.cmake)
include(cmake/test-subset.cmake)       # the representative subsets of three long test groups
# the measured COST of the tests (testinfo costs; tests/README.md, "The measured COST")
test_costs_load(${PROJECT_SOURCE_DIR}/tests/data/test-costs.txt)

if(NOT AMIGAOS)
	message(FATAL_ERROR "Wrong toolchain file ${CMAKE_TOOLCHAIN_FILE}: only AmigaOS (cmake/m68k-amigaos.cmake)")
endif()

# m68k-amigaos-gcc 16.2-rc29 or later by its --version, then what the
# build relies on (cmake/check-toolchain.cmake: __saveds, the NDK's inline
# varargs wrappers, no identical code folding of an __entrypoint routine,
# __far on an object of a struct type defined before)
include(cmake/check-toolchain.cmake)
amiga_check_toolchain(${CMAKE_C_COMPILER} ${PROJECT_SOURCE_DIR}/cmake/toolchain)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)              # gnu23: inline asm in the glue, flexible array initialisers
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clangd

# .clangd in the source directory for this machine's toolchain (generated,
# not in git; the first configured build directory is the one clangd uses)
option(BLITZ2_CLANGD "write .clangd into the source directory" ON)
if(BLITZ2_CLANGD AND NOT EXISTS ${PROJECT_SOURCE_DIR}/.clangd)
	string(REGEX MATCH "^[0-9]+" AMIGA_GCC_MAJOR ${CMAKE_C_COMPILER_VERSION})
	file(RELATIVE_PATH CLANGD_DATABASE ${PROJECT_SOURCE_DIR} ${CMAKE_BINARY_DIR})
	configure_file(cmake/clangd.in ${PROJECT_SOURCE_DIR}/.clangd @ONLY)
endif()

# build/<preset>/blitz2/ is the result: blitz2, ted, acidlibs, deflibs as
# they belong into the blitz2: directory
set(BLITZ2_DIR ${CMAKE_BINARY_DIR}/blitz2)
file(MAKE_DIRECTORY ${BLITZ2_DIR})

# shared sources, compiled by each user with its own options
set(FILEREQ_DIR ${PROJECT_SOURCE_DIR}/shared/filereq)

# the host side (host/): the tools (tools/) and the host tests of the
# components, built with the native compiler before the tools are used.
# The target keeps its name host_tools (the m68k steps depend on it).
include(ExternalProject)
set(HOST_DIR ${CMAKE_BINARY_DIR}/host)
set(HOST_TOOLS_DIR ${HOST_DIR}/tools)
set(BLITZLIB ${HOST_TOOLS_DIR}/blitzlib/blitzlib)               # library files: join, check, compare, cmdref
set(BBSRC ${HOST_TOOLS_DIR}/bbsrc/bbsrc)                        # sources and tokens without TED
set(REFCHECK ${HOST_TOOLS_DIR}/refcheck/refcheck)               # the port against the originals
set(HUNKCHECK ${HOST_TOOLS_DIR}/hunkcheck/hunkcheck)             # checks the first hunk
set(TEDFONT ${HOST_TOOLS_DIR}/tedfont/tedfont)                  # TED-C's 256-glyph screen fonts
set(AMIGA_RUN ${HOST_TOOLS_DIR}/amiga_run/amiga_run)             # runs a script in Amiberry
set(MKTESTDATA ${HOST_TOOLS_DIR}/mktestdata/mktestdata)         # test data from a description
set(BYTEPATCH ${HOST_TOOLS_DIR}/bytepatch/bytepatch)           # a file with checked bytes replaced at an offset
set(BLITZRES ${HOST_TOOLS_DIR}/blitzres/blitzres)               # resident files with constants
set(RESULTS ${HOST_TOOLS_DIR}/results/results)                  # results against expectations, the prev build
set(SITEEXAMPLES ${HOST_TOOLS_DIR}/siteexamples/siteexamples)    # the site's Blitz examples against their manifest
set(EXPRMATRIX ${HOST_TOOLS_DIR}/exprmatrix/exprmatrix)         # the expression matrix
set(TESTREG ${HOST_TOOLS_DIR}/testreg/testreg)                  # the tests of the BASIC test model at build time
set(TOKLIST ${HOST_TOOLS_DIR}/toklist/toklist)                  # the compiler's keywords as the website's JSON
set(TEDSRC ${HOST_DIR}/ted-tools/tedsrc/tedsrc)                 # tokenise like TED, show as TED
set(CORPUSRUN ${HOST_DIR}/corpus-runner/corpusrun)              # corpus passes and the CD in Amiberry
set(TEDAB ${HOST_DIR}/ted-ab-runner/tedab)                      # the TED A/B tests in Amiberry
set(FAKE_VOLAMOS_DIR ${HOST_TOOLS_DIR}/tests/fake-volamos)      # a fake volamos (tools/tests/fake_volamos.c)
option(HOST_SANITIZE "host side with address/undefined behaviour sanitizers" OFF)
option(HOST_COVERAGE "host side with gcov coverage, the data of each host test apart" OFF)
# ccache for the m68k and the host side and the prev build (cmake/ccache.cmake)
include(cmake/ccache.cmake)
# the host side takes this build's snitch source (the target snitch of
# libs/tests, cmake/Snitch.cmake) and CLI11 source (only downloaded here,
# cmake/CLI11.cmake): one download per build, none in a prev build
set(CLI11_SOURCE_ONLY ON)
include(cmake/CLI11.cmake)
ExternalProject_Add(host_tools
	SOURCE_DIR ${PROJECT_SOURCE_DIR}/host
	BINARY_DIR ${HOST_DIR}
	CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release
		-DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
		-DAMIGA_EMULATION_DIR=${PROJECT_SOURCE_DIR}/amiga-emulation
		-DAMIGA_EMULATION_VASM=${VASM}
		-DHOST_SANITIZE=${HOST_SANITIZE}
		-DHOST_COVERAGE=${HOST_COVERAGE}
		-DAMIGA_EMULATION_OWNER=${CMAKE_BINARY_DIR}
		-DFETCHCONTENT_SOURCE_DIR_SNITCH=$<TARGET_PROPERTY:snitch,SOURCE_DIR>
		-DFETCHCONTENT_SOURCE_DIR_CLI11=${cli11_SOURCE_DIR}
		# the port's mathffp.library of every host compile under volamos (tools/mathffplib)
		-DVOLAMOS_LIBS_DIR=${CMAKE_BINARY_DIR}/tools/mathffplib/libs
	# lists: in the initial cache, not split as -D arguments would be
	CMAKE_CACHE_ARGS "-DCMAKE_C_COMPILER_LAUNCHER:STRING=${BB2C_HOST_LAUNCHER}"
		"-DCMAKE_CXX_COMPILER_LAUNCHER:STRING=${BB2C_HOST_LAUNCHER}"
	INSTALL_COMMAND ""
	BUILD_ALWAYS ON
	BUILD_BYPRODUCTS ${BLITZLIB} ${BBSRC} ${REFCHECK} ${HUNKCHECK} ${TEDFONT} ${AMIGA_RUN} ${MKTESTDATA} ${BLITZRES} ${RESULTS} ${SITEEXAMPLES} ${EXPRMATRIX} ${TESTREG} ${TOKLIST} ${TEDSRC} ${CORPUSRUN} ${TEDAB})

include(cmake/BlitzLibrary.cmake)
include(cmake/prev.cmake)                # the build of the previous commit, on request
include(cmake/basic-test-model.cmake)    # the Blitz tests that judge themselves (ID.test.bas)

# ctest: the host side's tests (tools with broken inputs, host tests of
# the components) and the checks that are not part of a build step.  Label
# emulator: runs Amiberry (skipped without it or without the data in
# amiga-emulation/); ctest -LE emulator leaves them out.  Single host tests:
# ctest --test-dir build/<preset>/host
enable_testing()
# the run directory where a test hands data to another (a ctest fixture:
# tests/corpus/runner/rundir.h): the environment variable BB2C_TEST_RUN of
# the ctest call, else this directory, which the cleanup removes again.
# Two ctest runs in one build directory that run such tests at the same
# time each set BB2C_TEST_RUN to a directory of their own.
set(TEST_RUN_DIR ${CMAKE_BINARY_DIR}/Testing/runs/default)
# runs a test script in a work directory of its own (cmake/with-workdir.cmake)
set(WITH_WORKDIR ${PROJECT_SOURCE_DIR}/cmake/with-workdir.cmake)
add_test(NAME host COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${HOST_DIR}
	--output-on-failure -LE emulator -j)
# (-j: as many at a time as the machine has CPUs; the host tests work in
# directories of their own)
# the emulator tests of the host side three at a time (each holds its own
# emulator slots and waits for free ones)
add_test(NAME host_emulator COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${HOST_DIR}
	--output-on-failure -L emulator -E "^amiga_emulation_snapshot$" -j 3)
math(EXPR limit "300 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(host_emulator PROPERTIES LABELS emulator TIMEOUT ${limit})
# the test of the snapshot mode on its own (about 30 s): it starts sessions
# from a snapshot, and one that has not started within the 15 s grace fails
# it; next to the other emulator sessions of a full run that happened
add_test(NAME host_emulator_snapshot COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${HOST_DIR}
	--output-on-failure --no-tests=error -R "^amiga_emulation_snapshot$")
set_tests_properties(host_emulator_snapshot PROPERTIES LABELS emulator TIMEOUT ${limit}
	RUN_SERIAL TRUE)
# the toolchain check of the configure step with broken input: a function
# without __saveds; a varargs wrapper of the NDK's older form (static
# __stdargs, not inline) that nothing calls; two plain functions of the
# same body, which gcc folds; an attribute ignored after the struct's
# definition (a warning) and an object without __far
add_test(NAME toolchain_saveds_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DCHECK=saveds -DSRC=${PROJECT_SOURCE_DIR}/cmake/toolchain/saveds-broken.c
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_saveds_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "__saveds does not[ \n]+load a4")  # CMake wraps long messages
add_test(NAME toolchain_varargs_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DCHECK=varargs -DSRC=${PROJECT_SOURCE_DIR}/cmake/toolchain/varargs-broken.c
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_varargs_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "unused[ \n]+NDK[ \n]+varargs[ \n]+wrappers[ \n]+are[ \n]+emitted[^)]*___OpenOld_va")  # CMake wraps long messages
add_test(NAME toolchain_icf_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DCHECK=icf -DSRC=${PROJECT_SOURCE_DIR}/cmake/toolchain/icf-broken.c
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_icf_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "is[ \n]+folded[ \n]+with[ \n]+a[ \n]+function[ \n]+of[ \n]+the[ \n]+same[ \n]+body[^)]*jra[ \n]+_entry_c")  # CMake wraps long messages
add_test(NAME toolchain_far_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DCHECK=far -DSRC=${PROJECT_SOURCE_DIR}/cmake/toolchain/far-broken.c
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_far_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "gives[ \n]+a[ \n]+warning[^)]*packed")  # CMake wraps long messages
add_test(NAME toolchain_far_near_broken COMMAND ${CMAKE_COMMAND} -DCC=${CMAKE_C_COMPILER}
	-DCHECK=far -DSRC=${PROJECT_SOURCE_DIR}/cmake/toolchain/far-near-broken.c
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_far_near_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "does[ \n]+not[ \n]+put[ \n]+it[ \n]+into[ \n]+\\.bssfar")  # CMake wraps long messages
# the version check on a given first line of --version, by SemVer
# precedence against 16.2.0-rc.29: refused an older rc (rc3 too: the rc
# compares as a number), an earlier core even with a higher rc (16.1-rc40)
# and a line in another form (bebbo's gcc 6); accepted rc29, a later rc
# (rc100), the final 16.2, a later patch (16.2.1), a pre-release of a later
# core (16.3-rc1) and a later major (17.0)
foreach(v rc28_broken:16.2-rc28 rc3_broken:16.2-rc3 16_1_rc40_broken:16.1-rc40
		rc29:16.2-rc29 rc100:16.2-rc100 final:16.2 16_2_1:16.2.1 16_3_rc1:16.3-rc1
		17_0:17.0)
	string(REPLACE ":" ";" v "${v}")
	list(GET v 0 t)
	list(GET v 1 version)
	add_test(NAME toolchain_version_${t} COMMAND ${CMAKE_COMMAND} -DCHECK=version
		"-DVERSION_LINE=m68k-amigaos-gcc (AmigaDev ${version}) 16.2.1b 20261010182711"
		-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
	if(t MATCHES "_broken$")
		string(REPLACE "." "\\." version "${version}")
		set_tests_properties(toolchain_version_${t} PROPERTIES
			PASS_REGULAR_EXPRESSION "the[ \n]+compiler[ \n]+is[ \n]+${version}[ \n]+\\(--version:[^)]*\\)[^)]*\\);[ \n]+m68k-amigaos-gcc[ \n]+16\\.2-rc29[ \n]+or[ \n]+later[ \n]+is[ \n]+needed")  # CMake wraps long messages
	endif()
endforeach()
add_test(NAME toolchain_version_format_broken COMMAND ${CMAKE_COMMAND} -DCHECK=version
	"-DVERSION_LINE=m68k-amigaos-gcc (GCC) 6.5.0b 221002201010"
	-P ${PROJECT_SOURCE_DIR}/cmake/check-toolchain.cmake)
set_tests_properties(toolchain_version_format_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "is[ \n]+not[ \n]+in[ \n]+the[ \n]+form[^\"]*\"m68k-amigaos-gcc[ \n]+\\(GCC\\)[ \n]+6\\.5\\.0b[ \n]+221002201010\"\\);[ \n]+m68k-amigaos-gcc[ \n]+16\\.2-rc29[ \n]+or[ \n]+later[ \n]+is[ \n]+needed")  # CMake wraps long messages

# ccache and #embed (cmake/ccache.cmake): with this build's compiler
# launcher, a changed embedded file gives a new object, never a cache hit
# of the old one; the broken input writes the embedded file unchanged.
# Skipped (77) without a launcher (BB2C_CCACHE=OFF)
string(REPLACE ";" "|" _ccache_launcher "${CMAKE_C_COMPILER_LAUNCHER}")
foreach(t ccache_embed ccache_embed_broken)
	set(broken)
	if(t MATCHES "_broken$")
		set(broken -DBROKEN=ON -DWANT_FAIL=ON)
	endif()
	add_test(NAME ${t} COMMAND ${CMAKE_COMMAND} "-DLAUNCHER=${_ccache_launcher}"
		-DCC=${CMAKE_C_COMPILER} "-DFLAGS=-m${AMIGA_CPU}|-noixemul|-std=gnu23|-Os"
		${broken} -DWORK=${CMAKE_BINARY_DIR}/${t}
		-DTEST_SCRIPT=${PROJECT_SOURCE_DIR}/cmake/ccache-embed-test.cmake -P ${WITH_WORKDIR})
	set_tests_properties(${t} PROPERTIES SKIP_RETURN_CODE 77)
endforeach()
set_tests_properties(ccache_embed_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "stale[ \n]+cache[ \n]+hit:[ \n]+the[ \n]+object[ \n]+did[ \n]+not[ \n]+change")  # CMake wraps long messages

# every test that runs Amiberry gets its snapshot owner and the emulator tests the
# directory of their coverage (cmake/emulation-queue.cmake), also the tests of the
# model that testreg declares; the broken project calls no function, in the broken
# model the script of the environment of the tests of the model sets none: both must fail
foreach(t emulation_owner emulation_owner_broken emulation_owner_model_broken)
	set(broken)
	if(t STREQUAL "emulation_owner_broken")
		set(broken -DBROKEN=ON -DWANT_FAIL=ON)
	elseif(t STREQUAL "emulation_owner_model_broken")
		set(broken -DBROKEN=model -DWANT_FAIL=ON)
	endif()
	add_test(NAME ${t} COMMAND ${CMAKE_COMMAND} -DQUEUE=${PROJECT_SOURCE_DIR}/cmake/emulation-queue.cmake
		-DMODEL=${PROJECT_SOURCE_DIR}/cmake/basic-test-model.cmake -DTESTREG=${TESTREG}
		-DCMAKE_GENERATOR=${CMAKE_GENERATOR} ${broken} -DWORK=${CMAKE_BINARY_DIR}/${t}
		-DTEST_SCRIPT=${PROJECT_SOURCE_DIR}/cmake/emulation-owner-test.cmake -P ${WITH_WORKDIR})
endforeach()
set_tests_properties(emulation_owner_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "t_emulator[ \n]+has[ \n]+no[ \n]+AMIGA_EMULATION_OWNER")
set_tests_properties(emulation_owner_model_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "m_plain__c[ \n]+has[ \n]+no[ \n]+AMIGA_EMULATION_OWNER")
# the measured COST of the tests (cmake/test-cost.cmake): applied, a measurement winning over
# the list of the long tests; an entry that names no test (also a test only a prev build has, in a
# build without one) is ignored, a malformed line stops the configuration (test-cost-test.cmake,
# its MODEs)
foreach(mode ok ok_prev stale stale_prev malformed)
	set(t test_cost_${mode})
	add_test(NAME ${t} COMMAND ${CMAKE_COMMAND} -DCOST=${PROJECT_SOURCE_DIR}/cmake/test-cost.cmake -DMODE=${mode}
		-DWORK=${CMAKE_BINARY_DIR}/${t} -P ${PROJECT_SOURCE_DIR}/cmake/test-cost-test.cmake)
	if(mode STREQUAL "malformed")
		set_tests_properties(${t} PROPERTIES
			PASS_REGULAR_EXPRESSION "test-cost-test: the malformed line stops the configuration")
	else()
		set_tests_properties(${t} PROPERTIES PASS_REGULAR_EXPRESSION "test-cost-test: the measured COST is applied")
	endif()
endforeach()

# the subset lists of the long test groups (cmake/test-subset.cmake): a list is read, a key
# that exists no more or is listed twice stops the configuration naming file and key
# (test-subset-test.cmake, its MODEs)
foreach(mode ok stale twice)
	set(t test_subset_${mode})
	add_test(NAME ${t} COMMAND ${CMAKE_COMMAND} -DSUBSET=${PROJECT_SOURCE_DIR}/cmake/test-subset.cmake
		-DMODE=${mode} -DWORK=${CMAKE_BINARY_DIR}/${t} -P ${PROJECT_SOURCE_DIR}/cmake/test-subset-test.cmake)
	set_tests_properties(${t} PROPERTIES PASS_REGULAR_EXPRESSION "test-subset-test: ${mode} as expected")
endforeach()

# the libraries' shadow headers of the NDK (cmake/ndk-calls.cmake): a
# source with one varargs form gets only that wrapper, with the NDK's code
# (cmake/ndk-test.cmake); the broken input adds a wrapper of an older
# NDK's form (static __stdargs, not inline) that nothing calls
list(JOIN BLITZLIB_OPTIONS_BEFORE " " _ndk_flags)
list(JOIN BLITZLIB_OPTIONS_AFTER " " _ndk_after)
list(JOIN BLITZLIB_OPTIMIZE_size " " _ndk_optimize)
set(_ndk_flags "${CMAKE_C_FLAGS} ${_ndk_optimize} ${_ndk_flags} ${_ndk_after} -Wextra -I${BLITZLIB_INCLUDE}")
add_test(NAME ndk_varargs_inline COMMAND ${CMAKE_COMMAND} -DMODE=varargs
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=${BLITZLIB_NDK_SHADOW}
	-DWANT=OpenWindowTags -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/varargs.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
add_test(NAME ndk_varargs_inline_broken COMMAND ${CMAKE_COMMAND} -DMODE=varargs
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=${BLITZLIB_NDK_SHADOW}
	-DWANT=OpenWindowTags -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/varargs-old.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
set_tests_properties(ndk_varargs_inline_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "unused[ \n]+varargs[ \n]+wrappers[ \n]+emitted:[ \n]+___OpenOld_va")  # CMake wraps long messages
# a call of a function without a safe form (BuildSysRequest, a3) does not
# compile with the shadow headers; without them (the broken input) it does
add_test(NAME ndk_poisoned_call COMMAND ${CMAKE_COMMAND} -DMODE=poison
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=${BLITZLIB_NDK_SHADOW}
	-DWANT=BuildSysRequest -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/poisoned.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
add_test(NAME ndk_poisoned_call_broken COMMAND ${CMAKE_COMMAND} -DMODE=poison
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=
	-DWANT=BuildSysRequest -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/poisoned.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
set_tests_properties(ndk_poisoned_call_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "the[ \n]+call[ \n]+of[ \n]+BuildSysRequest[ \n]+is[ \n]+not[ \n]+refused")  # CMake wraps long messages
# the same for a varargs form (AddAppIcon, the wrapper of the safe
# AddAppIconA: lock in a3, diskobj in a4), which the scan of the NDK must
# find in the wrapper's form of the toolchain's NDK (static __inline__
# __stdargs); without the shadow headers (the broken input) it compiles
add_test(NAME ndk_poisoned_va_call COMMAND ${CMAKE_COMMAND} -DMODE=poison
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=${BLITZLIB_NDK_SHADOW}
	-DWANT=AddAppIcon -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/poisoned-va.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
add_test(NAME ndk_poisoned_va_call_broken COMMAND ${CMAKE_COMMAND} -DMODE=poison
	-DCC=${CMAKE_C_COMPILER} "-DFLAGS=${_ndk_flags}" -DSHADOW=
	-DWANT=AddAppIcon -DSRC=${PROJECT_SOURCE_DIR}/cmake/ndk/poisoned-va.c
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-test.cmake)
set_tests_properties(ndk_poisoned_va_call_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "the[ \n]+call[ \n]+of[ \n]+AddAppIcon[ \n]+is[ \n]+not[ \n]+refused")  # CMake wraps long messages
# the configure check of libs/include/ndk/functions.list against the NDK
# (cmake/ndk-calls.cmake): the list passes; without TextFit, and with a
# function the NDK does not have, it fails naming the function
set(_ndk_check ${CMAKE_COMMAND} -DINLINE=${BLITZLIB_NDK_INLINE} -DLIST=${BLITZLIB_NDK_LIST})
add_test(NAME ndk_list_ok COMMAND ${_ndk_check} -P ${PROJECT_SOURCE_DIR}/cmake/ndk-calls.cmake)
add_test(NAME ndk_list_missing COMMAND ${_ndk_check} -DDROP=TextFit
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-calls.cmake)
set_tests_properties(ndk_list_missing PROPERTIES
	PASS_REGULAR_EXPRESSION "TextFit \\(inline/graphics.h\\) has a parameter in a3, but")
add_test(NAME ndk_list_extra COMMAND ${_ndk_check} "-DADD=graphics NoSuchFunction a3 poisoned"
	-P ${PROJECT_SOURCE_DIR}/cmake/ndk-calls.cmake)
set_tests_properties(ndk_list_extra PROPERTIES
	PASS_REGULAR_EXPRESSION "NoSuchFunction \\(inline/graphics.h, a3\\) is in")
# every function of the final list is safe, poisoned or native: TextFit
# as pending (neither) is refused
add_test(NAME ndk_list_pending COMMAND ${_ndk_check} -DDROP=TextFit
	"-DADD=graphics TextFit a3 pending" -P ${PROJECT_SOURCE_DIR}/cmake/ndk-calls.cmake)
set_tests_properties(ndk_list_pending PROPERTIES
	PASS_REGULAR_EXPRESSION "TextFit \\(inline/graphics.h\\) has the state pending")

# the library files byte by byte against the prev build (cmake/prev.cmake,
# tests/README.md "The prev build"); skipped (77) without one.  PREV_INTENDED
# (cmake/prev.cmake) names what may differ: the entries without a colon are
# the library files; results prev also checks the others, which are the corpus's
# and ted_ab's
set(prev_results_args ${PREV_INTENDED_PREV_ARGS})
add_test(NAME prev_results COMMAND ${RESULTS} prev ${prev_results_args} ${CMAKE_BINARY_DIR} ${PREV_RESULTS_DIR})
set_tests_properties(prev_results PROPERTIES SKIP_RETURN_CODE 77)
# a leftover prev directory with BLITZ2_PREV unset is skipped (77), not
# compared; the broken variant hands it to results prev and must fail
foreach(b "" "_broken")
	set(args -DRESULTS=${RESULTS} -DWORK=${CMAKE_BINARY_DIR}/prev-stale-test${b})
	if(b)
		list(APPEND args -DBROKEN=ON)
	endif()
	add_test(NAME prev_stale${b} COMMAND ${CMAKE_COMMAND} ${args}
		-P ${PROJECT_SOURCE_DIR}/cmake/prev-stale-test.cmake)
endforeach()
set_tests_properties(prev_stale_broken PROPERTIES WILL_FAIL ON)

# the reference builds of blitz2.s and ted.s and the oracle program are not
# ALL (only the comparisons with the originals use them): the tests of the
# preset originals that need them require the fixture originals_refbuild,
# this build of the three targets (their checks run in the same steps,
# listing-verify and hunkcheck)
add_test(NAME originals_refbuild COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
	--target blitz2_ref ted_ref tedoracle)
set_tests_properties(originals_refbuild PROPERTIES LABELS originals
	FIXTURES_SETUP originals_refbuild)

# downloading the originals the tests need (not part of ALL: needs network)
add_custom_target(fetch-originals
	COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/fetch-originals.cmake
	USES_TERMINAL
	COMMENT "Downloading the original material (archive/README.md)")
# the sources in git from amibl2src.lha (archive/sources/ted-1.1, blitz2-1.95,
# dhandler-2.10) equal to the fetched archive (cmake/archive-sources.cmake, also
# run by fetch-originals); the broken twin: one byte of dhandler.bb2 changed
# must fail.  Skipped (77) without the fetched archive.
add_test(NAME archive_sources COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/archive-sources.cmake)
add_test(NAME archive_sources_broken COMMAND ${CMAKE_COMMAND} -DROOT=${PROJECT_SOURCE_DIR}
	-DBYTEPATCH=${BYTEPATCH} -DWANT_FAIL=ON -DWORK=${CMAKE_CURRENT_BINARY_DIR}/archive-sources-broken
	-DTEST_SCRIPT=${PROJECT_SOURCE_DIR}/cmake/archive-sources-broken.cmake
	-P ${WITH_WORKDIR})
set_tests_properties(archive_sources archive_sources_broken PROPERTIES SKIP_RETURN_CODE 77)
set_tests_properties(archive_sources_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "archive/sources/dhandler-2.10/dhandler.bb2 differs from the Aminet archive")
# the coverage of each test as lcov tracefile after a coverage test run (tests/README.md
# "Coverage"; not part of ALL)
add_custom_target(coverage-map
	COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -P ${PROJECT_SOURCE_DIR}/cmake/coverage-map.cmake
	USES_TERMINAL
	COMMENT "Coverage of each test as lcov tracefile: ${CMAKE_BINARY_DIR}/coverage/lcov/")
add_dependencies(coverage-map host_tools)
# the cases of the expected data a branch changes beyond the issues of its
# "Fixes #N" lines, against FIX_SCOPE_BASE (cmake/fix-scope.cmake, results
# fix-scope; not part of ALL: run by the agent of a fix and before a merge)
set(FIX_SCOPE_BASE main CACHE STRING "fix-scope: the branch the checkout is compared with")
add_custom_target(fix-scope
	COMMAND ${CMAKE_COMMAND} -DRESULTS=${RESULTS} -DSOURCE=${PROJECT_SOURCE_DIR}
		-DBASE=${FIX_SCOPE_BASE} -DWORK=${CMAKE_BINARY_DIR}/fix-scope
		-P ${PROJECT_SOURCE_DIR}/cmake/fix-scope.cmake
	USES_TERMINAL
	COMMENT "Expected data changed beyond the issues of the branch (against ${FIX_SCOPE_BASE})"
	VERBATIM)
add_dependencies(fix-scope host_tools)

add_subdirectory(shared/edstub)
add_subdirectory(shared/xtra)
add_subdirectory(shared/basictest)
add_subdirectory(libs)
add_subdirectory(programs/blitz2)
add_subdirectory(programs/ted)
# the debugger module blitz2:defaultdbug (change debugger-c-port)
add_subdirectory(programs/defaultdbug)
# the $VER: strings of the programs with the release version (change
# first-release, Q8; cmake/check-version-strings.cmake); the broken twin:
# tedstub-c, a program without one, must fail
add_test(NAME version_strings COMMAND ${CMAKE_COMMAND} -DVERSION=${BB2C_RELEASE_VERSION}
	"-DFILES=${BLITZ2_DIR}/blitz2;${BLITZ2_DIR}/ted;${BLITZ2_DIR}/blitz2-compiler"
	-P ${PROJECT_SOURCE_DIR}/cmake/check-version-strings.cmake)
add_test(NAME version_strings_broken COMMAND ${CMAKE_COMMAND} -DVERSION=${BB2C_RELEASE_VERSION}
	-DFILES=${BLITZ2_DIR}/tedstub-c -P ${PROJECT_SOURCE_DIR}/cmake/check-version-strings.cmake)
set_tests_properties(version_strings_broken PROPERTIES PASS_REGULAR_EXPRESSION "no[ \n]+\"\\$VER:[ \n]+tedstub-c")  # CMake wraps the message where the path length puts it
# the example programs of the release (tokenised; their test: tests/examples)
add_subdirectory(examples)
# the release packages: the target release-packages (not ALL), cmake/release.cmake
include(cmake/release.cmake)
add_subdirectory(tests/release)
add_subdirectory(tests/corpus)
add_subdirectory(tests/site-examples)
add_subdirectory(tests/examples)
add_subdirectory(tests/perf)
add_subdirectory(tests/bug-orig)
add_subdirectory(tests/bug-port)
add_subdirectory(tests/memory)
add_subdirectory(tests/blitz2)
add_subdirectory(tests/ted-ab)
add_subdirectory(tests/debugger)
add_subdirectory(site/tests)
# the generator of the mathffp reference data (m68k; the target ffp-rom-reference) and the test of the port's library against it
add_subdirectory(tools/ffpref/amiga)
# the port's mathffp.library for the host compiles under volamos (tools/lib/volamos)
add_subdirectory(tools/mathffplib)
# the environment file and the token list of the tests of the BASIC test model
# (after the directories that define the programs and libraries it names)
basic_test_model_env()

# every PREV_INTENDED and PREV_GROW entry names a test that compares with the prev build
if(PREV_REQUESTED)
	get_property(prev_tests GLOBAL PROPERTY PREV_TESTS)
	prev_check_entries("${PREV_INTENDED}" "${prev_tests}")
	prev_check_entries("${PREV_GROW}" "${prev_tests}" PREV_GROW)
endif()

# the Blitz sources of the libraries, readable: build/<preset>/bblibsrc/
include(programs/ted/tools/tedsrc/bblibsrc.cmake)
# the source snapshots of archive/sources/ as text: build/<preset>/archive-text/
include(tools/bbsrc/detok-archive-text.cmake)

# cmake --install: a blitz2: directory (default build/<preset>/install/blitz2)
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install CACHE PATH "" FORCE)
endif()
install(PROGRAMS ${BLITZ2_DIR}/blitz2 ${BLITZ2_DIR}/ted
	${BLITZ2_DIR}/blitz2-compiler DESTINATION blitz2)
install(FILES ${BLITZ2_DIR}/acidlibs ${BLITZ2_DIR}/deflibs DESTINATION blitz2)

# -h / --help of the Amiga test tools, in Amiberry
add_test(NAME help_amiga COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN}
	-DWORK=${CMAKE_BINARY_DIR}/help-amiga
	"-DPROGRAMS=$<TARGET_FILE:reqtrap>;$<TARGET_FILE:reqclose>;$<TARGET_FILE:reqclosetest>;$<TARGET_FILE:flushlibs>;$<TARGET_FILE:inject>;$<TARGET_FILE:wbrun>;$<TARGET_FILE:wbmode>;$<TARGET_FILE:teddrive>;$<TARGET_FILE:teddrivetest>;$<TARGET_FILE:tedprobe>"
	-DTEST_SCRIPT=${PROJECT_SOURCE_DIR}/cmake/check-help-amiga.cmake -P ${WITH_WORKDIR})
math(EXPR limit "120 + ${EMULATION_QUEUE_WAIT}")
set_tests_properties(help_amiga PROPERTIES LABELS emulator SKIP_RETURN_CODE 77 TIMEOUT ${limit})

# after all tests: every emulator test gets the owner of its snapshots,
# this build directory (cmake/emulation-queue.cmake)
long_test_costs()

emulation_snapshot_owner(${CMAKE_BINARY_DIR})
# and in the coverage configuration the directory of its coverage files
if(BLITZ2_COVERAGE)
	emulation_coverage()
endif()
