# emulator.cmake - the release checks in Amiberry (change first-release,
# spec testing/release-checks; tests/release/CMakeLists.txt, tests/README.md
# "Release checks").  The packages of the target release-packages: the work
# disk in DF0:, the Extras disk in DF1: (copies, read-only host files, so
# that nothing is written to a floppy; their SHA-256 is checked after the
# session), Blitz2: assigned to BB2C:.
#
#   cmake -DMODE=start|install -DMACHINE=a500|a1200 -DAMIGA_RUN=... -DMEMDRV=...
#         -DHDFTOOL=... -DRELEASE_DIR=DIR -DVERSION=V -DWORK=DIR [-DHELLO=hello.bb2]
#         [-DTIMEOUT=SEC] [-DLIMIT_START=SEC] [-DLIMIT_COMPILE=SEC]
#         [-DSET=KEY=VALUE,...] [-DBROKEN=noacidlibs|nodefaultdbug|nosearch]
#         [-DREPORT=FILE] -P emulator.cmake
#
# start (tasks 4.1, 4.2, 4.6): memdrv (tests/memory) starts Blitz2:blitz2,
#   answers the version requester, types a three-line program that writes
#   "BB2C release" to TEST:out.txt, saves it to TEST:, COMPILE AND RUN (with
#   runtime error checking on, the default, defaultdbug is loaded at this
#   compile from the work disk and shows "End of Program" in its window
#   "Blitz Debugger" when the program ends; its END gadget closes it);
#   types a program with a runtime error (an array index out of range),
#   saves it, COMPILE AND RUN with runtime error checking on (the default):
#   the window "Blitz Debugger" of defaultdbug, loaded from the work disk at
#   that compile, must open; its END gadget ends the program; QUIT.  Then
#   BB2C-Extras:blitz2-compiler compiles TEST:hello.bb2 (NPrint "BB2C
#   release") into TEST:hello, which must print its line.  Time limits
#   (design D10): the start to the idle editor LIMIT_START (145 s), each
#   COMPILE AND RUN LIMIT_COMPILE (200 s), the session TIMEOUT (400 s).
# install (task 4.4): S: assigned to TEST:s with a copy of the startup
#   files, Install run twice from BB2C: into TEST:Blitz2; the drawer must
#   hold the work disk's files and blitz2-compiler; on 2.0 and later
#   S:User-Startup holds exactly one "Assign Blitz2:" line, on 1.3 the line
#   is printed (to the console: the test checks that Version exec.library
#   36, Install's test, takes that branch) and S:Startup-Sequence is
#   unchanged; on the A1200 Version
#   reads "2.10-c1" from the copied blitz2.
# BROKEN: the twins - a work disk without acidlibs (start must fail), one
#   without defaultdbug (no debugger window: start must fail), an Install
#   without its Search (install must fail).  SET: changes of the machine's
#   configuration (the memory measurement of task 4.3); REPORT: the timing
#   and the result as text (into the build directory).
# Exit 77 (skipped) when the emulator cannot start.
foreach(v MODE MACHINE AMIGA_RUN MEMDRV HDFTOOL RELEASE_DIR VERSION WORK)
	if(NOT ${v})
		message(FATAL_ERROR "release: -D${v}=... missing")
	endif()
endforeach()
if(NOT TIMEOUT)
	set(TIMEOUT 400)
endif()
if(NOT LIMIT_START)
	set(LIMIT_START 145)
endif()
if(NOT LIMIT_COMPILE)
	set(LIMIT_COMPILE 200)
endif()

set(work_adf ${RELEASE_DIR}/bb2c-${VERSION}.adf)
set(extras_adf ${RELEASE_DIR}/bb2c-${VERSION}-extras.adf)
foreach(f ${work_adf} ${extras_adf})
	if(NOT EXISTS ${f})
		message(FATAL_ERROR "release: ${f} missing: build the target release-packages first "
			"(cmake --build --preset amiga --target release-packages)")
	endif()
endforeach()

file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/test)
set(test ${WORK}/test)

# the disks: copies, read-only; a broken work disk written by hdftool from
# the staged files
set(stage ${RELEASE_DIR}/stage/work)
function(work_disk out)
	file(GLOB names RELATIVE ${stage} ${stage}/*)
	list(SORT names)
	set(ops --mkdir userlibs)
	foreach(n IN LISTS names)
		if(IS_DIRECTORY ${stage}/${n} OR n IN_LIST ARGN)
			continue()
		endif()
		set(src ${stage}/${n})
		if(n STREQUAL "Install" AND BROKEN STREQUAL "nosearch")
			file(READ ${src} text)
			string(REPLACE "Search >NIL: S:User-Startup \"Assign Blitz2:\"" "Echo >NIL: \"no Search\"" text "${text}")
			file(WRITE ${WORK}/Install.broken "${text}")
			set(src ${WORK}/Install.broken)
		endif()
		list(APPEND ops --put ${n} ${src})
	endforeach()
	execute_process(COMMAND ${HDFTOOL} create --volume BB2C --days 17878 ${out} ${ops}
		RESULT_VARIABLE rc ERROR_VARIABLE err OUTPUT_QUIET)
	if(rc)
		message(FATAL_ERROR "release: the broken work disk: ${err}")
	endif()
endfunction()
if(BROKEN STREQUAL "noacidlibs")
	work_disk(${WORK}/work.adf acidlibs)
elseif(BROKEN STREQUAL "nodefaultdbug")
	work_disk(${WORK}/work.adf defaultdbug)
elseif(BROKEN STREQUAL "nosearch")
	work_disk(${WORK}/work.adf)
else()
	file(COPY_FILE ${work_adf} ${WORK}/work.adf)
endif()
file(COPY_FILE ${extras_adf} ${WORK}/extras.adf)
file(CHMOD ${WORK}/work.adf ${WORK}/extras.adf PERMISSIONS OWNER_READ GROUP_READ WORLD_READ)
file(SHA256 ${WORK}/work.adf sum_work)
file(SHA256 ${WORK}/extras.adf sum_extras)

set(sets --set floppy0=${WORK}/work.adf --set floppy1=${WORK}/extras.adf --set floppy1type=0
	--set nr_floppies=2)
if(SET)
	string(REPLACE "," ";" SET "${SET}")
	foreach(s IN LISTS SET)
		list(APPEND sets --set ${s})
	endforeach()
endif()

set(problems)
set(report "release ${MODE} on ${MACHINE} ${SET} ${BROKEN}\n")

if(MODE STREQUAL "start")
	if(NOT HELLO)
		message(FATAL_ERROR "release: -DHELLO=... missing")
	endif()
	file(COPY_FILE ${MEMDRV} ${test}/memdrv)
	file(COPY_FILE ${HELLO} ${test}/hello.bb2)
	# the end of the first program: defaultdbug's "End of Program" window,
	# closed with END; without the module (the twin) the editor is idle again
	set(first_end " window \"Blitz Debugger\" ${LIMIT_COMPILE} time ran gadget \"Blitz Debugger\" 1 main")
	if(BROKEN STREQUAL "nodefaultdbug")
		set(first_end " cmain time ran")
	endif()
	# the steps of memdrv (tests/memory/memdrv.c): \q a quote, \n Return
	string(CONCAT steps
		"time boot run \"Run >NIL: Blitz2:blitz2\" req main time idle"
		" type \"If WriteFile(0,\\qTEST:out.txt\\q)\\nFileOutput 0:NPrint \\qBB2C release\\q:CloseFile 0\\nEndIf\\n\""
		" menu 0 2 freq typed.bb2 TEST: main time typed"
		" menu 4 0${first_end}"
		" menu 0 0 main type \"Dim a(5)\\ni=10\\na(i)=1\\n\""
		" menu 0 2 freq err.bb2 TEST: main time errtyped"
		" menu 4 0 window \"Blitz Debugger\" ${LIMIT_COMPILE} time debugger"
		" gadget \"Blitz Debugger\" 1 main time back menu 0 9 delay 150 time quit")
	# the steps from a file: AmigaDOS 1.3 takes command lines of at most 255 characters
	file(WRITE ${test}/steps "${steps}\n")
	file(WRITE ${WORK}/run.script "FailAt 21\nStack 8000\nAssign Blitz2: BB2C:\nCd TEST:\n"
		"TEST:memdrv TEST:drv.log @TEST:steps\n"
		"BB2C-Extras:blitz2-compiler >TEST:cc.txt -s TEST:hello.bb2 -e TEST:hello\n"
		"If WARN\n  Echo >TEST:cc.fail \"failed\"\nEndIf\n"
		"TEST:hello >TEST:hello.out\n")
elseif(MODE STREQUAL "install")
	file(COPY_FILE ${MEMDRV} ${test}/memdrv)
	# 1.3: T: in RAM: (Execute writes there; SYS: is read-only)
	string(CONCAT script "FailAt 21\nMakeDir RAM:T\nAssign T: RAM:T\n"
		"MakeDir TEST:s\nCopy SYS:S/Startup-Sequence TEST:s/Startup-Sequence\n"
		"Copy SYS:S/Startup-Sequence TEST:startup-sequence.orig\n")
	if(MACHINE STREQUAL "a500")
		string(APPEND script "Assign S: TEST:s\n")
	else()
		string(APPEND script "Echo >TEST:s/User-Startup \"; S:User-Startup of the test\"\n"
			"Assign S: TEST:s\n")
	endif()
	# each run of Install in a CLI of its own (Run: Quit or an error there
	# does not end the session's script), memdrv waiting for the mark of its
	# end (1.3's scripts have no loop)
	foreach(n 1 2)
		file(WRITE ${test}/wrap${n} "Cd BB2C:\nExecute Install TEST:Blitz2\nEcho >TEST:install${n}.done \"done\"\n")
		string(APPEND script "Run >NIL: Execute TEST:wrap${n}\n"
			"TEST:memdrv TEST:drv.log file TEST:install${n}.done ${TIMEOUT}\n")
	endforeach()
	# the test of the version that Install makes (1.3 or 2.0 and later)
	string(APPEND script "Assign S: SYS:S\nCd TEST:\nVersion >NIL: exec.library 36\n"
		"If WARN\n  Echo >TEST:os13 \"1.3\"\nEndIf\n")
	if(NOT MACHINE STREQUAL "a500")
		string(APPEND script "Version >TEST:version.txt TEST:Blitz2/blitz2\n")
	endif()
	file(WRITE ${WORK}/run.script "${script}")
else()
	message(FATAL_ERROR "release: unknown MODE ${MODE}")
endif()

execute_process(COMMAND ${AMIGA_RUN} --machine ${MACHINE} --cold ${sets} --timeout ${TIMEOUT}
		--dir ${WORK} ${WORK}/run.script
	RESULT_VARIABLE rc OUTPUT_VARIABLE run_out ERROR_VARIABLE run_out)
if(rc EQUAL 77)
	message("release: the emulator cannot start: ${run_out}")
	cmake_language(EXIT 77)
endif()
if(rc)
	list(APPEND problems "the session did not end within ${TIMEOUT} s (amiga_run exit ${rc})")
endif()

# nothing written to a floppy
file(SHA256 ${WORK}/work.adf sum)
if(NOT sum STREQUAL sum_work)
	list(APPEND problems "the work disk was changed")
endif()
file(SHA256 ${WORK}/extras.adf sum)
if(NOT sum STREQUAL sum_extras)
	list(APPEND problems "the Extras disk was changed")
endif()

# FILE holds exactly TEXT (a line)
function(expect_file file text what)
	if(NOT EXISTS ${test}/${file})
		set(problems ${problems} "${what}: no ${file}" PARENT_SCOPE)
		return()
	endif()
	file(READ ${test}/${file} got)
	string(REPLACE "\r" "" got "${got}")
	if(NOT got STREQUAL text)
		set(problems ${problems} "${what}: ${file} holds \"${got}\", not \"${text}\"" PARENT_SCOPE)
	endif()
endfunction()

if(MODE STREQUAL "start")
	set(log "")
	if(EXISTS ${test}/drv.log)
		file(STRINGS ${test}/drv.log log)
	endif()
	set(done FALSE)
	foreach(l IN LISTS log)
		if(l MATCHES "^time ([a-z]+) ([0-9]+)$")
			set(t_${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
		elseif(l MATCHES "^FAIL ")
			list(APPEND problems "memdrv: ${l}")
		elseif(l STREQUAL "done")
			set(done TRUE)
		endif()
	endforeach()
	if(NOT done)
		list(APPEND problems "memdrv did not reach its end (${test}/drv.log)")
	endif()
	# seconds between two time stamps (ticks of 1/50 s) against a limit
	function(span from to limit what)
		if(DEFINED t_${from} AND DEFINED t_${to})
			math(EXPR ds "(${t_${to}} - ${t_${from}}) / 50")
			string(APPEND report "${what}: ${ds} s (limit ${limit} s)\n")
			set(report "${report}" PARENT_SCOPE)
			if(ds GREATER limit)
				set(problems ${problems} "${what}: ${ds} s, more than ${limit} s" PARENT_SCOPE)
			endif()
		endif()
	endfunction()
	span(boot idle ${LIMIT_START} "the start to the idle editor")
	span(typed ran ${LIMIT_COMPILE} "COMPILE AND RUN of the first program")
	span(errtyped debugger ${LIMIT_COMPILE} "COMPILE AND RUN to the debugger window")
	span(boot quit ${TIMEOUT} "the editor session")
	expect_file(out.txt "BB2C release\n" "the program run from the editor")
	if(NOT DEFINED t_debugger)
		list(APPEND problems "no window \"Blitz Debugger\" at the runtime error")
	endif()
	if(EXISTS ${test}/cc.fail)
		file(READ ${test}/cc.txt cc)
		list(APPEND problems "BB2C-Extras:blitz2-compiler failed: ${cc}")
	endif()
	expect_file(hello.out "BB2C release\n" "the program compiled by blitz2-compiler")
else()
	# the drawer: the work disk's files and blitz2-compiler
	file(GLOB want RELATIVE ${stage} ${stage}/*)
	list(APPEND want blitz2-compiler)
	foreach(f IN LISTS want)
		if(IS_DIRECTORY ${stage}/${f})
			if(NOT IS_DIRECTORY ${test}/Blitz2/${f})
				list(APPEND problems "Install: TEST:Blitz2/${f} (a drawer) missing")
			endif()
			continue()
		endif()
		set(ref ${stage}/${f})
		if(f STREQUAL "blitz2-compiler")
			set(ref ${RELEASE_DIR}/stage/extras/${f})
		endif()
		if(NOT EXISTS ${test}/Blitz2/${f})
			list(APPEND problems "Install: TEST:Blitz2/${f} missing")
		elseif(NOT BROKEN STREQUAL "nosearch" OR NOT f STREQUAL "Install")
			file(SHA256 ${test}/Blitz2/${f} a)
			file(SHA256 ${ref} b)
			if(NOT a STREQUAL b)
				list(APPEND problems "Install: TEST:Blitz2/${f} differs from the package's")
			endif()
		endif()
	endforeach()
	if(MACHINE STREQUAL "a500")
		# the printed line itself goes to the console (1.3 cannot redirect
		# the output of a script's commands); its branch is the one of the
		# version test
		if(NOT EXISTS ${test}/os13)
			list(APPEND problems "Install on 1.3: Version exec.library 36 does not take the 1.3 branch")
		endif()
		file(SHA256 ${test}/s/Startup-Sequence a)
		file(SHA256 ${test}/startup-sequence.orig b)
		if(NOT a STREQUAL b)
			list(APPEND problems "Install on 1.3: S:Startup-Sequence was changed")
		endif()
		if(EXISTS ${test}/s/User-Startup)
			list(APPEND problems "Install on 1.3: S:User-Startup was written")
		endif()
	else()
		if(EXISTS ${test}/os13)
			list(APPEND problems "Install on ${MACHINE}: Version exec.library 36 takes the 1.3 branch")
		endif()
		set(n 0)
		if(EXISTS ${test}/s/User-Startup)
			file(STRINGS ${test}/s/User-Startup lines)
			foreach(l IN LISTS lines)
				if(l MATCHES "^Assign Blitz2:")
					math(EXPR n "${n} + 1")
				endif()
			endforeach()
		endif()
		string(APPEND report "S:User-Startup: ${n} Assign Blitz2: line(s)\n")
		if(NOT n EQUAL 1)
			list(APPEND problems "Install: S:User-Startup holds ${n} \"Assign Blitz2:\" lines after two runs, not 1")
		endif()
		if(EXISTS ${test}/version.txt)
			file(READ ${test}/version.txt v)
			string(APPEND report "Version TEST:Blitz2/blitz2: ${v}")
		else()
			set(v "")
		endif()
		if(NOT v MATCHES "2\\.10-c1")
			list(APPEND problems "Version TEST:Blitz2/blitz2 does not read ${VERSION}: \"${v}\"")
		endif()
	endif()
endif()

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
	message(FATAL_ERROR "release ${MODE} on ${MACHINE}: ${p}\n(the session's files: ${WORK})")
endif()
