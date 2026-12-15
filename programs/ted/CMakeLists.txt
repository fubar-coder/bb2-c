# ted - the C translation of TED 1.1, the Blitz Basic 2 editor (ted.s).
# It is the program BB2 starts (blitz2 runs it): TED with the compiler.

include(sources.cmake)

# archive/sources/ted-1.1: the original sources of TED 1.1 (ted.s and its
# includes, unchanged) - for the reference build below and for the
# resources: the binary includes of ted.s (incbin) as C arrays,
# src/core/res.c embeds the original files at build time (the fonts:
# TED-C's, generated from the original ones, below)
set(TED_ORIG_DIR ${PROJECT_SOURCE_DIR}/archive/sources/ted-1.1)
set(RES_DIR ${TED_ORIG_DIR})
set(RES_FILES sleep.bin pointer.bin src.info)
list(TRANSFORM RES_FILES PREPEND ${RES_DIR}/)

# ------------------------------------------------------- reference build
# The original ted.s assembled with vasm as Devpac did (-nocase as in
# GenAm.opts): the reference of the port (not the CD binary, which is a
# different build), in build/<preset>/programs/ted/ref/:
#   ted         the original TED
#   ted.lst     vasm listing (addresses + opcodes)
#   ted.map     TSV address -> file:line, bytes, source
#   ted.labels  TSV address, label, file:line
# The same step checks that listing and binary agree (refcheck listing-verify).
if(NOT VASM)
	find_program(VASM vasmm68k_mot REQUIRED)
endif()
# -kick1hunks: the relocations as HUNK_RELOC32 like Devpac, not vasm's
# short form (HUNK_DREL32), which LoadSeg only knows from Kickstart 2.0
# on - the reference runs on the A500 with Kickstart 1.3 as well
# (AMIGA-EMULATION-SETUP.md, "A500 machine").
set(REF_DIR ${CMAKE_CURRENT_BINARY_DIR}/ref)
set(REF_INPUTS ted.s myoffs wbheader aboutreq specialreq
	sleep.bin pointer.bin src.info rawed.obj filereq chars.b chars8.b)
list(TRANSFORM REF_INPUTS PREPEND ${TED_ORIG_DIR}/)
add_custom_command(
	OUTPUT ${REF_DIR}/ted ${REF_DIR}/ted.lst ${REF_DIR}/ted.map ${REF_DIR}/ted.labels
	COMMAND ${CMAKE_COMMAND} -E make_directory ${REF_DIR}
	COMMAND ${VASM} -quiet -devpac -nocase -m68000 -Fhunkexe -kick1hunks
		-nowarn=62 -nowarn=40 -nowarn=41 -nowarn=51
		-o ${REF_DIR}/ted -L ${REF_DIR}/ted.lst -Lall ted.s > /dev/null
	COMMAND ${REFCHECK} listing-map ${REF_DIR}/ted.lst > ${REF_DIR}/ted.map
	COMMAND ${REFCHECK} listing-labels ${REF_DIR}/ted.lst > ${REF_DIR}/ted.labels
	COMMAND ${REFCHECK} listing-verify ${REF_DIR}/ted.lst ${REF_DIR}/ted
	COMMAND ${HUNKCHECK} kick1 ${REF_DIR}/ted
	DEPENDS ${REF_INPUTS} ${REFCHECK} ${HUNKCHECK} host_tools
	WORKING_DIRECTORY ${TED_ORIG_DIR}
	COMMENT "Assembling the original ted.s (reference)"
	VERBATIM)
# not ALL: the comparisons with the originals use it (ted_ab_originals,
# the recording of the TED bug-orig tests, the TED oracle data; ctest
# originals_refbuild builds it for the preset originals) and the target
# ted-checkdata that writes the reference data of checkdata below
add_custom_target(ted_ref DEPENDS ${REF_DIR}/ted)
# the check "hunkcheck kick1" of the build step (here and of blitz2_ref) with
# an input assembled with and without -kick1hunks: the second must fail
foreach(k ON OFF)
	add_test(NAME hunkcheck_kick1_${k} COMMAND ${CMAKE_COMMAND} -DVASM=${VASM} -DHUNKCHECK=${HUNKCHECK}
		-DSRC=${PROJECT_SOURCE_DIR}/tools/tests/data/kick1hunks.s
		-DOUT=${CMAKE_CURRENT_BINARY_DIR}/kick1hunks-${k}.bin -DKICK1HUNKS=${k}
		-P ${PROJECT_SOURCE_DIR}/cmake/check-kick1hunks.cmake)
endforeach()
set_tests_properties(hunkcheck_kick1_OFF PROPERTIES WILL_FAIL TRUE)

# TED-C's screen fonts of 256 glyphs (fonts/fonts.cmake, spec
# tooling/ted-font): TED 1.1's chars8.b / chars.b and the glyph sources
# fonts/glyphs8.txt / glyphs6.txt, joined by tedfont into fonts/ of the
# build directory, checked in the same step
include(fonts/fonts.cmake)
ted_fonts(ted_fonts ${TEDFONT} ${CMAKE_CURRENT_BINARY_DIR}/fonts host_tools)
set_source_files_properties(src/core/res.c PROPERTIES
	COMPILE_OPTIONS "--embed-dir=${RES_DIR};--embed-dir=${TED_FONTS_DIR}"
	OBJECT_DEPENDS "${RES_FILES};${TED_FONT8};${TED_FONT6}")

set(core_sources)
foreach(m IN LISTS TED_CORE_MODULES)
	list(APPEND core_sources src/core/${m}.c)
endforeach()
add_library(tedcore STATIC ${core_sources} src/core/res.c)
target_include_directories(tedcore PUBLIC src/core)
add_dependencies(tedcore ted_fonts)
target_compile_options(tedcore PRIVATE -Wall -Wno-pointer-sign -Wno-parentheses)
own_warnings(tedcore)

set(amiga_sources)
foreach(m IN LISTS TED_AMIGA_MODULES)
	list(APPEND amiga_sources src/${m}.c)
endforeach()
file(GLOB glue_sources CONFIGURE_DEPENDS src/glue*.c)

# TED's objects (without link-time optimisation: the glue's assembler and
# the data that refcheck data checks by name stay as compiled).  The file
# requester core shared with freqlib is compiled here with TED's options;
# src/filereq_env.h is its environment.  The compiler's interfaces
# (b2api.h, b2host.h) come from programs/blitz2/src, searched after TED's
# own directories (both have headers of the same names).
add_library(tedobj OBJECT ${amiga_sources} ${glue_sources}
	${FILEREQ_DIR}/filereq_core.c)
target_include_directories(tedobj PRIVATE src src/core ${FILEREQ_DIR} ${PROGRUN_DIR})
# the release version in ted's $VER: string (src/main.c; no date: the build
# stays reproducible)
target_compile_definitions(tedobj PRIVATE BB2C_VERSION="${BB2C_RELEASE_VERSION}")
target_include_directories(tedobj AFTER PRIVATE ${BLITZ2_SRC_DIR})
target_compile_options(tedobj PRIVATE
	-fomit-frame-pointer -fno-strict-aliasing
	-Wall -Wno-pointer-sign -Wno-parentheses)
own_warnings(tedobj)
option(TED_BASEREL "address globals relative to a4 (-fbaserel)" ON)
# the coverage configuration: TED's sources with gcov (shared/cov/gcovw.h;
# change coverage-ted-libs, D1), lines and branches, written to
# TEST:cov/ted-N.gcs when ted ends (and TED's core in blitz2-compiler,
# which links it too, to TEST:cov/blitz2-compiler-N.gcs).  Its counters
# and data do not fit into the a4 area, so the programs on the compiler
# are built without -fbaserel there (BLITZ2_BASEREL, programs/blitz2)
if(BLITZ2_COVERAGE)
	set(TED_BASEREL OFF)
	gcov_instrument(tedcore)
	gcov_instrument(tedobj)
endif()
if(TED_BASEREL)
	target_compile_options(tedcore PRIVATE -fbaserel)
	target_compile_options(tedobj PRIVATE -fbaserel)
endif()

# ted: the program, TED with the compiler linked in (change
# compiler-static-library, design D4): blitz2's start (progmain.c: the
# stack, the arguments of the CLI or the Workbench), TED as the master of
# the compiler (src/main.c prog_session: b2_create ... b2_destroy around
# its init and main loop), the compiler library and TED's objects, which
# implement the editor's services of b2host.h (src/host.c);
# libnix13's startup, link-time optimisation of the compiler, one a4 area
# (blitz2_program, programs/blitz2).  ted.sym: the same link with symbols,
# for refcheck data below and for debugging (strip cannot handle the
# baserel data hunk, so it is linked twice).  Every core module is linked
# (whole archive).
set(ted_program_sources ${BLITZ2_SRC_DIR}/progmain.c ${BLITZ2_SRC_DIR}/incmsg_ed.c
	 $<TARGET_OBJECTS:tedobj> $<TARGET_OBJECTS:progrun>)
blitz2_program(ted ${ted_program_sources} LIBS "$<LINK_LIBRARY:WHOLE_ARCHIVE,tedcore>")
blitz2_program(ted_sym ${ted_program_sources} SYMBOLS LIBS "$<LINK_LIBRARY:WHOLE_ARCHIVE,tedcore>")
set_target_properties(ted_sym PROPERTIES OUTPUT_NAME ted.sym SUFFIX "")
if(BLITZ2_COVERAGE)
	gcov_link(ted ted)
	gcov_link(ted_sym ted)
endif()

# checks after every link besides blitz2_program's (checklink-ks13); if one fails, ted does not count as built:
#   - every code label of ted.s exactly once as "ted.s:NNN label" in src/
#     (refcheck labels; a changed comment rebuilds the object, so ted relinks)
#   - the a4 area of the program (TED and the compiler) below the limit
#     with a reserve (cmake/check-a4-area.cmake)
add_dependencies(ted host_tools)
add_custom_command(TARGET ted POST_BUILD
	COMMAND ${REFCHECK} labels -q ${TED_ORIG_DIR}/ted.s ${CMAKE_CURRENT_SOURCE_DIR}/src
	VERBATIM)
if(TED_BASEREL AND BLITZ2_BASEREL)
	add_custom_command(TARGET ted POST_BUILD
		COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/check-a4-area.cmake
			${CMAKE_CURRENT_BINARY_DIR}/ted.map
		VERBATIM)
endif()
add_subdirectory(tests/oracle)

# the data of the C build against the reference build of ted.s, after every
# link of ted.sym (it has the symbols): checkdata.tsv lists C symbol, start
# label, end label or size - fonts, pointers, option block, texts, screen,
# window, gadgets, menus, requesters (534 checks; relocated longs of the
# reference are skipped).  ted is linked only after this check passed.
# The reference bytes are committed generated data,
# tests/data/ted-checkdata.txt (refcheck data-ref), so the build assembles
# no ted.s: the target ted-checkdata writes them after a change of
# checkdata.tsv, ctest ted_checkdata_reference (preset originals) checks
# that they are those of a fresh reference build.
# checkdata-intended.txt, if there: the checks that differ on purpose
# (fixed original bugs, "CSYM<TAB>#NNN<TAB>NOTE"); each of them must
# differ, a stale entry fails (configure again after adding the file).
set(CHECKDATA_REF ${PROJECT_SOURCE_DIR}/tests/data/ted-checkdata.txt)
add_dependencies(ted_sym host_tools)
set(checkdata_intended)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/checkdata-intended.txt)
	set(checkdata_intended ${CMAKE_CURRENT_SOURCE_DIR}/checkdata-intended.txt)
endif()
set_property(TARGET ted_sym APPEND PROPERTY
	LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/checkdata.tsv ${CHECKDATA_REF} ${checkdata_intended})
add_custom_command(TARGET ted_sym POST_BUILD
	COMMAND ${REFCHECK} data -q ${CMAKE_CURRENT_SOURCE_DIR}/checkdata.tsv
		${CHECKDATA_REF} $<TARGET_FILE:ted_sym> ${checkdata_intended}
	VERBATIM)
# writing tests/data/ted-checkdata.txt (not ALL: after a change of
# checkdata.tsv, from the reference build)
add_custom_target(ted-checkdata
	COMMAND ${REFCHECK} data-ref ${CMAKE_CURRENT_SOURCE_DIR}/checkdata.tsv
		${REF_DIR}/ted.lst ${REF_DIR}/ted -o ${CHECKDATA_REF}
	DEPENDS ted_ref host_tools
	COMMENT "Reference data of checkdata (tests/data/ted-checkdata.txt)"
	VERBATIM)
# ctest ted_checkdata_reference (label originals): the reference data from
# a fresh reference build into the build directory, equal to the committed
# ones (checkdata-reference.cmake); with broken input: a changed byte
# fails, the same file passes (no reference build)
set(checkdata_check ${CMAKE_CURRENT_SOURCE_DIR}/checkdata-reference.cmake)
add_test(NAME ted_checkdata_reference COMMAND ${CMAKE_COMMAND} -DREFCHECK=${REFCHECK}
	-DTABLE=${CMAKE_CURRENT_SOURCE_DIR}/checkdata.tsv -DLISTING=${REF_DIR}/ted.lst
	-DREFERENCE=${REF_DIR}/ted -DOUT=${CMAKE_CURRENT_BINARY_DIR}/ted-checkdata.txt
	-DDATA=${CHECKDATA_REF} -P ${checkdata_check})
set_tests_properties(ted_checkdata_reference PROPERTIES LABELS originals
	FIXTURES_REQUIRED originals_refbuild)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CHECKDATA_REF})
file(READ ${CHECKDATA_REF} checkdata_ref_text)
string(REGEX MATCH "\nsleep\t[^\t]*\t(.)" m "${checkdata_ref_text}")
if(CMAKE_MATCH_1 STREQUAL "0")
	set(m 1)
else()
	set(m 0)
endif()
string(REGEX REPLACE "\n(sleep\t[^\t]*\t).([^\n]*)" "\n\\1${m}\\2" checkdata_ref_text
	"${checkdata_ref_text}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ted-checkdata-wrong.txt "${checkdata_ref_text}")
foreach(name right wrong)
	set(f ${CHECKDATA_REF})
	if(name STREQUAL "wrong")
		set(f ${CMAKE_CURRENT_BINARY_DIR}/ted-checkdata-wrong.txt)
	endif()
	add_test(NAME ted_checkdata_reference_check_${name} COMMAND ${CMAKE_COMMAND} -DNO_RUN=ON
		-DOUT=${f} -DDATA=${CHECKDATA_REF} -P ${checkdata_check})
endforeach()
set_tests_properties(ted_checkdata_reference_check_right PROPERTIES
	PASS_REGULAR_EXPRESSION "are those of the reference build")
set_tests_properties(ted_checkdata_reference_check_wrong PROPERTIES WILL_FAIL ON)
# the intended list on the real build (tables and lists of the build
# directory): a check that differs, listed (passes) and not listed (must
# fail); a listed check that is equal (stale, must fail)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/checkdata_differs.tsv
	"_sleep_\tpointer\tpointerf\tbroken: another label\n_pointer\tpointer\tpointerf\tequal\n")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/checkdata_intended.txt
	"_sleep_\t#1\tthe broken entry\n")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/checkdata_stale.txt
	"_sleep_\t#1\tthe broken entry\n_pointer\t#2\tequal: stale\n")
set(checkdata_args ${CMAKE_CURRENT_BINARY_DIR}/checkdata_differs.tsv
	${CHECKDATA_REF} $<TARGET_FILE:ted_sym>)
add_test(NAME ted_checkdata_intended COMMAND ${REFCHECK} data ${checkdata_args}
	${CMAKE_CURRENT_BINARY_DIR}/checkdata_intended.txt)
add_test(NAME ted_checkdata_unlisted COMMAND ${REFCHECK} data ${checkdata_args})
add_test(NAME ted_checkdata_stale COMMAND ${REFCHECK} data ${checkdata_args}
	${CMAKE_CURRENT_BINARY_DIR}/checkdata_stale.txt)
set_tests_properties(ted_checkdata_intended PROPERTIES
	PASS_REGULAR_EXPRESSION "intended _sleep_ .*checkdata: 2 checks, 0 failed, 1 intended")
set_tests_properties(ted_checkdata_unlisted PROPERTIES
	PASS_REGULAR_EXPRESSION "FAIL    _sleep_ .*checkdata: 2 checks, 1 failed")
set_tests_properties(ted_checkdata_stale PROPERTIES
	PASS_REGULAR_EXPRESSION "STALE   _pointer .*checkdata: 2 checks, 1 failed, 1 intended")
add_dependencies(ted ted_sym)

