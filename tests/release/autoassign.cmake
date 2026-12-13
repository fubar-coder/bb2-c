# autoassign.cmake - the launcher blitz2 assigns Blitz2: to its own
# directory when Blitz2: is missing (#1376, an extension of the port;
# tests/release/CMakeLists.txt, tests/README.md "Release checks").  The
# work disk of the target release-packages in DF0: (a read-only copy whose
# SHA-256 is checked after the session), no Blitz2: at the start.
#
#   cmake -DMACHINE=a500|a1200 -DAMIGA_RUN=... -DMEMDRV=... -DRELEASE_DIR=DIR
#         -DVERSION=V -DWORK=DIR [-DTIMEOUT=SEC] [-DBROKEN=preassigned]
#         [-DREPORT=FILE] -P autoassign.cmake
#
# The cases, in this order, each up to the editor's version requester and
# its idle main window (memdrv, tests/memory), then QUIT; the assigns are
# listed after each and Blitz2: removed:
#   cli       "Run >NIL: BB2C:blitz2" in a CLI: Blitz2: is assigned to
#             BB2C: (on 1.3 from the command name's directory, by C:Assign)
#   path      a1200: "Run >NIL: blitz2" in TEST:, found through the path
#             (Path BB2C: ADD): Blitz2: is assigned to BB2C: (GetProgramDir)
#   wb        the icon of BB2C:blitz2 opened as Workbench opens a tool
#             (memdrv's step wbrun): Blitz2: is assigned to BB2C: (the
#             WBStartup message's lock)
#   existing  Blitz2: assigned to the empty drawer TEST:empty, then
#             BB2C:blitz2: the console names Blitz2:ted, no hint, Blitz2:
#             stays assigned to TEST:empty
#   hint      a500: "blitz2" in TEST: found through the path on 1.3 (no
#             directory known): the console names Blitz2:ted and gives the
#             hint, no Blitz2: is made
# BROKEN=preassigned (the twin): Blitz2: is assigned to TEST:empty before
# the cases (cli, path, wb and hint must fail; the first requester is not
# reached, memdrv ends there).
# Exit 77 (skipped) when the emulator cannot start.
foreach(v MACHINE AMIGA_RUN MEMDRV RELEASE_DIR VERSION WORK)
	if(NOT ${v})
		message(FATAL_ERROR "autoassign: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 600)
endif()
set(work_adf ${RELEASE_DIR}/bb2c-${VERSION}.adf)
if(NOT EXISTS ${work_adf})
	message(FATAL_ERROR "autoassign: ${work_adf} missing: build the target release-packages first "
		"(cmake --build --preset amiga --target release-packages)")
endif()

file(REMOVE_RECURSE ${WORK})
set(test ${WORK}/test)
file(MAKE_DIRECTORY ${test}/empty)
file(COPY_FILE ${work_adf} ${WORK}/work.adf)
file(CHMOD ${WORK}/work.adf PERMISSIONS OWNER_READ GROUP_READ WORLD_READ)
file(SHA256 ${WORK}/work.adf sum_work)
file(COPY_FILE ${MEMDRV} ${test}/memdrv)

# memdrv's steps: a case started, the editor to its idle main window, QUIT,
# the assigns into TEST:CASE.txt, Blitz2: removed
set(quit "req main menu 0 9")
macro(listed name)
	string(APPEND steps " run \"Assign >TEST:${name}.txt\" run \"Assign Blitz2:\"")
endmacro()
set(steps "run \"Run >NIL: BB2C:blitz2\" ${quit} delay 150")
listed(cli)
set(cases cli)
if(MACHINE STREQUAL "a1200")
	string(APPEND steps " run \"Run >NIL: blitz2\" ${quit} delay 150")
	listed(path)
	list(APPEND cases path)
endif()
string(APPEND steps " wbrun BB2C:blitz2 - ${quit} wbdone 120")
listed(wb)
list(APPEND cases wb)
file(WRITE ${test}/steps "${steps}\n")

set(pre "")
if(BROKEN STREQUAL "preassigned")
	set(pre "Assign Blitz2: TEST:empty\n")
elseif(BROKEN)
	message(FATAL_ERROR "autoassign: unknown BROKEN ${BROKEN}")
endif()
# the session script in the syntax of AmigaDOS 1.3 (the redirection right
# behind the command name)
string(CONCAT script "FailAt 21\nStack 8000\nAssign >TEST:before.txt\nPath BB2C: ADD\nCd TEST:\n"
	"${pre}TEST:memdrv TEST:drv.log @TEST:steps\nAssign Blitz2:\n"
	"Assign Blitz2: TEST:empty\nBB2C:blitz2 >TEST:existing-out.txt\nAssign >TEST:existing.txt\n"
	"Assign Blitz2:\n")
if(MACHINE STREQUAL "a500")
	string(APPEND script "${pre}blitz2 >TEST:hint-out.txt\nAssign >TEST:hint.txt\n")
endif()
string(APPEND script "Echo >TEST:end \"end\"\n")
file(WRITE ${WORK}/run.script "${script}")

execute_process(COMMAND ${AMIGA_RUN} --machine ${MACHINE} --cold --set floppy0=${WORK}/work.adf
		--set nr_floppies=1 --timeout ${TIMEOUT} --dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc OUTPUT_VARIABLE run_out ERROR_VARIABLE run_out)
if(rc EQUAL 77)
	message("autoassign: the emulator cannot start: ${run_out}")
	cmake_language(EXIT 77)
endif()

set(problems)
if(rc OR NOT EXISTS ${test}/end)
	list(APPEND problems "the session did not end within ${TIMEOUT} s (amiga_run exit ${rc})")
endif()
file(SHA256 ${WORK}/work.adf sum)
if(NOT sum STREQUAL sum_work)
	list(APPEND problems "the work disk was changed")
endif()

# the text of TEST:NAME (empty when missing), Return-less
function(read_test name var)
	set(t "")
	if(EXISTS ${test}/${name})
		file(READ ${test}/${name} t)
		string(REPLACE "\r" "" t "${t}")
	endif()
	set(${var} "${t}" PARENT_SCOPE)
endfunction()
# the directory Blitz2: is assigned to in an assign list ("" when none)
function(blitz2_target name var)
	read_test(${name} t)
	set(target "")
	if(t MATCHES "(^|\n)Blitz2[ \t]+([^\n]*)")
		string(STRIP "${CMAKE_MATCH_2}" target)
	endif()
	set(${var} "${target}" PARENT_SCOPE)
endfunction()

blitz2_target(before.txt b)
if(NOT EXISTS ${test}/before.txt)
	list(APPEND problems "no assign list before the cases")
elseif(b)
	list(APPEND problems "Blitz2: is assigned before the cases (to ${b})")
endif()
read_test(drv.log log)
string(REGEX MATCHALL "FAIL [^\n]*" fails "${log}")
foreach(f IN LISTS fails)
	list(APPEND problems "memdrv: ${f}")
endforeach()
foreach(c IN LISTS cases)
	blitz2_target(${c}.txt t)
	if(NOT t STREQUAL "BB2C:")
		list(APPEND problems "the start ${c}: Blitz2: is not assigned to BB2C: (\"${t}\")")
	endif()
endforeach()

read_test(existing-out.txt out)
blitz2_target(existing.txt t)
if(NOT out STREQUAL "blitz2: cannot load Blitz2:ted\n")
	list(APPEND problems "the start existing: the console says \"${out}\"")
endif()
if(NOT t MATCHES "^TEST:empty$|:empty$")
	list(APPEND problems "the start existing: Blitz2: was changed to \"${t}\"")
endif()
if(MACHINE STREQUAL "a500")
	read_test(hint-out.txt out)
	blitz2_target(hint.txt t)
	set(want "blitz2: cannot load Blitz2:ted\nblitz2: Assign Blitz2: to the drawer of blitz2\n")
	if(NOT out STREQUAL want)
		list(APPEND problems "the start hint: the console says \"${out}\", no hint")
	endif()
	if(t AND NOT BROKEN)
		list(APPEND problems "the start hint: Blitz2: was assigned to \"${t}\"")
	endif()
endif()

set(report "autoassign on ${MACHINE} ${BROKEN}\n")
if(problems)
	string(REPLACE ";" "\n  " p "${problems}")
	string(APPEND report "FAILED:\n  ${p}\n")
else()
	string(APPEND report "passed\n")
endif()
if(REPORT)
	file(WRITE ${REPORT} "${report}")
endif()
message("${report}")
if(problems)
	message(FATAL_ERROR "autoassign on ${MACHINE}: ${p}\n(the session's files: ${WORK})")
endif()
