# The toolchain the build needs: m68k-amigaos-gcc 16.2-rc28 or later,
# checked by what the build relies on, not by the version string:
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
#   include(): amiga_check_toolchain(CC DIR) - compiles DIR/saveds.c,
#     DIR/varargs.c, DIR/icf.c and DIR/far.c; FATAL_ERROR naming the first
#     check that fails
#   cmake -DCC=... -DCHECK=saveds|varargs|icf|far -DSRC=... -P check-toolchain.cmake
#     one check on SRC (the tests with broken input: toolchain_*_broken)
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
	set(need "m68k-amigaos-gcc 16.2-rc28 or later is needed")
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
	foreach(check saveds varargs icf far)
		amiga_check_toolchain_one(${cc} ${check} ${dir}/${check}.c)
	endforeach()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
	amiga_check_toolchain_one(${CC} ${CHECK} ${SRC})
endif()
