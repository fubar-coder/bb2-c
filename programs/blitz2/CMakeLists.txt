# blitz2 - the C translation of the Blitz Basic 2 v1.95 compiler (blitz2.s)
# as the library blitz2_core, the command-line compilers on it
# (blitz2-compiler, blitz2-ab3 with BLITZ2_AB3; ted, programs/ted, links it too) and the
# launcher blitz2 that the user starts.  The compiler runs the 68k code it
# generates, so it only makes sense on AmigaOS.

# chunk files in source order of blitz2.s, plus the assembler glue;
# the variables of blitz2_program (below) for the test programs on the
# compiler (tests/corpus/amiga) in the parent scope as well
set(BLITZ2_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(BLITZ2_SRC_DIR ${BLITZ2_SRC_DIR} PARENT_SCOPE)
set(BLITZ2_CHUNKS main compile stmts asmlibs parse eval libcall tokens1 tokens2 data)
list(TRANSFORM BLITZ2_CHUNKS PREPEND src/ OUTPUT_VARIABLE chunk_sources)
list(TRANSFORM chunk_sources APPEND .c)
file(GLOB glue_sources CONFIGURE_DEPENDS src/glue*.c)
# every file of src/, for the check of the core (checkcore.cmake)
file(GLOB blitz2_src_files CONFIGURE_DEPENDS src/*)
set(blitz2_src_files ${blitz2_src_files} PARENT_SCOPE)

# globals relative to a4: shorter and faster accesses, fewer relocations
# (data + bss must stay below 64 KB - the linker refuses a 16-bit a4
# offset beyond it; entry stubs in glue*.c load a4)
option(BLITZ2_BASEREL "address globals relative to a4 (-fbaserel)" ON)
# the coverage configuration (preset amiga-cov): the programs on the compiler
# record the functions they execute in TEST:cov (shared/cov/cov.h)
option(BLITZ2_COVERAGE "the programs on the compiler with function coverage" OFF)
# link-time optimisation of the C code (not of the glue: glue*.c with its
# entry stubs and div64.c, whose routines gcc calls only after LTO has
# resolved the symbols); off in the coverage configuration
option(BLITZ2_LTO "the programs on the compiler with link-time optimisation" ON)
if(BLITZ2_COVERAGE)
	set(BLITZ2_LTO OFF)
	set(BLITZ2_LTO OFF PARENT_SCOPE)
endif()
include(${PROJECT_SOURCE_DIR}/shared/cov/cov.cmake)
# blitz2_compile(TARGET): the compiler options of the program's sources
function(blitz2_compile target)
	# shared/ab3job: the list of the warnings (warnlist.h, parse.h);
	# shared/libunits: the unit table of a library (asmlibs.c)
	target_include_directories(${target} PRIVATE ${BLITZ2_SRC_DIR} ${PROJECT_SOURCE_DIR}/shared/ab3job
		${PROJECT_SOURCE_DIR}/shared/libunits)
	target_compile_options(${target} PRIVATE
		-fomit-frame-pointer
		-fno-strict-aliasing                # raw W_()/L_() accesses to patched templates and loaded images
		-Wall -Wno-pointer-sign -Wno-parentheses)
	own_warnings(${target})
	# the form of the AB3-specific extension points (src/ext.h, the only
	# file with the define): 0 static inline from src/ext_bb2.h, 1 out of
	# line (src/ext_bb2.c, the AB3 modules)
	if(BLITZ2_AB3)
		target_compile_definitions(${target} PRIVATE BLITZ2_AB3=1)
	else()
		target_compile_definitions(${target} PRIVATE BLITZ2_AB3=0)
	endif()
	if(BLITZ2_BASEREL)
		target_compile_options(${target} PRIVATE -fbaserel)
	endif()
	if(BLITZ2_COVERAGE)
		cov_instrument(${target})
		# main.c COMPILERSTACK: the instrumented code's larger frames
		target_compile_definitions(${target} PRIVATE BLITZ2_COVERAGE=1)
	endif()
	if(BLITZ2_LTO)
		target_compile_options(${target} PRIVATE -flto)
	endif()
endfunction()

# blitz2_core: the compiler as a static library, the chunk files and the
# glue, compiled once and linked by the programs (docs/ab3/variant.md,
# "Structure"); the archive is made with the toolchain's gcc-ar (CMAKE_AR,
# cmake/m68k-amigaos.cmake), so its members keep their LTO data.  Where blitz2-ab3's
# AB3 mode differs, they call the extension points of src/ext.h, which
# each program implements: blitz2 with src/ext_bb2.c (BB2 only, nothing
# handled), blitz2-ab3 (with BLITZ2_AB3) with the AB3 modules src/ab3*.c.
# src/exprtype.c: the type decisions of an expression, src/exprtree.c:
# the nodes of an expression and the walk over them, src/exprarith.c: the
# arithmetic of whole numbers, 16.16 and 48.16 for the constant folding,
# src/exprtyping.c: the typing pass (classes and types) over an expression's tree,
# src/div64.c: the 64-bit division, in place of libgcc's four routines,
# src/libhdr.c: the walk, the compaction and the help text of a library
# header, src/libcode.c: a library's code read back from its copy in the
# library area, src/offlist.c: the relocation offsets of a compile in
# blocks, src/libent.c: the entry table and the tokejsr table of a
# library (change acidlibs-on-demand)
# (no chunk of blitz2.s; pure C, also compiled by the host test tests/host);
# shared/libunits/libunits.c: the unit table of a library and the placement
# of a unit with its closure (change compilerlib-routine-linking; also
# compiled by the host tool blitzlib units and its tests)
set(blitz2_core_sources ${chunk_sources} src/exprtype.c src/exprtree.c src/exprarith.c
	src/exprtyping.c src/div64.c src/libhdr.c src/libcode.c src/offlist.c src/libent.c
	${PROJECT_SOURCE_DIR}/shared/libunits/libunits.c ${glue_sources})
# blitz2_core_library(TARGET): the core from those sources
function(blitz2_core_library target)
	add_library(${target} STATIC ${blitz2_core_sources})
	blitz2_compile(${target})
	# the compiler's own library (libs/compilerlib, #1178), embedded in
	# asmlibs.c (#embed "compilerlib.big") with its unit table (#embed
	# "compilerlib.lunits", change compilerlib-routine-linking).  In the
	# same build step, before the archive: the table belongs to the
	# library (blitzlib unitmatch: number, code length, CRC-32) and has
	# room in asmlibs.c (LIBUNITS_MAX); a mismatch leaves the core
	# unbuilt (tests blitz2_embed_units_broken, blitz2_embed_units_room)
	target_compile_options(${target} PRIVATE --embed-dir=${COMPILERLIB_DIR})
	add_dependencies(${target} compilerlib_big)
	add_custom_command(TARGET ${target} PRE_LINK
		COMMAND ${BLITZLIB} unitmatch --max-units 64 ${COMPILERLIB_DIR}/compilerlib.lunits
			${COMPILERLIB_DIR}/compilerlib.big
		VERBATIM)
endfunction()
blitz2_core_library(blitz2_core)
# the size check of "make smallest code" (src/sizecheck.h, change
# acidlibs-on-demand, design D15) for the compiler of the test runs: with
# the option, tedstub-c (tests/corpus/amiga) links blitz2_core_sizecheck,
# the core compiled with the define BLITZ2_SIZECHECK, and reports a
# mismatch as its job's result; ted and blitz2-compiler always link
# blitz2_core, without it
option(BLITZ2_SIZECHECK "the compiler of the test runs (tedstub-c) with the size check of make smallest code" OFF)
if(BLITZ2_SIZECHECK)
	blitz2_core_library(blitz2_core_sizecheck)
	target_compile_definitions(blitz2_core_sizecheck PRIVATE BLITZ2_SIZECHECK=1)
endif()
set_property(SOURCE src/asmlibs.c APPEND PROPERTY OBJECT_DEPENDS ${COMPILERLIB_DIR}/compilerlib.big
	${COMPILERLIB_DIR}/compilerlib.lunits)
if(BLITZ2_COVERAGE)
	cov_exclude(${glue_sources})  # their entry stubs load a4
endif()
if(BLITZ2_LTO)
	set_source_files_properties(${glue_sources} src/div64.c
		PROPERTIES COMPILE_OPTIONS -fno-lto)
endif()

# blitz2_program(TARGET SOURCES... [SYMBOLS] [CORE CORE] [LIBS LIBRARIES...]): one
# compiler, the program's start (src/progmain.c, src/climain.c), the
# editor services (src/b2host.h: TED's, programs/ted/src/host.c, or the
# headless ones of shared/edstub, EDSTUB_DIRECT_SOURCES) and the
# implementation of the extension points in SOURCES with the core (CORE,
# default blitz2_core) and LIBRARIES (in front of libnix13), in
# build/<preset>/blitz2/ (absolute
# paths: also called by ted, programs/ted, and the test programs tedstub-c
# and tedstub-ab3 (with BLITZ2_AB3), tests/corpus/amiga).  SYMBOLS: the same link with its
# symbol table (also in release builds) in the caller's binary directory,
# without the checks (they are the program's; ted.sym, for refcheck data).
# The core is linked whole (--whole-archive): the
# glue's entry stubs and the exit-list entry mystackexit (main.c) are
# referenced only from assembler or a linker set, which would not pull
# their members out of an archive.
# (The platform of the toolchain file defines no WHOLE_ARCHIVE feature of
# $<LINK_LIBRARY>; GNU ld's options.)
set(CMAKE_C_LINK_LIBRARY_USING_WHOLE_ARCHIVE
	"LINKER:--whole-archive" "<LINK_ITEM>" "LINKER:--no-whole-archive")
set(CMAKE_C_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED TRUE)
set(CMAKE_C_LINK_LIBRARY_USING_WHOLE_ARCHIVE ${CMAKE_C_LINK_LIBRARY_USING_WHOLE_ARCHIVE} PARENT_SCOPE)
set(CMAKE_C_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED TRUE PARENT_SCOPE)
set(blitz2_checkcore ${CMAKE_CURRENT_SOURCE_DIR}/checkcore.cmake)
set(blitz2_checkcore ${blitz2_checkcore} PARENT_SCOPE)
function(blitz2_program target)
	cmake_parse_arguments(PARSE_ARGV 1 arg "SYMBOLS" "CORE" "LIBS")
	if(NOT arg_CORE)
		set(arg_CORE blitz2_core)
	endif()
	add_executable(${target} ${arg_UNPARSED_ARGUMENTS})
	blitz2_compile(${target})
	if(BLITZ2_COVERAGE)
		cov_link(${target} ${target})
	endif()
	if(BLITZ2_BASEREL)
		target_link_options(${target} PRIVATE -fbaserel)
	endif()
	# -flto=auto: the LTRANS jobs of the partitions in parallel (without it
	# lto-wrapper warns that it compiles them one after the other); the
	# partitions do not depend on the number of jobs, the result is the same
	if(BLITZ2_LTO)
		target_link_options(${target} PRIVATE -flto=auto -Os)
	endif()
	# no symbol table in release builds
	if(NOT arg_SYMBOLS)
		target_link_options(${target} PRIVATE $<$<CONFIG:Release,MinSizeRel>:-s>)
	endif()
	target_link_options(${target} PRIVATE -Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/${target}.map)
	# Kickstart 1.x like the original (#936): libnix13 in front of the driver's
	# libnix20, whose helpers need Kickstart 2.0 (__udivsi3/__umodsi3 call
	# utility.library, which the startup code then opens; __nocommandline calls
	# AllocVec ...).  libnix13 has the same helpers with 1.x calls only.  The
	# multiply and divide helpers (__mulsi3, __divsi3, __udivsi3 ...) come
	# from libgcc, plain 68000 code, which therefore goes in front of
	# libnix20 as well: the libgcc the driver adds comes after it.
	target_link_libraries(${target} PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,${arg_CORE}>" ${arg_LIBS} nix13 gcc)
	set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${blitz2_src_files})
	if(arg_SYMBOLS)
		return()
	endif()
	set_target_properties(${target} PROPERTIES OUTPUT_NAME ${target} SUFFIX ""
		RUNTIME_OUTPUT_DIRECTORY ${BLITZ2_DIR})

	# check after every link; if it fails, the program does not count as
	# built: no libnix20 member, no base of a library Kickstart 1.3 does not
	# have (UtilityBase) - cmake/checklink-ks13.cmake; no BLITZ2_AB3 in the
	# sources of the core and its extensions, src/, except src/ext.h -
	# checkcore.cmake (CMake runs no POST_BUILD for a library: the
	# programs check the core they link, and relink after a change of any
	# file of src/)
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake
			${CMAKE_CURRENT_BINARY_DIR}/${target}.map ${target}
		COMMAND ${CMAKE_COMMAND} -P ${blitz2_checkcore}
			${blitz2_src_files}
		VERBATIM)
endfunction()
# blitz2: the launcher, the program the user starts (spec
# editor/program-start, design D6/D7 of the change compiler-static-library):
# it runs Blitz2:ted, or Blitz2:blitz2-compiler for a command line whose
# first argument begins with '-', in its own process and returns its
# return code.  No libnix: launcher/start.c is the entry (the first object
# of the link), launcher/launcher.c the rest; only calls Kickstart 1.3 has.
add_executable(blitz2 launcher/start.c launcher/launcher.c)
target_compile_options(blitz2 PRIVATE -Os -fomit-frame-pointer -ffreestanding -fno-builtin
	-Wall -Wno-pointer-sign)
own_warnings(blitz2)
target_link_options(blitz2 PRIVATE -nostartfiles -nostdlib
	$<$<CONFIG:Release,MinSizeRel>:-s>)
set_target_properties(blitz2 PROPERTIES SUFFIX "" RUNTIME_OUTPUT_DIRECTORY ${BLITZ2_DIR})
# checks after every link; if one fails, blitz2 does not count as built:
# the entry at the first byte of the only code hunk (hunkcheck start: the
# first instruction of start.c, move.l 4(sp),-(sp)), one code hunk and a
# bss hunk (hunkcheck layout), every hunk stored whole (hunkcheck stored:
# Kickstart 1.x's LoadSeg leaves an unstored tail as it is, #963) and the
# size of the file (check-size.cmake, LAUNCHER_LIMIT bytes: the launcher
# stays a few hundred bytes, design D6)
set(LAUNCHER_LIMIT 1024)
set(launcher_start 0:2f2f0004)
set(launcher_layout code,bss)
add_dependencies(blitz2 host_tools)
add_custom_command(TARGET blitz2 POST_BUILD
	COMMAND ${HUNKCHECK} start $<TARGET_FILE:blitz2> ${launcher_start}
	COMMAND ${HUNKCHECK} layout ${launcher_layout} $<TARGET_FILE:blitz2>
	COMMAND ${HUNKCHECK} stored $<TARGET_FILE:blitz2>
	COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/check-size.cmake
		$<TARGET_FILE:blitz2> ${LAUNCHER_LIMIT}
	VERBATIM)
# the checks with broken input: ted (another start, other hunks, too
# large) must fail each of them
add_test(NAME blitz2_launcher_start_broken COMMAND ${HUNKCHECK} start $<TARGET_FILE:ted> ${launcher_start})
add_test(NAME blitz2_launcher_layout_broken COMMAND ${HUNKCHECK} layout ${launcher_layout} $<TARGET_FILE:ted>)
set_tests_properties(blitz2_launcher_start_broken blitz2_launcher_layout_broken PROPERTIES WILL_FAIL TRUE)
add_test(NAME blitz2_launcher_size_broken COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/check-size.cmake
	$<TARGET_FILE:ted> ${LAUNCHER_LIMIT})
set_tests_properties(blitz2_launcher_size_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"size:[ \n]+[^ \n]*/ted[ \n]+has[ \n]+[0-9]+[ \n]+bytes,[ \n]+more[ \n]+than[ \n]+1024")
set(xtra_dir ${PROJECT_SOURCE_DIR}/shared/xtra)
set(ab3job_dir ${PROJECT_SOURCE_DIR}/shared/ab3job)
set(tokenizer_dir ${PROJECT_SOURCE_DIR}/shared/tokenizer)
# blitz2-ab3 (only with BLITZ2_AB3, AB3 mode is suspended): the AB3
# modules; the mode of a source is decided with shared/xtra, the command
# line (-s SOURCE -e EXE: a command-line run, src/ab3main.c) parsed by
# shared/ab3job, AmiBlitz3's include names from shared/tokenizer
# (BLITZ2_AB3_SOURCES, BLITZ2_AB3_INCLUDE_DIRS: also for tedstub-ab3)
if(BLITZ2_AB3)
	set(BLITZ2_AB3_SOURCES ab3main ab3libs ab3res ab3inc ab3tok ab3dir ab3syn ab3sect ab3type
		ab3str ab3date ab3proc ab3chr clijob cliinc)
	list(TRANSFORM BLITZ2_AB3_SOURCES PREPEND ${BLITZ2_SRC_DIR}/)
	list(TRANSFORM BLITZ2_AB3_SOURCES APPEND .c)
	list(APPEND BLITZ2_AB3_SOURCES ${xtra_dir}/xtra.c ${xtra_dir}/xtra_ab3.c ${xtra_dir}/xtra_mode.c
		${ab3job_dir}/ab3args.c ${tokenizer_dir}/tokenizer.c)
	set(BLITZ2_AB3_INCLUDE_DIRS ${xtra_dir} ${ab3job_dir} ${tokenizer_dir})
	set(BLITZ2_AB3_SOURCES ${BLITZ2_AB3_SOURCES} PARENT_SCOPE)
	set(BLITZ2_AB3_INCLUDE_DIRS ${BLITZ2_AB3_INCLUDE_DIRS} PARENT_SCOPE)
endif()
# a command-line run (BLITZ2_CLI_SOURCES, blitz2-compiler and blitz2-ab3):
# the start (src/climain.c), the run of the job (src/clirun.c, the AB3
# parts in src/ab3cli.c) with TED's core (tedcore: loading and tokenising a
# source as TED does; src/clihooks.c, its hooks without a screen) on the
# headless editor (shared/edstub, the direct binding); shared/xtra for -r
set(BLITZ2_CLI_SOURCES ${BLITZ2_SRC_DIR}/climain.c ${BLITZ2_SRC_DIR}/clirun.c
	${BLITZ2_SRC_DIR}/clihooks.c ${EDSTUB_DIRECT_SOURCES})
if(BLITZ2_AB3)
	blitz2_program(blitz2-ab3 ${BLITZ2_CLI_SOURCES} src/ab3cli.c ${BLITZ2_AB3_SOURCES} LIBS tedcore)
	target_include_directories(blitz2-ab3 PRIVATE ${BLITZ2_AB3_INCLUDE_DIRS} ${EDSTUB_DIR})
endif()
# blitz2-compiler: the command-line compiler of Blitz Basic 2 (spec
# compiler/command-line-compiler): a command-line run in BB2 mode only,
# its command line (src/compargs.c) without the -mode of blitz2-ab3, the
# includes of a command-line run (src/cliinc.c, also in blitz2-ab3: the
# place of a message inside an include, the includes of text)
blitz2_program(blitz2-compiler ${BLITZ2_CLI_SOURCES} src/compargs.c src/clijob.c src/cliinc.c src/ext_bb2.c
	${xtra_dir}/xtra.c ${xtra_dir}/xtra_ab3.c ${ab3job_dir}/ab3args.c LIBS tedcore)
target_include_directories(blitz2-compiler PRIVATE ${xtra_dir} ${ab3job_dir} ${EDSTUB_DIR})
# the compiler's keywords for the grammar of the website's code blocks: the
# TK entries of the token list (src/toklist.h) as the committed
# site/data/compiler/blitz2.json, checked after every link of
# blitz2-compiler (toklist json --check, tools/toklist; it relinks after a
# change of src/ and of the file).  After an intended change of the keywords: build
# blitz2_keywords_update (writes the committed file) and commit it.
set(blitz2_keywords_json ${PROJECT_SOURCE_DIR}/site/data/compiler/blitz2.json)
set(blitz2_toklist ${CMAKE_CURRENT_SOURCE_DIR}/src/toklist.h)
add_custom_command(TARGET blitz2-compiler POST_BUILD
	COMMAND ${TOKLIST} json --check ${blitz2_keywords_json} ${blitz2_toklist}
	VERBATIM)
add_dependencies(blitz2-compiler host_tools)
set_property(TARGET blitz2-compiler APPEND PROPERTY LINK_DEPENDS ${blitz2_keywords_json})
add_custom_target(blitz2_keywords_update
	COMMAND ${TOKLIST} json -o ${blitz2_keywords_json} ${blitz2_toklist}
	DEPENDS host_tools
	COMMENT "Writing site/data/compiler/blitz2.json from programs/blitz2/src/toklist.h"
	VERBATIM)
# the check with broken input: a copy of the token list with a changed
# keyword must fail it, naming the line of the committed file
add_test(NAME blitz2_keywords_broken COMMAND ${CMAKE_COMMAND} -DTOKLIST=${TOKLIST}
	-DJSON=${blitz2_keywords_json} -DLIST=${blitz2_toklist} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/keywords-broken
	-DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/tests/keywords-broken.cmake -P ${WITH_WORKDIR})
set_tests_properties(blitz2_keywords_broken PROPERTIES PASS_REGULAR_EXPRESSION "keywords-broken: as expected")
# blitz2-compiler: its a4 area alone below the limit with a reserve
# (cmake/check-a4-area.cmake; ted's, TED with the compiler: programs/ted/CMakeLists.txt)
if(BLITZ2_BASEREL)
	add_custom_command(TARGET blitz2-compiler POST_BUILD
		COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/check-a4-area.cmake
			${CMAKE_CURRENT_BINARY_DIR}/blitz2-compiler.map
		VERBATIM)
endif()
# the check itself, on maps cut down to the lines it reads: blitz2's before
# its large buffers moved out of the a4 area (FAR_BSS, src/far.h) with
# ted's must fail it, today's pass; a map without ___data_size fails
set(a4area_maps ${CMAKE_CURRENT_SOURCE_DIR}/tests/a4area)
set(a4area_check ${PROJECT_SOURCE_DIR}/cmake/check-a4-area.cmake)
add_test(NAME blitz2_a4area_broken COMMAND ${CMAKE_COMMAND} -P ${a4area_check}
	${a4area_maps}/blitz2-before.map ${a4area_maps}/ted.map)
set_tests_properties(blitz2_a4area_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"a4 area too large: blitz2-before 38284 \\+ ted 26808 = 65092 bytes,[ \n]+limit[ \n]+61438")
add_test(NAME blitz2_a4area_nodatasize COMMAND ${CMAKE_COMMAND} -P ${a4area_check}
	${a4area_maps}/blitz2.map ${a4area_maps}/nodatasize.map)
set_tests_properties(blitz2_a4area_nodatasize PROPERTIES PASS_REGULAR_EXPRESSION
	"a4 area: no ___data_size in[ \n]+[^ ]*/nodatasize\\.map")
add_test(NAME blitz2_a4area_fits COMMAND ${CMAKE_COMMAND} -P ${a4area_check}
	${a4area_maps}/blitz2.map ${a4area_maps}/ted.map)
set_tests_properties(blitz2_a4area_fits PROPERTIES PASS_REGULAR_EXPRESSION
	"a4 area: blitz2 25476 \\+ ted 26808 = 52284 bytes, limit 61438")

# the check itself: the map of blitz2 linked without libnix13 (before #936)
# must fail it, once for each rule
set(checklink_broken ${CMAKE_CURRENT_SOURCE_DIR}/tests/checklink/libnix20.map)
foreach(t IN ITEMS
		"libnix20|libnix20\\.a\\(__udivsi3\\.o\\) \\(Kickstart 2\\.0 variant\\)"
		"stubs|libstubs\\.a\\(utility\\.o\\) \\(library not in Kickstart 1\\.3\\)"
		"utilitybase|UtilityBase defined")
	string(REPLACE "|" ";" t "${t}")
	list(GET t 0 name)
	list(GET t 1 regex)
	add_test(NAME blitz2_checklink_broken_${name} COMMAND ${CMAKE_COMMAND}
		-P ${PROJECT_SOURCE_DIR}/cmake/checklink-ks13.cmake ${checklink_broken} blitz2)
	set_tests_properties(blitz2_checklink_broken_${name} PROPERTIES
		PASS_REGULAR_EXPRESSION "not allowed in blitz2: ${regex}")
endforeach()
# and checkcore.cmake: a chunk file with a block of the former second
# build must fail it
add_test(NAME blitz2_checkcore_broken COMMAND ${CMAKE_COMMAND}
	-P ${CMAKE_CURRENT_SOURCE_DIR}/checkcore.cmake
	${CMAKE_CURRENT_SOURCE_DIR}/tests/checkcore/broken.c)
set_tests_properties(blitz2_checkcore_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"BLITZ2_AB3 not allowed in the compiler's sources.*tests/checkcore/broken\\.c")
# and a copy of ext_bb2.c with the define must fail it, named in the
# message; the real src/ext.h next to it, the only file allowed to have
# the define, must not be named
add_test(NAME blitz2_checkcore_broken_extbb2 COMMAND ${CMAKE_COMMAND}
	-P ${CMAKE_CURRENT_SOURCE_DIR}/checkcore.cmake
	${CMAKE_CURRENT_SOURCE_DIR}/src/ext.h ${CMAKE_CURRENT_SOURCE_DIR}/tests/checkcore/ext_bb2.c)
set_tests_properties(blitz2_checkcore_broken_extbb2 PROPERTIES
	PASS_REGULAR_EXPRESSION "BLITZ2_AB3 not allowed in the compiler's sources.*tests/checkcore/ext_bb2\\.c"
	FAIL_REGULAR_EXPRESSION "/src/ext\\.h")

# the check of compilerlib's unit table in the step of the core (the
# PRE_LINK command of blitz2_core_library, blitzlib unitmatch) with broken
# input: compilerlib's table against another library's code (the test
# library libs/tests/unitlib: other number, length and CRC-32, each named),
# and a table with more units than asmlibs.c has room for
add_test(NAME blitz2_embed_units_broken COMMAND ${BLITZLIB} unitmatch --max-units 64
	${COMPILERLIB_DIR}/compilerlib.lunits ${CMAKE_BINARY_DIR}/libs/tests/unitlib/unitlib.obj)
set_tests_properties(blitz2_embed_units_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"the table is for library 64030, the library is 64029\n.*the table is for [$][0-9A-F]+ bytes of code, the library has [$][0-9A-F]+\n.*the table is for code of CRC-32 [$][0-9A-F]+, the library's is [$][0-9A-F]+\n")
add_test(NAME blitz2_embed_units_room COMMAND ${BLITZLIB} unitmatch --max-units 4
	${COMPILERLIB_DIR}/compilerlib.lunits ${COMPILERLIB_DIR}/compilerlib.big)
set_tests_properties(blitz2_embed_units_room PROPERTIES PASS_REGULAR_EXPRESSION
	"compilerlib\\.lunits: [0-9]+ units, more than 4\n")

# the host tests of src/libhdr.c, src/libcode.c and src/libent.c on the
# built library files (tests/host/CMakeLists.txt builds them; their tests
# without files run there): blitz2_libhdr_files on acidlibs, deflibs,
# compilerlib.big and the variants' files (every acidlibs, deflibs and
# userlib *.obj below build/<preset>/variants: the RWE variants),
# blitz2_libcode_files on acidlibs, blitz2_libent_files on acidlibs and
# deflibs.  The figures of each file in the test's output.
set(blitz2_host_tests ${HOST_DIR}/blitz2-tests-host)
set(libhdr_files ${BLITZ2_DIR}/acidlibs ${BLITZ2_DIR}/deflibs ${COMPILERLIB_DIR}/compilerlib.big
	${CMAKE_BINARY_DIR}/variants)
list(JOIN libhdr_files "$<SEMICOLON>" libhdr_files)
add_test(NAME blitz2_libhdr_files COMMAND ${CMAKE_COMMAND} -E env "LIBHDR_FILES=${libhdr_files}"
	${blitz2_host_tests}/test_libhdr "[files]")
add_test(NAME blitz2_libcode_files COMMAND ${CMAKE_COMMAND} -E env "LIBCODE_FILES=${BLITZ2_DIR}/acidlibs"
	${blitz2_host_tests}/test_libcode "[files]")
add_test(NAME blitz2_libent_files COMMAND ${CMAKE_COMMAND} -E env
	"LIBENT_FILES=${BLITZ2_DIR}/acidlibs$<SEMICOLON>${BLITZ2_DIR}/deflibs"
	${blitz2_host_tests}/test_libent "[files]")

# ------------------------------------------------------- reference build
# The original blitz2.s v1.95 (archive/sources/blitz2-1.95) assembled with
# vasm as Devpac did (-nocase as in GenAm.opts): the reference of the port,
# in build/<preset>/programs/blitz2/ref/:
#   blitz2         the original compiler
#   blitz2.lst     vasm listing (addresses + opcodes)
#   blitz2.map     TSV address -> file:line, bytes, source
#   blitz2.labels  TSV address, label, file:line
# The same step checks that listing and binary agree (refcheck listing-verify)
# and that the file has only hunk types Kickstart 1.x knows (hunkcheck kick1).
# -kick1hunks: the relocations as HUNK_RELOC32 like Devpac, not vasm's
# short form (HUNK_DREL32), which LoadSeg only knows from Kickstart 2.0
# on - the reference runs on the A500 with Kickstart 1.3 as well
# (AMIGA-EMULATION-SETUP.md, "A500 machine").
if(NOT VASM)
	find_program(VASM vasmm68k_mot REQUIRED)
endif()
set(BLITZ2_ORIG_DIR ${PROJECT_SOURCE_DIR}/archive/sources/blitz2-1.95)
set(BLITZ2_REF_DIR ${CMAKE_CURRENT_BINARY_DIR}/ref)
set(BLITZ2_REF_INPUTS blitz2.s myoffs wbheader options2.src.new asmmac typereq
	options.src calcreq obj.info)
list(TRANSFORM BLITZ2_REF_INPUTS PREPEND ${BLITZ2_ORIG_DIR}/)
set(ref ${BLITZ2_REF_DIR}/blitz2)
add_custom_command(
	OUTPUT ${ref} ${ref}.lst ${ref}.map ${ref}.labels
	COMMAND ${CMAKE_COMMAND} -E make_directory ${BLITZ2_REF_DIR}
	COMMAND ${VASM} -quiet -devpac -nocase -m68000 -Fhunkexe -kick1hunks
		-nowarn=62 -nowarn=40 -nowarn=41 -nowarn=51
		-o ${ref} -L ${ref}.lst -Lall blitz2.s > /dev/null
	COMMAND ${REFCHECK} listing-map ${ref}.lst > ${ref}.map
	COMMAND ${REFCHECK} listing-labels ${ref}.lst > ${ref}.labels
	COMMAND ${REFCHECK} listing-verify ${ref}.lst ${ref}
	COMMAND ${HUNKCHECK} kick1 ${ref}
	DEPENDS ${BLITZ2_REF_INPUTS} ${REFCHECK} ${HUNKCHECK} host_tools
	WORKING_DIRECTORY ${BLITZ2_ORIG_DIR}
	COMMENT "Assembling the original blitz2.s (reference)"
	VERBATIM)
# not ALL: only the comparisons with the originals use it (the recording
# of the bug-orig tests, the TED oracle data); ctest originals_refbuild
# builds it for the preset originals
add_custom_target(blitz2_ref DEPENDS ${ref})
