# blitz2:acidlibs - the command libraries, one C file each (NAME.c ->
# NAME.obj), joined in the order of the original file (blitz2.s loads the
# libraries in file order).
set(ACIDLIBS_ORDER
	animlib arexxlib audiolib banklib asllib gtlib bblitlib bitmaplib
	blitlib blitzcoplib blitzkeyslib blitzoslib brexxlib cliargslib collslib
	crunchlib displaylib datelib dhandlerlib editlib environlib fadelib
	fileiolib fontlib freqlib gadgetslib gameiolib iffiolib iffmakelib
	ilbmifflib inputoutputlib intuifontlib linklistlib mathtranslib medlib
	palettelib scrolllib memacclib menuslib mouselib polylib printlib
	qblitlib rawkeylib screenslib seriallib shapeslib shapetrixlib 2dlib
	sortlib speaklib spriteslib stencillib stringfunclib trackerlib utillib
	vallib windowslib arrayslib chipbaselib clrlib datalib debuglib
	errtraplib exitslib ffplib floatquicklib intlib ldivlib lmullib
	maxlenlib maxslib memlib modlib rundebuglib runerrlib staticslib
	strcomplib strings1lib strings2lib switchlib varslib wbstartuplib
	literallib bb2mullib)

# the variants without literallib (#1018): the RWE ones keep RIDosLib as
# library 33, which the default variant gives literallib
set(ACIDLIBS_WITHOUT_LITERAL rwe-1999 rwe-1999-eval rwe-1999-ahi)

# the libraries built with the optimisation profile speed instead of size
# (blitz_library OPTIMIZE, cmake/BlitzLibrary.cmake), in every variant:
# the ones that gain at least 5% in their own blocks of a benchmark on a
# cycle-exact 68000 (String$ x2.0, CopyBitMap x1.33, Sort and Val about
# x1.06); and the players that run once per frame, medlib (PlayMed 630
# cycles less per frame, for 776 bytes) and trackerlib (the PlayModule
# interrupt 110 less per frame, for 212 bytes).  Not here: strcomplib
# (13% slower), printlib (Str$ 3% faster for 13% more code, in nearly
# every program), strings1lib and strings2lib (their copy loop,
# BL_STRCOPY, is shaped for -Os: at -O2 GCC adds register copies to it,
# r$=a$ 78 and Chr$ 63 cycles slower, tests/perf)
set(ACIDLIBS_SPEED bitmaplib medlib sortlib stringfunclib trackerlib vallib)
foreach(name ${ACIDLIBS_SPEED})
	if(NOT name IN_LIST ACIDLIBS_ORDER)
		message(FATAL_ERROR "ACIDLIBS_SPEED: ${name} is not in ACIDLIBS_ORDER")
	endif()
endforeach()

# the libraries whose C functions take their first three integer and
# pointer arguments in registers (-mregparm=3: d0-d2, a0-a2) instead of
# the two of every library (-mregparm=2, cmake/BlitzLibrary.cmake): the
# players, whose per-frame code is a chain of calls with structure
# pointers (measured against the stack, tests/perf: PlayMed 12018 ->
# 11584 cycles per call, medlib 348 bytes smaller; the PlayModule
# interrupt 3092 -> about 2720 per frame, trackerlib 88 bytes smaller).
# -mregparm=4 passes a fourth pointer in a3, the Blitz string pointer
# (wrong code); with inlining (-finline-functions) PlayMed 220 cycles less
# for 712 more bytes, the interrupt no faster: not taken.  Only for
# libraries whose entries are BLITZ_ROUTINE (every argument in its BL_REG
# register) or take nothing and that call no libgcc
set(ACIDLIBS_REGPARM medlib trackerlib)

file(GLOB sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
foreach(src ${sources})
	get_filename_component(name ${src} NAME_WE)
	if(NOT name IN_LIST ACIDLIBS_ORDER)
		message(FATAL_ERROR "libs/acidlibs/${name}.c is not in ACIDLIBS_ORDER")
	endif()
endforeach()

# the libraries and acidlibs of a variant (VARIANT: its directory, with
# its libnums.h): target names PREFIX + name ("" for the default variant)
function(acidlibs_build prefix variant output)
	set(objs)
	get_filename_component(vname ${variant} NAME)
	foreach(name ${ACIDLIBS_ORDER})
		if(name STREQUAL "literallib" AND vname IN_LIST ACIDLIBS_WITHOUT_LITERAL)
			continue()
		endif()
		if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}.c)
			message(FATAL_ERROR "acidlibs: no ${name}.c")
		endif()
		# a variant's library files in variants/ (not next to the default
		# ones: libs_emulator takes every NAME.obj of this directory)
		set(obj ${CMAKE_CURRENT_BINARY_DIR}/${name}.obj)
		if(prefix)
			set(obj ${CMAKE_CURRENT_BINARY_DIR}/variants/${prefix}${name}.obj)
		endif()
		# the default variant's: checked against the command reference
		set(cmdref CMDREF acidlibs/${name})
		# literallib names characters, it has no commands: no page of the
		# command reference (#1018)
		if(prefix OR NOT BLITZ_DEFAULT_VARIANT STREQUAL CMDREF_VARIANT
				OR name STREQUAL "literallib")
			set(cmdref)
		endif()
		set(optimize)
		if(name IN_LIST ACIDLIBS_SPEED)
			set(optimize OPTIMIZE speed)
		endif()
		blitz_library(${prefix}${name} VARIANT ${variant} OBJ ${obj} ${cmdref} ${optimize} ${name}.c)
		if(name IN_LIST ACIDLIBS_REGPARM)
			target_compile_options(${prefix}${name} PRIVATE -mregparm=3)
		endif()
		list(APPEND objs ${obj})
	endforeach()

	# freqlib: the file requester core shared with TED, compiled here with
	# the library options; filereq_env.h (this directory) is its environment
	target_sources(${prefix}freqlib PRIVATE ${FILEREQ_DIR}/filereq_core.c)
	target_include_directories(${prefix}freqlib PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FILEREQ_DIR})

	biglib_join(${prefix}acidlibs ${output} ${objs})
endfunction()

acidlibs_build("" ${BLITZ_DEFAULT_VARIANT_DIR} ${BLITZ2_DIR}/acidlibs)
foreach(build IN LISTS BLITZ_VARIANT_BUILDS)
	string(REPLACE "|" ";" build "${build}")
	list(GET build 0 dir)
	list(GET build 1 out)
	get_filename_component(v ${dir} NAME)
	acidlibs_build(${v}- ${dir} ${out}/acidlibs)
endforeach()

# asm checks: the routines that stay assembler, compared with the original
# libraries of the CD (BLITZ2/ACIDLIBS, by library number) instruction by
# instruction (refcheck asm, tools/refcheck, with the toolchain's objdump; skipped without
# the CD).  wbstartuplib, intlib and switchlib are C (intlib's only
# assembler is the `Dc $a001` prefixes, checked by declarations_acidlibs),
# so only runerrlib, debuglib, dhandlerlib and memacclib have routines
# here.  debuglib's
# handleflags state machine (and executestate behind it) is left out: it
# is being rewritten in C.
# Arguments NAME:ORIGADDR:CSYMBOL:COUNT; routines without a global symbol of
# their own are given as an offset from the nearest one (CSYMBOL SYM+HEX,
# HEX may be negative), taken from the original's layout.
# Only routines still equal to the original are listed: a fix of an
# original bug that changes a listed routine removes its argument from the
# list in the same commit (and names it in the commit message); there is
# no list of intended differences for instructions.  Label originals
# (preset originals, not all): a committed dump of the routines would be a
# copy of the CD's code, so the comparison needs the CD itself.
function(asm_check lib libnum)
	add_test(NAME asmcmp_${lib}
		COMMAND ${REFCHECK} asm ${CMAKE_OBJDUMP}
			${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2/ACIDLIBS ${libnum}
			${CMAKE_CURRENT_BINARY_DIR}/${lib}.linked ${ARGN})
	set_tests_properties(asmcmp_${lib} PROPERTIES SKIP_RETURN_CODE 77 LABELS originals)
endfunction()

# runerrlib: checks on a7 / the caller's stack / the N flag, the trap
# handler, the error chain (overerr..currenterr, arrerr-$28 = overerr)
asm_check(runerrlib 65500
	finalscheck:604:finalscheck:3
	stackchk:6d6:stackchk:5
	retchk:6ea:retchk:5
	nextchkw:6fe:nextchkw:3
	nextchkl:70a:nextchkl:3
	casechkw:716:casechkw:3
	casechkl:722:casechkl:3
	bmodechk:6ca:bmodechk:2
	amodechk:6d0:amodechk:2
	trapper:748:trapper:13
	errchain:59c:arrerr+-28:26)

# debuglib: trap handlers, default handlers, evaluate/execute (up to the
# TRAP #15 parameter block), dirdone/touser2, output jump table, docall.
#   mytrap1: only the handler itself (up to its RTE), not touser /
#            handleflags / executestate
#   evaluate = astring+$11E (astring 272, "Print " 8, dirmode 2, oldouth 4)
#   dirdone  = doutx-$5A
asm_check(debuglib 64060
	handlers_:4fc:statehandler_:7
	mytrap4:50e:mytrap4:23
	mytrap5:55a:mytrap5:16
	mytrap2:5cc:mytrap2:15
	mytrap3:602:mytrap3:2
	mytrap1:60a:mytrap1:16
	mytrap0:7ec:mytrap0:30
	evaluate:98c:astring+11e:29
	dirdone:a10:doutx+-5a:21
	douttab:a6c:douthandler+-8:2
	docall:bd2:debuglib_docall:3)

# dhandlerlib: all code is assembler (the process segment template
# mystart with off_1/off_2, the ltable stubs, init/finit, the VBlank
# server check_c).  Only _dhandlerlib_codeinit/_dhandlerlib_codefinit
# are global:
#   mystart code = codeinit-$94, l0 = codeinit-$4e, check_c = codeinit+$aa
#   codefinit includes the trailing MOVEQ #0,d0:RTS (program end)
#   codeinit: the fix of #409 puts the cache flush (7 instructions, $1A
#   bytes) between the patch of the copy and CreateProc: the part in
#   front of it (19 instructions) and the part behind it (16, from the
#   original's $184 = codeinit+$54) are compared, the flush is not
asm_check(dhandlerlib 1
	mystart:9c:dhandlerlib_codeinit+-94:7
	ltable_stubs:e2:dhandlerlib_codeinit+-4e:19
	codeinit:130:dhandlerlib_codeinit:19
	codeinit_proc:184:dhandlerlib_codeinit+6e:16
	check_c:1c0:dhandlerlib_codeinit+aa:18
	codefinit:20a:dhandlerlib_codefinit:21)

# memacclib: Call (JMP with every register passed through).  The inline
# routines of mathtranslib (and the first bytes of its ^ routine, #1189)
# are compared byte by byte in the emulator tests (still in bb2:
# systest_cmdlibs).
asm_check(memacclib 180
	docall:186:memacclib_docall:2)

# bb2mullib (#1036): QMulBB2 and LMulBB2 are the original lmullib's
# quickmult and longmult (lmullib 64835 on the CD; its longmult at $5E,
# quickmult at $9C), instruction for instruction
asm_check(bb2mullib 64835
	lmulbb2:5e:lmulbb2:26
	qmulbb2:9c:qmulbb2:31)
