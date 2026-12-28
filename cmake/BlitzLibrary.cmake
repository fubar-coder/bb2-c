# blitz_library(NAME [VARIANT DIR] [OBJ PATH] [OPTIMIZE PROFILE] [UNITS] SOURCES...
#               [CHECK FILES...])
# - one Blitz Basic 2 library from C
#   OPTIMIZE PROFILE  the optimisation flags (BLITZLIB_OPTIMIZE_PROFILE,
#                 below): size (default) or speed.  A caller that builds
#                 a library in several variants passes the same profile to
#                 each of them
#   VARIANT DIR   the variant (libs/variants/NAME, a test variant in
#                 libs/tests/variants): its directory comes first in the
#                 include path, so its libnums.h (the library numbers,
#                 blitzlib.h includes <libnums.h>) is taken; default
#                 BLITZ_DEFAULT_VARIANT
#   OBJ PATH      the library file (default NAME.obj in the build
#                 directory), e.g. in the userlibs directory of a variant
#   CHECK FILES   in the same step: its number is in none of FILES (the
#                 acidlibs and deflibs it is loaded with; blitzlib numbers)
#   UNITS         the library is linked by units (change
#                 compilerlib-routine-linking): its sources compiled with
#                 -ffunction-sections -fdata-sections (one section per
#                 function and object, a unit each; BLITZLIB_UNITS
#                 defined: an error check routine of BLITZ_ERRCHK_ASM in
#                 a section of its own, blitzlib.h) and its link with a
#                 map, NAME.map beside NAME.linked; in the same step,
#                 after blitzlib check, its unit table (blitzlib units:
#                 the units and their references from the objects and
#                 the map, checked against the library file; refused, the
#                 library is not built), OBJ's name with .lunits beside
#                 the library file.  Off for every library
#                 but compilerlib and the test library libs/tests/unitlib,
#                 so that the others stay byte for byte as they are
#   LINK LIBS     more libraries of the toolchain for its link, before
#                 libgcc (covlib: gcov)
#   ALLOW33       the library may have the number 33, which is reserved for
#                 literallib (#1018): RIDosLib of the RWE variants
#                 (blitzlib check/numbers --allow-33)
#   CMDREF G/N    in the same step: the command table of the library
#                 (blitzlib cmdref, CMDREF_DIR/G/N.json) equals the committed
#                 site/data/libraries/G/N.json, the data of the website's
#                 command reference (tools/blitzlib/cmdref-check.cmake: cmake -E
#                 compare_files).  After an
#                 intended change: build the target cmdref_update, which
#                 copies the generated files into the site
#   libNAME.a     the library as static library
#   NAME.linked   the link with symbols (for disassembly and comparisons)
#   NAME.obj      the library file in Blitz 2 format (one code hunk, header
#                 + token table at offset 0), as found in blitz2:acidlibs /
#                 deflibs / userlibs: NAME.linked stripped (= ld -s).
#                 libs/blitzlib.ld already makes the layout; the relocs stay
#                 in ld's order, a library without relocs has no
#                 HUNK_RELOC32 - both fine for blitz2.s loadalib.
#                 The same build step checks the sources first (no
#                 section directive in their assembler,
#                 check-asm-sections.cmake), then the __entrypoint
#                 routines of the objects (blitzlib entrypoints: a6 kept,
#                 no call or jump into them, not folded with another
#                 function; BLITZ_ENTRYPOINT in blitzlib.h; the data
#                 labels from the sources compiled to assembler, the
#                 object library NAME_asm), then that -mregparm changes
#                 no function that the library's assembler calls (blitzlib
#                 regparm: NAME_asm against NAME_asm0, the same with
#                 -mregparm=0), then the
#                 library (blitzlib
#                 check: one hunk, header, token table, no reference from the normal
#                 code into the error check area, no check thunk calling a
#                 check function in the normal code): if the check fails, NAME.obj does
#                 not count as built and nothing that uses it is built.
# The compiler options are the Blitz library conventions (include/blitzlib.h):
# a3 string pointer, a4 locals, a5 globals of the Blitz program.
set(BLITZLIB_LD ${CMAKE_CURRENT_LIST_DIR}/../libs/blitzlib.ld)
# the coverage configuration (BLITZ2_COVERAGE, preset amiga-cov): every
# library with gcov, its table of the gcov data (shared/cov/gcovtab.c, not
# instrumented) linked in after its constants (libs/blitzlib.ld); its
# assembler routines and error checks are not instrumented (BLITZLIB_GCOV,
# blitzlib.h: the counter code would change their registers).  Without
# gcov (change coverage-ted-libs, D2): a library of debuglib.c (its inline
# assembler conflicts with the instrumentation) and a library with
# __entrypoint routines, for now (#1414; BLITZ_ENTRYPOINT: such a routine saves no
# register, and the counter code of the routine and of the functions
# inlined into it takes a6, which the register rule keeps)
include(${CMAKE_CURRENT_LIST_DIR}/../shared/cov/cov.cmake)
set(BLITZLIB_GCOVTAB ${CMAKE_CURRENT_LIST_DIR}/../shared/cov/gcovtab.c)
cmake_path(NORMAL_PATH BLITZLIB_GCOVTAB)
set(BLITZLIB_INCLUDE ${CMAKE_CURRENT_LIST_DIR}/../libs/include)

# the libraries' view of the NDK's inline headers (cmake/ndk-calls.cmake):
# one shadow inline/X.h per NDK header, generated here from
# libs/include/ndk/functions.list and the safe forms in
# libs/include/ndk/safe/, first in the include path of every library, so
# that a call of an NDK function with a parameter in a3/a4 either keeps
# the register or does not compile.  blitz2 and TED do not see them.
include(${CMAKE_CURRENT_LIST_DIR}/ndk-calls.cmake)
set(BLITZLIB_NDK_INLINE ${AMIGA_TOOLCHAIN_PREFIX}/m68k-amigaos/ndk-include/inline)
set(BLITZLIB_NDK_LIST ${CMAKE_CURRENT_LIST_DIR}/../libs/include/ndk/functions.list)
set(BLITZLIB_NDK_SAFE ${CMAKE_CURRENT_LIST_DIR}/../libs/include/ndk/safe)
cmake_path(NORMAL_PATH BLITZLIB_NDK_LIST)
cmake_path(NORMAL_PATH BLITZLIB_NDK_SAFE)
set(BLITZLIB_NDK_SHADOW ${CMAKE_BINARY_DIR}/libs/include/ndk)
if(NOT EXISTS ${BLITZLIB_NDK_INLINE}/exec.h)
	message(FATAL_ERROR "no NDK inline headers in ${BLITZLIB_NDK_INLINE} (AMIGA_TOOLCHAIN_PREFIX)")
endif()
file(GLOB _ndk_safe_files CONFIGURE_DEPENDS ${BLITZLIB_NDK_SAFE}/*.h)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
	${BLITZLIB_NDK_LIST} ${_ndk_safe_files})
ndk_check_list(${BLITZLIB_NDK_INLINE} ${BLITZLIB_NDK_LIST})
ndk_shadow_headers(${BLITZLIB_NDK_INLINE} ${BLITZLIB_NDK_LIST} ${BLITZLIB_NDK_SAFE}
	${BLITZLIB_NDK_SHADOW})

# the optimisation profiles of blitz_library(OPTIMIZE ...); every profile
# optimises, also in Debug builds: -O0 would call libgcc (@__mulsi3 ...)
# - size: -Os, the default; blitz2 copies a whole library into every
#   program that uses it, so its size counts in every executable.
#   -freorder-blocks-algorithm=simple: at -Os on AmigaOS GCC lays out
#   the blocks with STC (AmigaPorts gcc f3c64ce84, "m68k: prefer STC
#   block layout for size on AmigaOS"), which merges shared tails and
#   adds taken jumps on hot paths (the string copy of strings2lib: 16
#   to 26 cycles more per copy); simple is the plain -Os layout and
#   keeps them in line (tests/perf: bproc, bstr, bgfx Print and QBlit
#   faster). The libraries of BLITZLIB_STC_LIBRARIES keep STC: with
#   simple, collslib's ShapesHit, SpritesHit and RectsHit get slower,
#   and 2dlib is 76 bytes larger without a measured gain
# - speed: -O2 for the compute libraries whose loops -Os makes slow (a
#   byte copy loop of about 50 instead of 22 cycles on the 68000).
#   -fno-tree-scev-cprop: the final value replacement of -O2 turns a sum
#   over a loop into a 32-bit multiply, a libgcc call (@__mulsi3) on the
#   68000; -fno-inline-small-functions -fno-inline-functions: inlining
#   is most of -O2's growth and little of its gain (static inline
#   functions are still inlined)
set(BLITZLIB_OPTIMIZE_size -Os -freorder-blocks-algorithm=simple)
set(BLITZLIB_STC_LIBRARIES 2dlib collslib)
set(BLITZLIB_OPTIMIZE_speed -O2 -fno-tree-scev-cprop
	-fno-inline-small-functions -fno-inline-functions)

# the compiler options of every library, before and after the profile
# (also used by the compile tests of the shadow headers, CMakeLists.txt).
# -mregparm=2: a C function of a library takes its first two integer
# arguments in d0/d1 and its first two pointers in a0/a1 (#1371; smaller
# and faster than the stack).  The Blitz calling convention stays: the
# entries, init/finit, the error checks, tokejsr/ALibJsr and the
# __entrypoint routines have BL_REG on every parameter (or none), which
# wins over regparm; NDK calls go through the inline headers (and a
# library calls no libgcc helper).  Not more than 2: with 4 the fourth
# pointer goes to a3, the Blitz string pointer (-ffixed-a3 does not keep
# the compiler from it)
set(BLITZLIB_OPTIONS_BEFORE
	-fomit-frame-pointer
	-mregparm=2
	-ffixed-a3 -ffixed-a4 -ffixed-a5   # Blitz string pointer/locals/globals (blitzlib.h)
	-fno-toplevel-reorder          # token table in definition order
	-ffreestanding -fno-tree-loop-distribute-patterns)   # no libc: no memset/memcpy calls
set(BLITZLIB_OPTIONS_AFTER
	-fno-strict-aliasing
	-Wall -Wno-pointer-sign ${OWN_WARNINGS})

# the variant of the libraries built to blitz2/acidlibs and deflibs (and
# checked against the CD): libs/variants/NAME/libnums.h
set(BLITZ_DEFAULT_VARIANT bb2-2.10 CACHE STRING
	"variant of the libraries (libs/variants/NAME) built to blitz2/acidlibs, deflibs")
get_filename_component(BLITZ_VARIANTS_SOURCE ${CMAKE_CURRENT_LIST_DIR}/../libs/variants ABSOLUTE)
set(BLITZ_DEFAULT_VARIANT_DIR ${BLITZ_VARIANTS_SOURCE}/${BLITZ_DEFAULT_VARIANT})
if(NOT EXISTS ${BLITZ_DEFAULT_VARIANT_DIR}/libnums.h)
	message(FATAL_ERROR "BLITZ_DEFAULT_VARIANT ${BLITZ_DEFAULT_VARIANT}: no ${BLITZ_DEFAULT_VARIANT_DIR}/libnums.h")
endif()

# the command tables of the libraries with CMDREF, as blitzlib cmdref
# generates them (site/data/libraries holds the committed ones)
set(CMDREF_DIR ${CMAKE_BINARY_DIR}/cmdref)
set(CMDREF_SITE_DIR ${CMAKE_CURRENT_LIST_DIR}/../site/data/libraries)
cmake_path(NORMAL_PATH CMDREF_SITE_DIR)
# the variant whose acidlibs and deflibs the committed files describe (its
# library numbers): with another BLITZ_DEFAULT_VARIANT they are not checked
set(CMDREF_VARIANT bb2-2.10)
set(CMDREF_CHECK ${CMAKE_CURRENT_LIST_DIR}/../tools/blitzlib/cmdref-check.cmake)
cmake_path(NORMAL_PATH CMDREF_CHECK)

# the check that a library source writes no section directive of its own
# (#1057), in the build step of every library
set(BLITZLIB_ASM_SECTIONS_CHECK ${CMAKE_CURRENT_LIST_DIR}/check-asm-sections.cmake)
cmake_path(NORMAL_PATH BLITZLIB_ASM_SECTIONS_CHECK)

function(blitz_library name)
	cmake_parse_arguments(PARSE_ARGV 1 arg "ALLOW33;UNITS" "VARIANT;OBJ;CMDREF;OPTIMIZE" "CHECK;LINK")
	if(NOT arg_OPTIMIZE)
		set(arg_OPTIMIZE size)
	endif()
	if(NOT DEFINED BLITZLIB_OPTIMIZE_${arg_OPTIMIZE})
		message(FATAL_ERROR "blitz_library(${name}): no OPTIMIZE profile ${arg_OPTIMIZE} (size, speed)")
	endif()
	add_library(${name} STATIC ${arg_UNPARSED_ARGUMENTS})
	# the coverage configuration: gcov, but not for debuglib.c and not for
	# a library with __entrypoint routines (BLITZ_ENTRYPOINT, below)
	set(gcov ${BLITZ2_COVERAGE})
	foreach(src IN LISTS arg_UNPARSED_ARGUMENTS)
		if(NOT gcov)
			break()
		endif()
		cmake_path(ABSOLUTE_PATH src BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} OUTPUT_VARIABLE abs)
		file(STRINGS ${abs} ep REGEX "BLITZ_ENTRYPOINT" LIMIT_COUNT 1)
		if(ep OR src MATCHES "(^|/)debuglib\\.c$")
			set(gcov OFF)
		endif()
	endforeach()
	if(gcov)
		gcov_instrument(${name})
		target_compile_definitions(${name} PRIVATE BLITZLIB_GCOV=1)   # blitzlib.h
		gcov_exclude_options(excl)
		target_sources(${name} PRIVATE ${BLITZLIB_GCOVTAB})
		set_source_files_properties(${BLITZLIB_GCOVTAB} DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
			PROPERTIES COMPILE_OPTIONS "${excl}")
	endif()
	if(NOT arg_VARIANT)
		set(arg_VARIANT ${BLITZ_DEFAULT_VARIANT_DIR})
	endif()
	target_include_directories(${name} BEFORE PUBLIC ${arg_VARIANT})
	target_include_directories(${name} BEFORE PRIVATE ${BLITZLIB_NDK_SHADOW})
	target_include_directories(${name} PUBLIC ${BLITZLIB_INCLUDE})
	target_compile_options(${name} PRIVATE
		${BLITZLIB_OPTIONS_BEFORE}
		${BLITZLIB_OPTIMIZE_${arg_OPTIMIZE}}   # the profile (above)
		${BLITZLIB_OPTIONS_AFTER})
	# the libraries that keep the STC block layout (BLITZLIB_STC_LIBRARIES,
	# by the name without its variant prefix; the later option wins)
	string(REGEX REPLACE "^.*-" "" base ${name})
	if(arg_OPTIMIZE STREQUAL "size" AND base IN_LIST BLITZLIB_STC_LIBRARIES)
		target_compile_options(${name} PRIVATE -freorder-blocks-algorithm=stc)
	endif()
	set(linked ${CMAKE_CURRENT_BINARY_DIR}/${name}.linked)
	set(map)
	set(mapfile)
	set(lunits)
	set(units)
	if(arg_UNITS)
		target_compile_options(${name} PRIVATE -ffunction-sections -fdata-sections)
		target_compile_definitions(${name} PRIVATE BLITZLIB_UNITS=1)
		set(mapfile ${CMAKE_CURRENT_BINARY_DIR}/${name}.map)
		set(map -Wl,-Map=${mapfile})
	endif()
	set(obj ${CMAKE_CURRENT_BINARY_DIR}/${name}.obj)
	if(arg_OBJ)
		set(obj ${arg_OBJ})
		get_filename_component(dir ${obj} DIRECTORY)
		file(MAKE_DIRECTORY ${dir})
	endif()
	set(check)
	set(allow33)
	set(allow33_numbers)
	if(arg_ALLOW33)
		set(allow33 --allow-33)
		set(allow33_numbers --allow-33 ${obj})
	endif()
	if(arg_CHECK)
		set(check COMMAND ${BLITZLIB} numbers ${allow33_numbers} ${obj} ${arg_CHECK})
	endif()
	set(cmdref)
	set(cmdref_files)
	set(cmdref_deps)
	if(arg_CMDREF)
		string(REGEX MATCH "^([^/]+)/([^/]+)$" m "${arg_CMDREF}")
		if(NOT m)
			message(FATAL_ERROR "blitz_library(${name}): CMDREF ${arg_CMDREF} is not GROUP/NAME")
		endif()
		set(generated ${CMDREF_DIR}/${arg_CMDREF}.json)
		set(committed ${CMDREF_SITE_DIR}/${arg_CMDREF}.json)
		file(MAKE_DIRECTORY ${CMDREF_DIR}/${CMAKE_MATCH_1})
		set(cmdref COMMAND ${CMAKE_COMMAND} -DBLITZLIB=${BLITZLIB} -DLIB=${obj}
			-DGROUP=${CMAKE_MATCH_1} -DNAME=${CMAKE_MATCH_2} -DOUT=${generated}
			-DCOMMITTED=${committed} -P ${CMDREF_CHECK})
		set(cmdref_files ${generated})
		set_property(GLOBAL APPEND PROPERTY CMDREF_LIBRARIES ${arg_CMDREF})
		# a new library has no committed file yet: the check fails until
		# cmdref_update has copied it (then configure again)
		set(cmdref_deps ${CMDREF_CHECK})
		if(EXISTS ${committed})
			list(APPEND cmdref_deps ${committed})
		endif()
	endif()
	# the compiler's assembler output of the library's sources, with the
	# library's options (its target's, also those added after this call)
	# and -mmangle-regparm (a function that takes arguments in registers
	# is named after them): NAME_asm; NAME_asm0 the same with -mregparm=0.
	# The data labels for the entrypoint check, both for the regparm check
	foreach(asm asm asm0)
		add_library(${name}_${asm} OBJECT EXCLUDE_FROM_ALL ${arg_UNPARSED_ARGUMENTS})
		target_include_directories(${name}_${asm} PRIVATE
			$<TARGET_PROPERTY:${name},INCLUDE_DIRECTORIES>)
		target_compile_definitions(${name}_${asm} PRIVATE
			$<TARGET_PROPERTY:${name},COMPILE_DEFINITIONS>)
		target_compile_options(${name}_${asm} PRIVATE $<TARGET_PROPERTY:${name},COMPILE_OPTIONS>
			-mmangle-regparm -S)
	endforeach()
	target_compile_options(${name}_asm0 PRIVATE -mregparm=0)
	list(TRANSFORM arg_LINK PREPEND -l OUTPUT_VARIABLE link)
	set(sources)
	foreach(src IN LISTS arg_UNPARSED_ARGUMENTS)
		cmake_path(ABSOLUTE_PATH src BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
		list(APPEND sources ${src})
	endforeach()
	list(JOIN sources "|" sources)
	if(arg_UNITS)
		# the unit table beside the library file (OBJ's name, .lunits)
		get_filename_component(objdir ${obj} DIRECTORY)
		get_filename_component(objname ${obj} NAME_WE)
		set(lunits ${objdir}/${objname}.lunits)
		set(units COMMAND ${BLITZLIB} units --objdump ${CMAKE_OBJDUMP} --map ${mapfile}
			--lib ${obj} ${lunits} $<TARGET_FILE:${name}>)
	endif()
	add_custom_command(OUTPUT ${obj} ${lunits}
		BYPRODUCTS ${cmdref_files} ${mapfile}
		COMMAND ${CMAKE_COMMAND} -DSOURCES=${sources} -P ${BLITZLIB_ASM_SECTIONS_CHECK}
		COMMAND ${BLITZLIB} entrypoints --objdump ${CMAKE_OBJDUMP} $<TARGET_FILE:${name}>
			--asm $<TARGET_OBJECTS:${name}_asm>
		COMMAND ${BLITZLIB} regparm --with $<TARGET_OBJECTS:${name}_asm>
			--without $<TARGET_OBJECTS:${name}_asm0>
		COMMAND ${CMAKE_C_COMPILER} -m${AMIGA_CPU} -noixemul -nostartfiles -nostdlib
			-Wl,-T,${BLITZLIB_LD} ${map}
			-Wl,--whole-archive $<TARGET_FILE:${name}> -Wl,--no-whole-archive ${link} -lgcc
			-o ${linked}
		COMMAND ${CMAKE_STRIP} -o ${obj} ${linked}
		COMMAND ${BLITZLIB} check ${allow33} ${obj}
		${units}
		${check}
		${cmdref}
		DEPENDS ${name} ${name}_asm $<TARGET_OBJECTS:${name}_asm> ${name}_asm0
			$<TARGET_OBJECTS:${name}_asm0> ${BLITZLIB_LD} ${BLITZLIB}
			${arg_CHECK} ${cmdref_deps} host_tools ${BLITZLIB_ASM_SECTIONS_CHECK}
		COMMENT "Blitz library ${name}.obj"
		VERBATIM COMMAND_EXPAND_LISTS)
	add_custom_target(${name}_obj ALL DEPENDS ${obj})
endfunction()

# biglib_join(TARGET OUTPUT OBJS... [CHECK FILES...]) - join library files
# into one BigLib file (blitz2:acidlibs, deflibs) with the host tool
# blitzlib join (tools/blitzlib).  In the same build step: no library number twice in OUTPUT
# and the files CHECK (the other library files the compiler loads with it,
# e.g. acidlibs for deflibs; blitzlib numbers) - two libraries with one number
# would have the same tokens.
function(biglib_join target output)
	cmake_parse_arguments(PARSE_ARGV 2 arg "" "" "CHECK")
	get_filename_component(dir ${output} DIRECTORY)
	file(MAKE_DIRECTORY ${dir})
	add_custom_command(OUTPUT ${output}
		COMMAND ${BLITZLIB} join ${output} ${arg_UNPARSED_ARGUMENTS}
		COMMAND ${BLITZLIB} numbers ${output} ${arg_CHECK}
		DEPENDS ${arg_UNPARSED_ARGUMENTS} ${arg_CHECK} ${BLITZLIB} host_tools
		COMMENT "BigLib ${output}"
		VERBATIM)
	add_custom_target(${target} ALL DEPENDS ${output})
endfunction()
