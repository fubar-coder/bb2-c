# The memory measurement (tests/memory/CMakeLists.txt; spec
# testing/memory-measurement):
#   cmake -DMODE=run -DAMIGA_RUN=... -DBYTEPATCH=... -DMEMDRV=... -DPORT_DIR=DIR
#         -DCD=DIR -DSOURCE=memsrc.bb2 -DZOMBIES_DIR=DIR -DWORK=DIR -DSAMPLES=DIR
#         [-DTIMEOUT=SEC] -P memory.cmake
#   cmake -DMODE=judge -DSAMPLES=DIR -DBUDGETS=budgets.txt [-DOFFSET=BYTES]
#         -P memory.cmake
# run: one session per source (memsrc: the committed source; zombies: the CD's
# BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2 with its .XTRA, the executable path
# "df0:ZOMBIES" in a copy replaced by "RAM:") on the a500 machine with 512 KB
# chip + 512 KB slow memory, booted cold: the port's blitz2, ted,
# blitz2-compiler, acidlibs, deflibs of PORT_DIR with the CD's DEFAULTDBUG
# (the CD drawer CD) and an empty userlibs drawer as Blitz2:, the stack 4000.
# memdrv samples the free memory after boot, starts Blitz2:blitz2 with Run,
# answers the version requester (sample "started" when the editor is idle),
# loads the source with PROJECT/LOAD ("loaded"), and CREATE EXECUTABLE
# (COMPILER, item 2) writes TEST:memexe ("compiled"; its lowtotal is the
# lowest point of the compile).  The logs go to SAMPLES/memory-SOURCE.log, the
# table to SAMPLES/memory.txt.  It fails only when a session gives no log.
# judge: for each source and the points "loaded" and "compiled" the port's
# total free memory (fast + chip, minus OFFSET) against its reference value
# in BUDGETS: a miss is a total more than the tolerance of BUDGETS below the
# reference value, or a point the port did not get to; a miss names the
# source, the point, the reference value and the difference in KB and bytes.
# A total more than the tolerance above the reference value is reported, not
# judged.  The lowest point of the compile is logged in the table, not
# judged: it varies with the sampling.
# Exit 77 (skipped) without the CD, Amiberry or its data; judge: without the
# samples (the run skipped).
cmake_minimum_required(VERSION 4.3)

set(sources memsrc zombies)
set(points boot started loaded compiled)

# memory_parse(SOURCE): from SAMPLES/memory-SOURCE.log the variables
# SOURCE_POINT_FIELD (total chip fast largestchip largestfast lowtotal
# lowchip), SOURCE_fail (the FAIL line or empty), SOURCE_done
function(memory_parse src)
	set(log ${SAMPLES}/memory-${src}.log)
	if(NOT EXISTS ${log})
		# memory_a500_run was skipped (it fails when a session writes none)
		message("memory: no samples ${log} (memory_a500_run skipped): skipped")
		cmake_language(EXIT 77)
	endif()
	file(STRINGS ${log} lines)
	set(fail "")
	set(done 0)
	foreach(l IN LISTS lines)
		if(l MATCHES "^mem ([a-z-]+) total ([0-9]+) chip ([0-9]+) fast ([0-9]+) largestchip ([0-9]+) largestfast ([0-9]+) lowtotal ([0-9]+) lowchip ([0-9]+)$")
			set(p ${CMAKE_MATCH_1})
			set(i 2)
			foreach(f total chip fast largestchip largestfast lowtotal lowchip)
				set(${src}_${p}_${f} ${CMAKE_MATCH_${i}} PARENT_SCOPE)
				math(EXPR i "${i} + 1")
			endforeach()
		elseif(l MATCHES "^FAIL ")
			set(fail "${l}")
		elseif(l STREQUAL "done")
			set(done 1)
		endif()
	endforeach()
	set(${src}_fail "${fail}" PARENT_SCOPE)
	set(${src}_done ${done} PARENT_SCOPE)
endfunction()

# KB with one decimal of BYTES (may be negative) into VAR
function(memory_kb var bytes)
	set(sign "")
	if(bytes LESS 0)
		set(sign "-")
		math(EXPR bytes "-(${bytes})")
	endif()
	math(EXPR t "(${bytes} * 10 + 512) / 1024")
	math(EXPR whole "${t} / 10")
	math(EXPR frac "${t} % 10")
	set(${var} "${sign}${whole}.${frac}" PARENT_SCOPE)
endfunction()

if(MODE STREQUAL "run")
	foreach(v AMIGA_RUN BYTEPATCH MEMDRV PORT_DIR CD SOURCE ZOMBIES_DIR WORK SAMPLES)
		if(NOT ${v})
			message(FATAL_ERROR "memory: -D${v}=... missing")
		endif()
	endforeach()
	if(NOT TIMEOUT)
		set(TIMEOUT 900)
	endif()
	# no samples of an earlier run stay behind a skipped one
	file(REMOVE ${SAMPLES}/memory.txt)
	foreach(src IN LISTS sources)
		file(REMOVE ${SAMPLES}/memory-${src}.log)
	endforeach()
	foreach(f ${CD}/DEFAULTDBUG ${ZOMBIES_DIR}/ZOMBIES.BB2 ${ZOMBIES_DIR}/ZOMBIES.BB2.XTRA)
		if(NOT EXISTS ${f})
			message("memory: the CD is missing (${f}): skipped")
			cmake_language(EXIT 77)
		endif()
	endforeach()
	# ZOMBIES.BB2.XTRA holds the executable path "df0:ZOMBIES" (offset 0x256):
	# the file requester of CREATE EXECUTABLE would raise "No disk present in
	# unit 0".  The session gets a copy made by bytepatch (it checks the bytes it
	# replaces) with "RAM:" there; the CD file stays.  The executable is written
	# where the step "freq memexe TEST:" says.
	set(xtra_patched ${WORK}/ZOMBIES.BB2.XTRA)
	file(MAKE_DIRECTORY ${WORK})
	execute_process(COMMAND ${BYTEPATCH} ${ZOMBIES_DIR}/ZOMBIES.BB2.XTRA ${xtra_patched}
		0x256 6466303a5a4f4d42494553 52414d3a00000000000000
		RESULT_VARIABLE rc ERROR_VARIABLE patch_msg)
	if(rc)
		message(FATAL_ERROR "memory: ZOMBIES.BB2.XTRA: ${patch_msg}")
	endif()
	string(CONCAT steps "mem boot run \"Run >NIL: Blitz2:blitz2\" req main mem started"
		" menu 0 1 freq SRCFILE TEST: main mem loaded"
		" menu 4 2 freq memexe TEST: cmain mem compiled")
	string(CONCAT script_head "FailAt 21\nStack 4000\nAssign Blitz2: TEST:blitz2\nCd TEST:\n"
		"TEST:memdrv TEST:mem.log ")
	foreach(src IN LISTS sources)
		set(work ${WORK}/${src})
		set(test ${work}/test)
		file(REMOVE_RECURSE ${work})
		file(MAKE_DIRECTORY ${test}/blitz2/userlibs)
		foreach(f blitz2 ted blitz2-compiler acidlibs deflibs)
			file(COPY_FILE ${PORT_DIR}/${f} ${test}/blitz2/${f})
		endforeach()
		file(COPY_FILE ${CD}/DEFAULTDBUG ${test}/blitz2/defaultdbug)
		file(COPY_FILE ${MEMDRV} ${test}/memdrv)
		if(src STREQUAL "zombies")
			set(srcfile ZOMBIES.BB2)
			file(COPY_FILE ${ZOMBIES_DIR}/ZOMBIES.BB2 ${test}/ZOMBIES.BB2)
			file(COPY_FILE ${xtra_patched} ${test}/ZOMBIES.BB2.XTRA)
		else()
			set(srcfile memsrc.bb2)
			file(COPY_FILE ${SOURCE} ${test}/memsrc.bb2)
		endif()
		string(REPLACE SRCFILE ${srcfile} steps_src "${steps}")
		file(WRITE ${work}/run.script "${script_head}${steps_src}\n")
		execute_process(COMMAND ${AMIGA_RUN} --machine a500 --cold --set chipmem_size=1
			--set bogomem_size=2 --timeout ${TIMEOUT} --dir ${work} ${work}/run.script
			RESULT_VARIABLE rc ERROR_VARIABLE run_msg)
		if(rc EQUAL 77)
			message("memory: the emulator cannot start: ${run_msg}")
			cmake_language(EXIT 77)
		endif()
		if(NOT EXISTS ${test}/mem.log)
			message(FATAL_ERROR "memory: the ${src} session wrote no samples (${work}), amiga_run exit ${rc}: ${run_msg}")
		endif()
		file(COPY_FILE ${test}/mem.log ${SAMPLES}/memory-${src}.log)
		if(rc)
			message("memory: the ${src} session did not end (${work}), amiga_run exit ${rc}")
		endif()
	endforeach()

	# the table
	set(table "")
	foreach(src IN LISTS sources)
		memory_parse(${src})
		string(APPEND table "Free memory in KB on the a500 (512 KB chip + 512 KB slow), memdrv loaded, source ${src}\n"
			"point     total   chip   fast  largest chip  largest fast  lowest total  total in bytes\n")
		foreach(p IN LISTS points)
			if(NOT DEFINED ${src}_${p}_total)
				string(APPEND table "${p}\t(not reached)\n")
				continue()
			endif()
			set(row "${p}")
			foreach(f total chip fast largestchip largestfast lowtotal)
				memory_kb(kb ${${src}_${p}_${f}})
				string(APPEND row "\t${kb}")
			endforeach()
			string(APPEND table "${row}\t${${src}_${p}_total}\n")
		endforeach()
		if(${src}_fail)
			string(APPEND table "${src}: ${${src}_fail}\n")
		endif()
	endforeach()
	file(WRITE ${SAMPLES}/memory.txt "${table}")
	message("${table}")
	return()
endif()

if(NOT MODE STREQUAL "judge")
	message(FATAL_ERROR "memory: -DMODE=run|judge")
endif()
foreach(v SAMPLES BUDGETS)
	if(NOT ${v})
		message(FATAL_ERROR "memory: -D${v}=... missing")
	endif()
endforeach()
if(NOT OFFSET)
	set(OFFSET 0)
endif()

# the reference values: "tolerance BYTES" and "SOURCE POINT BYTES"
file(STRINGS ${BUDGETS} budget_lines)
unset(tolerance)
foreach(l IN LISTS budget_lines)
	if(l MATCHES "^[ \t]*(#|$)")
		continue()
	elseif(l MATCHES "^tolerance[ \t]+([0-9]+)[ \t]*$")
		set(tolerance ${CMAKE_MATCH_1})
	elseif(l MATCHES "^([a-z]+)[ \t]+(loaded|compiled)[ \t]+([0-9]+)[ \t]*$")
		set(ref_${CMAKE_MATCH_1}_${CMAKE_MATCH_2} ${CMAKE_MATCH_3})
	else()
		message(FATAL_ERROR "memory: ${BUDGETS}: a line of unknown form: ${l}")
	endif()
endforeach()
if(NOT DEFINED tolerance)
	message(FATAL_ERROR "memory: ${BUDGETS}: no line \"tolerance BYTES\"")
endif()
foreach(src IN LISTS sources)
	foreach(p loaded compiled)
		if(NOT DEFINED ref_${src}_${p})
			message(FATAL_ERROR "memory: ${BUDGETS}: no reference value for ${src} ${p}")
		endif()
	endforeach()
endforeach()

foreach(src IN LISTS sources)
	memory_parse(${src})
endforeach()
if(EXISTS ${SAMPLES}/memory.txt)
	file(READ ${SAMPLES}/memory.txt table)
	message("${table}")
endif()
set(missed "")
set(above "")
foreach(src IN LISTS sources)
	foreach(p loaded compiled)
		if(p STREQUAL "loaded")
			set(what "after the start with the source loaded")
		else()
			set(what "after CREATE EXECUTABLE")
		endif()
		set(ref ${ref_${src}_${p}})
		memory_kb(rkb "${ref}")
		if(NOT DEFINED ${src}_${p}_total)
			string(APPEND missed "${src}: ${what}: the port did not get there (${${src}_fail})\n")
			continue()
		endif()
		math(EXPR port_v "${${src}_${p}_total} - ${OFFSET}")
		math(EXPR diff "${port_v} - ${ref}")
		message("memory: ${src} ${p}: the port ${port_v} bytes, the reference value ${ref}, difference ${diff}")
		math(EXPR limit "0 - ${tolerance}")
		if(diff LESS limit)
			math(EXPR short "0 - ${diff}")
			memory_kb(kb "${short}")
			memory_kb(pkb "${port_v}")
			string(APPEND missed "${src}: ${what}: the port has ${kb} KB (${short} bytes) less free memory than its reference value"
				" (port ${pkb} KB, reference value ${rkb} KB = ${ref} bytes, tolerance ${tolerance} bytes")
			if(NOT OFFSET EQUAL 0)
				string(APPEND missed ", the port's figure lowered by ${OFFSET} bytes")
			endif()
			string(APPEND missed ")\n")
		elseif(diff GREATER tolerance)
			string(APPEND above "${src}: ${what}: ${diff} bytes above the reference value ${ref}\n")
		endif()
	endforeach()
endforeach()
if(above)
	message("memory: more free memory than the reference values (raise them in ${BUDGETS} with the change that frees it):\n${above}")
endif()
if(missed)
	# the lines as they are (FATAL_ERROR would wrap them)
	message("memory: the criterion is missed:\n${missed}")
	message(FATAL_ERROR "memory: the criterion is missed")
endif()
message("memory: the criterion is met")
