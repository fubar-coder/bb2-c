# emulator.cmake - the release checks in Amiberry (change first-release,
# spec testing/release-checks; tests/release/CMakeLists.txt, tests/README.md
# "Release checks").  The packages of the target release-packages: the work
# disk in DF0:, the Extras disk in DF1: (copies, read-only host files, so
# that nothing is written to a floppy; their SHA-256 is checked after the
# session), Blitz2: assigned to BB2C:.
#
#   cmake -DMODE=start|install|installer -DMACHINE=a500|a1200 -DAMIGA_RUN=...
#         -DMEMDRV=... -DHDFTOOL=... -DWBICON=... -DRELEASE_DIR=DIR -DVERSION=V
#         -DWORK=DIR [-DHELLO=hello.bb2] [-DTIMEOUT=SEC] [-DLIMIT_START=SEC]
#         [-DLIMIT_COMPILE=SEC] [-DSET=KEY=VALUE,...]
#         [-DBROKEN=noacidlibs|nodefaultdbug|nosearch|readmeicon|nomakeassign]
#         [-DREPORT=FILE] -P emulator.cmake
#
# start (tasks 4.1, 4.2, 4.6): memdrv (tests/memory) starts Blitz2:blitz2,
#   answers the version requester, types a three-line program that writes
#   "BB2C release" to TEST:out.txt, saves it to TEST:, COMPILE AND RUN (with
#   runtime error checking on, the default, defaultdbug is loaded at this
#   compile from the work disk and shows "End of Program" in its window
#   "Blitz Debugger" when the program ends; its close gadget ends it);
#   types a program with a runtime error (an array index out of range),
#   saves it, COMPILE AND RUN with runtime error checking on (the default):
#   the window "Blitz Debugger" of defaultdbug, loaded from the work disk at
#   that compile, must open and show the line a(i)=1 (its text model,
#   memdrv's step dbgtext); its close gadget ends the program; QUIT.  Then
#   BB2C-Extras:blitz2-compiler compiles TEST:hello.bb2 (NPrint "BB2C
#   release") into TEST:hello, which must print its line.  Time limits
#   (design D10): the start to the idle editor LIMIT_START (145 s), each
#   COMPILE AND RUN LIMIT_COMPILE (200 s), the session TIMEOUT (400 s).
# install (task 4.4): S: assigned to TEST:s with a copy of the startup
#   files; icon.library (memdrv's step icon) reads every icon of both disks
#   with its type and default tool (ReadMe.info SYS:Utilities/More,
#   Disk.info SYS:System/DiskCopy, Install.info SYS:Utilities/Installer,
#   Install-Shell.info C:IconX, blitz2.info a tool); Install-Shell run twice
#   from BB2C: into TEST:Blitz2: in a CLI ("execute Install-Shell
#   TEST:Blitz2"), then from its icon as Workbench starts it (memdrv's step
#   wbrun: IconX, TEST:Blitz2 as the argument of a second icon); the drawer
#   must hold the work disk's files without the installation files
#   (Disk.info, DrawerIcon, Install, Install-Shell and their icons) and
#   blitz2-compiler, and TEST:Blitz2.info must be a drawer icon (copied from
#   DrawerIcon);
#   Blitz2: is assigned to it; on 2.0 and later S:User-Startup holds exactly
#   one "Assign Blitz2:" line, on 1.3 the line is printed (to the console:
#   the test checks that Version exec.library 36, Install-Shell's test,
#   takes that branch) and S:Startup-Sequence is unchanged; on the A1200
#   Version reads "2.10-c2" from the copied blitz2.
# installer (task 4.5, A1200 only): Install started from its icon as
#   Workbench starts it (the Installer of Workbench 3.1, its default tool);
#   memdrv answers the first window (Proceed: the user level Novice, the
#   Installer's destination TEST:), the Installer copies and makes the
#   assign; its startup step writes the boot volume's S:User-Startup (not
#   the one of an S: assign), which the read-only Workbench refuses: memdrv
#   cancels that request and closes the Installer's last window.  The
#   drawer TEST:Blitz2 must have its drawer icon TEST:Blitz2.info, hold the
#   files as for install, and Blitz2: must be assigned to it.
# BROKEN: the twins - a work disk without acidlibs (start must fail), one
#   without defaultdbug (no debugger window: start must fail), an
#   Install-Shell without its Search (install must fail), a work disk with
#   the original ReadMe icon, default tool blitz2:blitz2 (install must
#   fail), an Install without makeassign (installer must fail).  SET: changes of the machine's
#   configuration (the memory measurement of task 4.3); REPORT: the timing
#   and the result as text (into the build directory).
# Exit 77 (skipped) when the emulator cannot start.
foreach(v MODE MACHINE AMIGA_RUN MEMDRV HDFTOOL WBICON RELEASE_DIR VERSION WORK)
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
		if(n STREQUAL "Install-Shell" AND BROKEN STREQUAL "nosearch")
			file(READ ${src} text)
			string(REPLACE "Search >NIL: S:User-Startup \"Assign Blitz2:\"" "Echo >NIL: \"no Search\"" text "${text}")
			file(WRITE ${WORK}/${n}.broken "${text}")
			set(src ${WORK}/${n}.broken)
		elseif(n STREQUAL "Install" AND BROKEN STREQUAL "nomakeassign")
			file(READ ${src} text)
			string(REPLACE "(makeassign \"Blitz2\" #dest)" "" text "${text}")
			file(WRITE ${WORK}/${n}.broken "${text}")
			set(src ${WORK}/${n}.broken)
		elseif(n STREQUAL "ReadMe.info" AND BROKEN STREQUAL "readmeicon")
			set(src ${SRC}/archive/sources/ted-1.1/README.info)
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
elseif(BROKEN MATCHES "^(nosearch|nomakeassign|readmeicon)$")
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

# the icons: NAME TYPE TOOL as memdrv's step icon logs them (TYPE 1 disk,
# 3 tool, 4 project; TOOL - none)
set(release_icons
	"BB2C:ReadMe 4 SYS:Utilities/More"
	"BB2C:Disk 1 SYS:System/DiskCopy"
	"BB2C:Install 4 SYS:Utilities/Installer"
	"BB2C:Install-Shell 4 C:IconX"
	"BB2C:blitz2 3 -"
	"BB2C-Extras:ReadMe 4 SYS:Utilities/More"
	"BB2C-Extras:Disk 1 SYS:System/DiskCopy")
set(release_icon_steps "")
foreach(i IN LISTS release_icons)
	string(REGEX REPLACE " .*" "" name "${i}")
	string(APPEND release_icon_steps " icon ${name}")
endforeach()

if(MODE STREQUAL "start")
	if(NOT HELLO)
		message(FATAL_ERROR "release: -DHELLO=... missing")
	endif()
	file(COPY_FILE ${MEMDRV} ${test}/memdrv)
	file(COPY_FILE ${HELLO} ${test}/hello.bb2)
	# the end of the first program: defaultdbug's window (open from the
	# program's start) shows "End of Program", closed with its close gadget;
	# without the module (the twin) the editor is idle again
	string(CONCAT first_end " window \"Blitz Debugger\" ${LIMIT_COMPILE} dbgtext \"Blitz Debugger\""
		" \"End of Program\" time ran wclose \"Blitz Debugger\" main")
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
		" menu 4 0 window \"Blitz Debugger\" ${LIMIT_COMPILE} dbgtext \"Blitz Debugger\" a(i)=1 time debugger"
		" wclose \"Blitz Debugger\" main time back menu 0 9 delay 150 time quit")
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
	# the icons as icon.library reads them, and the default tools there
	file(WRITE ${test}/iconsteps "${release_icon_steps}\n")
	string(APPEND script "Cd TEST:\nTEST:memdrv TEST:icons.log @TEST:iconsteps\n")
	foreach(t SYS:Utilities/More SYS:System/DiskCopy C:IconX SYS:Utilities/Installer)
		string(MAKE_C_IDENTIFIER "${t}" id)
		string(APPEND script "If EXISTS ${t}\n  Echo >TEST:has-${id} \"yes\"\nEndIf\n")
	endforeach()
	# the first run in a CLI of its own (Run: Quit or an error there does not
	# end the session's script), memdrv waiting for the mark of its end
	# (1.3's scripts have no loop); the assign removed; the second run from
	# the icon (IconX, TEST:Blitz2 its argument), memdrv waiting for its end
	file(WRITE ${test}/wrap1 "cd BB2C:\nexecute Install-Shell TEST:Blitz2\nEcho >TEST:install1.done \"done\"\n")
	string(APPEND script "Run >NIL: Execute TEST:wrap1\n"
		"TEST:memdrv TEST:drv.log file TEST:install1.done ${TIMEOUT}\n"
		"Assign >TEST:assigns1.txt\nAssign Blitz2:\n"
		"TEST:memdrv TEST:iconx.log wbrun BB2C:Install-Shell TEST:Blitz2 wbdone ${TIMEOUT}\n"
		"Assign >TEST:assigns2.txt\n")
	# the test of the version that Install-Shell makes (1.3 or 2.0 and later)
	string(APPEND script "Assign S: SYS:S\nCd TEST:\nVersion >NIL: exec.library 36\n"
		"If WARN\n  Echo >TEST:os13 \"1.3\"\nEndIf\n")
	if(NOT MACHINE STREQUAL "a500")
		string(APPEND script "Version >TEST:version.txt TEST:Blitz2/blitz2\n")
	endif()
	file(WRITE ${WORK}/run.script "${script}")
elseif(MODE STREQUAL "installer")
	file(COPY_FILE ${MEMDRV} ${test}/memdrv)
	# memdrv: Proceed in the first window (gadget 90; Novice), the copy, the
	# request of the startup step (Volume ... is write protected): Cancel,
	# the last window: Proceed, the end of the Installer
	set(title "Install - Press 'Esc' to Abort")
	string(CONCAT steps "time start wbrun BB2C:Install - window Install 120 delay 100 gadget Install 90"
		" file TEST:Blitz2/blitz2-compiler ${TIMEOUT} time copied"
		" press \"${title}\" Cancel time cancelled window Install 60 delay 100 gadget Install 90"
		" wbdone 120 time ended")
	file(WRITE ${test}/steps "${steps}\n")
	file(WRITE ${WORK}/run.script "FailAt 21\nMakeDir TEST:s\n"
		"Copy SYS:S/Startup-Sequence TEST:s/Startup-Sequence\nCopy SYS:S/User-Startup TEST:s/User-Startup\n"
		"Assign S: TEST:s\nCd TEST:\nTEST:memdrv TEST:drv.log @TEST:steps\nAssign >TEST:assigns2.txt\n")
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

# the logs of memdrv: a FAIL line is a problem; the time stamps t_NAME
function(read_drv_log name)
	if(NOT EXISTS ${test}/${name})
		set(problems ${problems} "memdrv wrote no ${name}" PARENT_SCOPE)
		return()
	endif()
	file(STRINGS ${test}/${name} lines)
	foreach(l IN LISTS lines)
		if(l MATCHES "^time ([a-z]+) ([0-9]+)$")
			set(t_${CMAKE_MATCH_1} ${CMAKE_MATCH_2} PARENT_SCOPE)
		elseif(l MATCHES "^FAIL ")
			set(problems ${problems} "memdrv (${name}): ${l}" PARENT_SCOPE)
		endif()
	endforeach()
endfunction()
if(MODE STREQUAL "install")
	read_drv_log(icons.log)
	read_drv_log(iconx.log)
	set(icons_log "")
	if(EXISTS ${test}/icons.log)
		file(READ ${test}/icons.log icons_log)
	endif()
	foreach(i IN LISTS release_icons)
		string(REGEX REPLACE " .*" "" name "${i}")
		string(REGEX MATCH "icon ${name} [^\n]*" got "${icons_log}")
		if(NOT got STREQUAL "icon ${i}")
			list(APPEND problems "icon.library reads ${name}.info as \"${got}\", not \"icon ${i}\"")
		endif()
	endforeach()
	if(NOT icons_log MATCHES "\ntooltype APPNAME=Blitz Basic 2\n")
		list(APPEND problems "icon.library reads no tool type APPNAME=Blitz Basic 2 in BB2C:Install.info")
	endif()
	# the default tools on the machine (the Installer from 2.1 on)
	set(tools SYS:Utilities/More SYS:System/DiskCopy C:IconX)
	if(NOT MACHINE STREQUAL "a500")
		list(APPEND tools SYS:Utilities/Installer)
	endif()
	foreach(t IN LISTS tools)
		string(MAKE_C_IDENTIFIER "${t}" id)
		if(NOT EXISTS ${test}/has-${id})
			list(APPEND problems "the default tool ${t} is not on the Workbench of ${MACHINE}")
		endif()
	endforeach()
elseif(MODE STREQUAL "installer")
	read_drv_log(drv.log)
endif()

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
	if(MODE STREQUAL "install")
		set(who Install-Shell)
	else()
		set(who Install)
	endif()
	# the drawer: the work disk's files without the installation files, and
	# blitz2-compiler
	set(setup_files Disk.info DrawerIcon Install Install.info Install-Shell Install-Shell.info)
	file(GLOB want RELATIVE ${stage} ${stage}/*)
	list(REMOVE_ITEM want ${setup_files})
	list(APPEND want blitz2-compiler)
	foreach(f IN LISTS setup_files)
		if(EXISTS ${test}/Blitz2/${f})
			list(APPEND problems "${who}: TEST:Blitz2/${f} (an installation file) was left in the drawer")
		endif()
	endforeach()
	foreach(f IN LISTS want)
		if(IS_DIRECTORY ${stage}/${f})
			if(NOT IS_DIRECTORY ${test}/Blitz2/${f})
				list(APPEND problems "${who}: TEST:Blitz2/${f} (a drawer) missing")
			endif()
			continue()
		endif()
		set(ref ${stage}/${f})
		if(f STREQUAL "blitz2-compiler")
			set(ref ${RELEASE_DIR}/stage/extras/${f})
		elseif(f STREQUAL "ReadMe.info" AND BROKEN STREQUAL "readmeicon")
			set(ref ${SRC}/archive/sources/ted-1.1/README.info)
		endif()
		if(NOT EXISTS ${test}/Blitz2/${f})
			list(APPEND problems "${who}: TEST:Blitz2/${f} missing")
		else()
			file(SHA256 ${test}/Blitz2/${f} a)
			file(SHA256 ${ref} b)
			if(NOT a STREQUAL b)
				list(APPEND problems "${who}: TEST:Blitz2/${f} differs from the package's")
			endif()
		endif()
	endforeach()
	# Blitz2: assigned to the drawer (Install-Shell: after the run in the CLI
	# and, the assign removed in between, after the run from its icon)
	set(lists assigns2)
	if(MODE STREQUAL "install")
		set(lists assigns1 assigns2)
	endif()
	foreach(a IN LISTS lists)
		set(text "")
		if(EXISTS ${test}/${a}.txt)
			file(READ ${test}/${a}.txt text)
		endif()
		if(NOT text MATCHES "Blitz2[ \t]+[^ \t\n]*:Blitz2")
			list(APPEND problems "${who}: Blitz2: is not assigned to TEST:Blitz2 (${a}.txt)")
		endif()
	endforeach()
	# the drawer's icon: made by makedir (infos) (Install), copied from the
	# work disk's DrawerIcon (Install-Shell)
	execute_process(COMMAND ${WBICON} show ${test}/Blitz2.info RESULT_VARIABLE rc
		OUTPUT_VARIABLE out ERROR_VARIABLE out)
	if(rc OR NOT out MATCHES "^type drawer\n")
		list(APPEND problems "${who}: TEST:Blitz2.info is no drawer icon: ${out}")
	endif()
	if(MODE STREQUAL "installer")
		if(DEFINED t_start AND DEFINED t_ended)
			math(EXPR ds "(${t_ended} - ${t_start}) / 50")
			string(APPEND report "the Installer from its start to its end: ${ds} s\n")
		endif()
	elseif(MACHINE STREQUAL "a500")
		# the printed line itself goes to the console (1.3 cannot redirect
		# the output of a script's commands); its branch is the one of the
		# version test
		if(NOT EXISTS ${test}/os13)
			list(APPEND problems "Install-Shell on 1.3: Version exec.library 36 does not take the 1.3 branch")
		endif()
		file(SHA256 ${test}/s/Startup-Sequence a)
		file(SHA256 ${test}/startup-sequence.orig b)
		if(NOT a STREQUAL b)
			list(APPEND problems "Install-Shell on 1.3: S:Startup-Sequence was changed")
		endif()
		if(EXISTS ${test}/s/User-Startup)
			list(APPEND problems "Install-Shell on 1.3: S:User-Startup was written")
		endif()
	else()
		if(EXISTS ${test}/os13)
			list(APPEND problems "Install-Shell on ${MACHINE}: Version exec.library 36 takes the 1.3 branch")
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
			list(APPEND problems "Install-Shell: S:User-Startup holds ${n} \"Assign Blitz2:\" lines after two runs, not 1")
		endif()
		if(EXISTS ${test}/version.txt)
			file(READ ${test}/version.txt v)
			string(APPEND report "Version TEST:Blitz2/blitz2: ${v}")
		else()
			set(v "")
		endif()
		string(FIND "${v}" " ${VERSION}\n" at)
		if(at EQUAL -1)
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
