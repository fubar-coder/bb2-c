# The memory measurement (tests/memory/CMakeLists.txt; spec
# testing/memory-measurement):
#   cmake -DMODE=run -DAMIGA_RUN=... -DBYTEPATCH=... -DMEMDRV=... -DPORT_DIR=DIR
#         -DCD=DIR -DSOURCE=memsrc.bb2 -DZOMBIES_DIR=DIR -DWORK=DIR -DSAMPLES=DIR
#         [-DTIMEOUT=SEC] -P memory.cmake
#   cmake -DMODE=judge -DSAMPLES=DIR [-DOFFSET=BYTES] -P memory.cmake
# run: one session per source (memsrc: the committed source; zombies: the CD's
# BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2 with its .XTRA, the executable path
# "df0:ZOMBIES" in a copy replaced by "RAM:") and column on the a500 machine
# with 512 KB chip + 512 KB slow memory, booted cold: the port (blitz2, ted,
# blitz2-compiler, acidlibs, deflibs of PORT_DIR) and the original (BLITZ2,
# TED, ACIDLIBS, DEFLIBS of the CD's BLITZ2 drawer, CD); both get the CD's
# DEFAULTDBUG and an empty userlibs drawer as Blitz2:, the stack 4000.  memdrv
# samples the free memory after boot, starts Blitz2:blitz2 with Run, answers
# the version requester (sample "started" when the editor is idle), loads the
# source with PROJECT/LOAD ("loaded"), and CREATE EXECUTABLE (COMPILER, item
# 2) writes TEST:memexe ("compiled"; its lowtotal is the lowest point of the
# compile).  The logs go to SAMPLES/memory-SOURCE-port.log and
# memory-SOURCE-orig.log, the table to SAMPLES/memory.txt.  It fails only
# when a session gives no log; the original must reach every sample.
# judge: the criterion from the logs, for each source: the port's total free
# memory (fast + chip, minus OFFSET) at least the original's after "loaded",
# at most 1024 bytes below it after "compiled" (the user, 2026-12-14: a
# tolerance after CREATE EXECUTABLE, strict after the start; 1 KB since
# 2026-12-17, 0.5 KB before), and
# the port's compile finished; a miss names the
# source, the point and the difference in KB.  The lowest point of the compile
# (the lowtotal of "compiled") is logged in the table, not judged: it varies
# with the sampling.
# Exit 77 (skipped) without the CD, Amiberry or its data; judge: without the
# samples (the run skipped).
cmake_minimum_required(VERSION 4.3)

set(columns port orig)
set(sources memsrc zombies)
set(points boot started loaded compiled)

# memory_parse(SOURCE COLUMN): from SAMPLES/memory-SOURCE-COLUMN.log the variables
# SOURCE_COLUMN_POINT_FIELD (total chip fast largestchip largestfast lowtotal
# lowchip), SOURCE_COLUMN_fail (the FAIL line or empty), SOURCE_COLUMN_done
function(memory_parse src col)
	set(log ${SAMPLES}/memory-${src}-${col}.log)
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
				set(${src}_${col}_${p}_${f} ${CMAKE_MATCH_${i}} PARENT_SCOPE)
				math(EXPR i "${i} + 1")
			endforeach()
		elseif(l MATCHES "^FAIL ")
			set(fail "${l}")
		elseif(l STREQUAL "done")
			set(done 1)
		endif()
	endforeach()
	set(${src}_${col}_fail "${fail}" PARENT_SCOPE)
	set(${src}_${col}_done ${done} PARENT_SCOPE)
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
		foreach(col IN LISTS columns)
			file(REMOVE ${SAMPLES}/memory-${src}-${col}.log)
		endforeach()
	endforeach()
	foreach(f BLITZ2 TED ACIDLIBS DEFLIBS DEFAULTDBUG)
		if(NOT EXISTS ${CD}/${f})
			message("memory: the CD is missing (${CD}/${f}): skipped")
			cmake_language(EXIT 77)
		endif()
	endforeach()
	foreach(f ZOMBIES.BB2 ZOMBIES.BB2.XTRA)
		if(NOT EXISTS ${ZOMBIES_DIR}/${f})
			message("memory: the CD is missing (${ZOMBIES_DIR}/${f}): skipped")
			cmake_language(EXIT 77)
		endif()
	endforeach()
	# ZOMBIES.BB2.XTRA holds the executable path "df0:ZOMBIES" (offset 0x256):
	# the file requester of CREATE EXECUTABLE would raise "No disk present in
	# unit 0".  The sessions get a copy made by bytepatch (it checks the bytes it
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
		foreach(col IN LISTS columns)
			set(work ${WORK}/${src}-${col})
			set(test ${work}/test)
			file(REMOVE_RECURSE ${work})
			file(MAKE_DIRECTORY ${test}/blitz2/userlibs)
			if(col STREQUAL "port")
				foreach(f blitz2 ted blitz2-compiler acidlibs deflibs)
					file(COPY_FILE ${PORT_DIR}/${f} ${test}/blitz2/${f})
				endforeach()
			else()
				foreach(f BLITZ2 TED ACIDLIBS DEFLIBS)
					string(TOLOWER ${f} n)
					file(COPY_FILE ${CD}/${f} ${test}/blitz2/${n})
				endforeach()
			endif()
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
				message(FATAL_ERROR "memory: the ${src} ${col} session wrote no samples (${work}), amiga_run exit ${rc}: ${run_msg}")
			endif()
			file(COPY_FILE ${test}/mem.log ${SAMPLES}/memory-${src}-${col}.log)
			if(rc)
				message("memory: the ${src} ${col} session did not end (${work}), amiga_run exit ${rc}")
			endif()
		endforeach()
	endforeach()

	# the table
	set(table "")
	foreach(src IN LISTS sources)
		foreach(col IN LISTS columns)
			memory_parse(${src} ${col})
		endforeach()
		string(APPEND table "Free memory in KB on the a500 (512 KB chip + 512 KB slow), memdrv loaded, source ${src}\n"
			"point     column  total   chip   fast  largest chip  largest fast  lowest total\n")
		foreach(p IN LISTS points)
			foreach(col IN LISTS columns)
				if(NOT DEFINED ${src}_${col}_${p}_total)
					string(APPEND table "${p}\t${col}\t(not reached)\n")
					continue()
				endif()
				set(row "${p}\t${col}")
				foreach(f total chip fast largestchip largestfast lowtotal)
					memory_kb(kb ${${src}_${col}_${p}_${f}})
					string(APPEND row "\t${kb}")
				endforeach()
				string(APPEND table "${row}\n")
			endforeach()
		endforeach()
		foreach(col IN LISTS columns)
			if(${src}_${col}_fail)
				string(APPEND table "${src} ${col}: ${${src}_${col}_fail}\n")
			endif()
		endforeach()
	endforeach()
	file(WRITE ${SAMPLES}/memory.txt "${table}")
	message("${table}")
	foreach(src IN LISTS sources)
		foreach(p IN LISTS points)
			if(NOT DEFINED ${src}_orig_${p}_total)
				message(FATAL_ERROR "memory: the original did not reach the sample \"${p}\" of ${src}: ${${src}_orig_fail}")
			endif()
		endforeach()
	endforeach()
	return()
endif()

if(NOT MODE STREQUAL "judge")
	message(FATAL_ERROR "memory: -DMODE=run|judge")
endif()
if(NOT SAMPLES)
	message(FATAL_ERROR "memory: -DSAMPLES=... missing")
endif()
if(NOT OFFSET)
	set(OFFSET 0)
endif()
foreach(src IN LISTS sources)
	foreach(col IN LISTS columns)
		memory_parse(${src} ${col})
	endforeach()
endforeach()
if(EXISTS ${SAMPLES}/memory.txt)
	file(READ ${SAMPLES}/memory.txt table)
	message("${table}")
endif()
set(missed "")
foreach(src IN LISTS sources)
	foreach(p loaded compiled)
		if(p STREQUAL "loaded")
			set(what "after the start with the source loaded")
			set(field total)
			set(pp loaded)
			set(tolerance 0)
		else()
			set(what "after CREATE EXECUTABLE")
			set(field total)
			set(pp compiled)
			set(tolerance 1024)
		endif()
		if(NOT DEFINED ${src}_port_${pp}_${field})
			string(APPEND missed "${src}: ${what}: the port did not get there (${${src}_port_fail})\n")
			continue()
		endif()
		set(port_v ${${src}_port_${pp}_${field}})
		set(orig_v ${${src}_orig_${pp}_${field}})
		math(EXPR diff "${port_v} - ${OFFSET} - ${orig_v}")
		math(EXPR limit "0 - ${tolerance}")
		if(diff LESS limit)
			memory_kb(kb "${diff}")
			string(SUBSTRING "${kb}" 1 -1 kb)
			memory_kb(pkb "${port_v}")
			memory_kb(okb "${orig_v}")
			string(APPEND missed "${src}: ${what}: the port has ${kb} KB less free memory than the original"
				" (port ${pkb}, original ${okb}")
			if(NOT OFFSET EQUAL 0)
				string(APPEND missed ", the port's figure lowered by ${OFFSET} bytes")
			endif()
			string(APPEND missed ")\n")
		endif()
	endforeach()
endforeach()
if(missed)
	# the lines as they are (FATAL_ERROR would wrap them)
	message("memory: the criterion is missed:\n${missed}")
	message(FATAL_ERROR "memory: the criterion is missed")
endif()
message("memory: the criterion is met")
