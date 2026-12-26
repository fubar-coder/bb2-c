# The toolchain the build needs: m68k-amigaos-gcc 16.2-rc29 or later.
#   version  the first line of `CC --version` names the version in the
#            AmigaDev form `(AmigaDev X.Y[.Z][-rcN])`; rc29 prints
#              m68k-amigaos-gcc (AmigaDev 16.2-rc29) 16.2.1b 20261010182711
#            It is read as the SemVer version X.Y.Z[-rc.N] (a missing Z
#            is 0) and compared with the minimum (amiga_toolchain_min,
#            16.2.0-rc.29) by SemVer precedence: the core X.Y.Z as
#            numbers first; with an equal core, the version without
#            -rcN ranks above every rc, and rc numbers compare as
#            numbers.  So 16.2-rc29, 16.2-rc100, 16.2, 16.2.1, 16.3-rc1
#            and 17.0 are accepted, 16.2-rc28 and 16.1 refused.  A line in
#            any other form (another gcc build) is refused too, the line
#            quoted.  The build relies on rc29's libgcc: the integer
#            helpers with register arguments (`@__mulsi3`,
#            `@__udivmodsi4`, `d0a0@__divdi3` ...).
# Then the checks of what the build relies on, by behaviour; a toolchain
# of the right version that fails one is refused with the check's name:
#   saveds   __saveds loads a4 (jsr ___restore_a4).  An older gcc
#            (AmigaPorts/gcc#141) accepts __saveds and generates nothing:
#            a function entered with someone else's a4 then reads its data
#            through the caller's a4, without a warning.  The glue relies
#            on it.
#   varargs  the NDK's varargs wrappers (inline/X.h, __X_va) are static
#            inline: a file that calls none of them, compiled with
#            -fno-toplevel-reorder like the libraries, holds none.  With
#            an older NDK every library would carry the wrappers of every
#            NDK header it includes (docs/libs/cmdlibs-port.md, "OS calls
#            with a parameter in a3, a4 or a5").
#   icf      an __entrypoint routine is not folded with a function of the
#            same body (identical code folding): the plain function keeps
#            its own code instead of becoming a jump to the routine, which
#            saves none of the registers the plain function owes its
#            caller.  BLITZ_ENTRYPOINT (libs/include/blitzlib.h) relies
#            on it.
#   far      __far on an object of a struct type defined before is taken
#            without a warning: the object is in .bssfar and addressed
#            absolutely.  An older gcc (AmigaPorts/m68k-amigaos-gcc#474)
#            does the same but warns "ignoring attributes applied to
#            struct ... after definition" (-Wattributes).  TED's scdata
#            (programs/ted/src/screen.h) relies on it.
#   include(): amiga_check_toolchain(CC DIR) - the version of CC, then
#     DIR/saveds.c, DIR/varargs.c, DIR/icf.c and DIR/far.c compiled;
#     FATAL_ERROR naming the first check that fails
#   cmake -DCHECK=version -DVERSION_LINE=LINE -P check-toolchain.cmake
#     the version check on LINE (the tests toolchain_version_*)
#   cmake -DCC=... -DCHECK=saveds|varargs|icf|far -DSRC=... -P check-toolchain.cmake
#     one check on SRC (the tests with broken input: toolchain_*_broken)

# the minimum, a SemVer version X.Y.Z or X.Y.Z-rc.N
set(amiga_toolchain_min "16.2.0-rc.29")

# amiga_check_toolchain_version(LINE): LINE is the first line of the
# compiler's --version; FATAL_ERROR unless it names amiga_toolchain_min or
# a later version
function(amiga_check_toolchain_version line)
	string(REGEX MATCH "^([0-9]+\\.[0-9]+\\.[0-9]+)(-rc\\.([0-9]+))?$" _ "${amiga_toolchain_min}")
	set(min_core "${CMAKE_MATCH_1}")
	set(min_rc "${CMAKE_MATCH_3}")
	# the minimum as the AmigaDev line names it: 16.2-rc29
	string(REGEX REPLACE "\\.0$" "" min_name "${min_core}")
	if(NOT min_rc STREQUAL "")
		string(APPEND min_name "-rc${min_rc}")
	endif()
	set(need "m68k-amigaos-gcc ${min_name} or later is needed")
	if(NOT line MATCHES "\\(AmigaDev ([0-9]+)\\.([0-9]+)(\\.([0-9]+))?(-rc([0-9]+))?\\)")
		message(FATAL_ERROR "the compiler's --version is not in the form of "
			"m68k-amigaos-gcc (AmigaDev X.Y[.Z][-rcN]) (\"${line}\"); ${need}")
	endif()
	set(name "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}${CMAKE_MATCH_3}${CMAKE_MATCH_5}")
	set(core "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.0")
	if(NOT CMAKE_MATCH_4 STREQUAL "")
		set(core "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_4}")
	endif()
	set(rc "${CMAKE_MATCH_6}")
	# SemVer precedence: the core first; with an equal core no pre-release
	# ranks above any, and rc numbers compare as numbers
	if(core VERSION_GREATER min_core)
		return()
	elseif(core VERSION_EQUAL min_core)
		if(rc STREQUAL "" OR (NOT min_rc STREQUAL "" AND rc GREATER_EQUAL min_rc))
			return()
		endif()
	endif()
	message(FATAL_ERROR "the compiler is ${name} (--version: \"${line}\"); ${need}")
endfunction()

function(amiga_check_toolchain_one cc check src)
	if(check STREQUAL "saveds")
		set(flags -fbaserel)
	elseif(check STREQUAL "varargs")
		set(flags -fno-toplevel-reorder)
	elseif(check STREQUAL "icf")
		set(flags)
	elseif(check STREQUAL "far")
		set(flags -fbaserel)
	else()
		message(FATAL_ERROR "check-toolchain.cmake: CHECK saveds, varargs, icf or far, not ${check}")
	endif()
	execute_process(COMMAND ${cc} -m68000 -noixemul -Os ${flags} -S -o - ${src}
		OUTPUT_VARIABLE asm ERROR_VARIABLE err RESULT_VARIABLE rc)
	if(NOT rc EQUAL 0)
		message(FATAL_ERROR "${cc}: cannot compile ${src}: ${err}")
	endif()
	# the version check comes first: a toolchain that fails here is new
	# enough but lacks what the build relies on
	set(need "the build relies on it")
	if(check STREQUAL "saveds")
		if(NOT asm MATCHES "jsr[ \t]+___restore_a4")
			message(FATAL_ERROR "${cc}: __saveds does not load a4 (no jsr ___restore_a4 "
				"in ${src}); ${need}")
		endif()
	elseif(check STREQUAL "far")
		# no diagnostic at all; fs in .bssfar, read as _fs+16 (absolute), not
		# through a4
		if(err MATCHES "warning")
			string(STRIP "${err}" err)
			message(FATAL_ERROR "${cc}: __far on an object of a struct type defined before "
				"gives a warning (${src}: ${err}); ${need}")
		endif()
		if(NOT asm MATCHES "\\.section[ \t]+\\.bssfar[^\n]*\n[^_]*_fs:"
				OR NOT asm MATCHES "[ \t,]_fs\\+16[,\n]")
			message(FATAL_ERROR "${cc}: __far on an object of a struct type defined before "
				"does not put it into .bssfar, addressed absolutely (${src}); ${need}")
		endif()
	elseif(check STREQUAL "icf")
		# the code of plain_c up to its rts must be its own: the call of ext
		string(FIND "${asm}" "\n_plain_c:" i)
		set(body)
		if(i GREATER_EQUAL 0)
			string(SUBSTRING "${asm}" ${i} -1 body)
			string(FIND "${body}" "\trts" j)
			if(j GREATER_EQUAL 0)
				string(SUBSTRING "${body}" 0 ${j} body)
			endif()
		endif()
		if(NOT body MATCHES "_ext[^A-Za-z0-9_]")
			string(STRIP "${body}" body)
			message(FATAL_ERROR "${cc}: an __entrypoint routine is folded with a function "
				"of the same body (${src}: ${body}); ${need}")
		endif()
	else()
		string(REGEX MATCHALL "\n___[A-Za-z0-9_]+_va:" labels "${asm}")
		if(labels)
			list(TRANSFORM labels REPLACE "^\n(.*):$" "\\1")
			list(JOIN labels " " labels)
			message(FATAL_ERROR "${cc}: unused NDK varargs wrappers are emitted "
				"(${src}: ${labels}): they are not static inline; ${need}")
		endif()
	endif()
endfunction()

function(amiga_check_toolchain cc dir)
	execute_process(COMMAND ${cc} --version OUTPUT_VARIABLE out ERROR_VARIABLE err
		RESULT_VARIABLE rc)
	if(NOT rc EQUAL 0)
		message(FATAL_ERROR "${cc} --version failed: ${err}")
	endif()
	string(REGEX MATCH "^[^\n]*" line "${out}")
	amiga_check_toolchain_version("${line}")
	foreach(check saveds varargs icf far)
		amiga_check_toolchain_one(${cc} ${check} ${dir}/${check}.c)
	endforeach()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
	if(CHECK STREQUAL "version")
		amiga_check_toolchain_version("${VERSION_LINE}")
	else()
		amiga_check_toolchain_one(${CC} ${CHECK} ${SRC})
	endif()
endif()
