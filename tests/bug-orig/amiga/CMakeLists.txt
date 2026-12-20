# m68k helpers of the bug-orig tests
#   inject   runs the compiler or a program with faults injected (pass file
#            keys wrap=, runwrap=), counts what it leaves, gives it input
#   wbrun    starts a program like the Workbench (wrap=, runwrap=)
#   bugorig_userlib.obj   a Blitz library for blitz2:userlibs (file=)
#   bugorig_a4d0lib.obj   a Blitz library with calls that take a parameter in a4
add_executable(inject inject.c)
target_compile_options(inject PRIVATE -Wall -Wno-pointer-sign)
own_warnings(inject)
set_target_properties(inject PROPERTIES SUFFIX "")
# its patches run from a block of memory that is never freed (patchblock.h of tests/corpus)
set_source_files_properties(inject.c PROPERTIES
	OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../../corpus/amiga/patchblock.h;${CMAKE_CURRENT_SOURCE_DIR}/../../corpus/amiga/ctxwrite.h")
# injectdirect: inject with the old alert handlers (a DOS call in the context
# of the task that raises the alert, no writer), the broken input of the test
# inject_alert_stray_broken (ctxwrite.h)
add_executable(injectdirect inject.c)
target_compile_definitions(injectdirect PRIVATE CW_DIRECT)
target_compile_options(injectdirect PRIVATE -Wall -Wno-pointer-sign)
own_warnings(injectdirect)
set_target_properties(injectdirect PROPERTIES SUFFIX "")
# wbrun's dosopen patches run from a block that is never freed (patchblock.h)
set_source_files_properties(wbrun.c PROPERTIES
	OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../../corpus/amiga/patchblock.h)
add_executable(wbrun wbrun.c)
target_compile_options(wbrun PRIVATE -Wall -Wno-pointer-sign)
own_warnings(wbrun)
set_target_properties(wbrun PROPERTIES SUFFIX "")
#   memfill  prints what fresh memory holds (self test of inject fill=)
add_executable(memfill memfill.c)
target_compile_options(memfill PRIVATE -Wall -Wno-pointer-sign)
own_warnings(memfill)
set_target_properties(memfill PROPERTIES SUFFIX "")
#   memwrite writes one byte behind a fresh block (self test of inject pad=SIZE, guard=SIZE)
add_executable(memwrite memwrite.c)
target_compile_options(memwrite PRIVATE -Wall -Wno-pointer-sign)
own_warnings(memwrite)
set_target_properties(memwrite PROPERTIES SUFFIX "")
#   memfreeother allocates blocks that a helper process frees (self test of inject track)
add_executable(memfreeother memfreeother.c)
target_compile_options(memfreeother PRIVATE -Wall -Wno-pointer-sign)
own_warnings(memfreeother)
set_target_properties(memfreeother PROPERTIES SUFFIX "")
#   dsdays   prints what DateStamp gives (self test of inject datestamp=)
add_executable(dsdays dsdays.c)
target_compile_options(dsdays PRIVATE -Wall -Wno-pointer-sign)
own_warnings(dsdays)
set_target_properties(dsdays PROPERTIES SUFFIX "")
#   winopen  opens windows and says which failed (self test of inject openwindowfail=)
add_executable(winopen winopen.c)
target_compile_options(winopen PRIVATE -Wall -Wno-pointer-sign)
own_warnings(winopen)
set_target_properties(winopen PROPERTIES SUFFIX "")
#   segwrite writes behind its own hunk (self test of inject guardseg); no C
#            startup, its entry is the first code of the hunk
add_executable(segwrite segwrite.c)
target_compile_options(segwrite PRIVATE -Wall -Wno-pointer-sign -ffreestanding -fno-builtin
	-fno-tree-loop-distribute-patterns -fno-toplevel-reorder -fomit-frame-pointer)
own_warnings(segwrite)
target_link_options(segwrite PRIVATE -nostartfiles -nostdlib)
set_target_properties(segwrite PROPERTIES SUFFIX "")
#   wbrunt   wbrun with a default timeout of 5 s (launcher= of a test: every program is started
#            the Workbench way)
add_executable(wbrunt wbrun.c)
target_compile_definitions(wbrunt PRIVATE WBRUN_DEFAULT_TIMEOUT=5)
target_compile_options(wbrunt PRIVATE -Wall -Wno-pointer-sign)
own_warnings(wbrunt)
set_target_properties(wbrunt PROPERTIES SUFFIX "")
#   wbtool   takes the WBStartup message and replies late or never (self test of wbrun
#            timeout=); no C startup
add_executable(wbtool wbtool.c)
target_compile_options(wbtool PRIVATE -Wall -Wno-pointer-sign -ffreestanding -fno-builtin
	-fno-toplevel-reorder -fomit-frame-pointer)
own_warnings(wbtool)
target_link_options(wbtool PRIVATE -nostartfiles -nostdlib)
set_target_properties(wbtool PROPERTIES SUFFIX "")
blitz_library(bugorig_userlib userlib.c)
blitz_library(bugorig_a4d0lib a4d0lib.c)
