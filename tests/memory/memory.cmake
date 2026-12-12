# The memory measurement (tests/memory/CMakeLists.txt; spec
# testing/memory-measurement):
#   cmake -DMODE=run -DAMIGA_RUN=... -DMEMDRV=... -DPORT_DIR=DIR -DCD=DIR
#         -DSOURCE=memsrc.bb2 -DWORK=DIR -DSAMPLES=DIR [-DTIMEOUT=SEC] -P memory.cmake
#   cmake -DMODE=judge -DSAMPLES=DIR [-DOFFSET=BYTES] -P memory.cmake
# run: one session per column on the a500 machine with 512 KB chip + 512 KB
# slow memory, booted cold: the port (blitz2, ted, blitz2-compiler, acidlibs,
# deflibs of PORT_DIR) and the original (BLITZ2, TED, ACIDLIBS, DEFLIBS of the
# CD's BLITZ2 drawer, CD); both get the CD's DEFAULTDBUG and an empty
# userlibs drawer as Blitz2:, the stack 4000.  memdrv samples the free memory
# after boot, starts Blitz2:blitz2 with Run, answers the version requester
# (sample "started" when the editor is idle), loads SOURCE with PROJECT/LOAD
# ("loaded"), and CREATE EXECUTABLE (COMPILER, item 2) writes TEST:memexe
# ("compiled"; its lowtotal is the lowest point of the compile).  The logs go
# to SAMPLES/memory-port.log and memory-orig.log, the table to
# SAMPLES/memory.txt.  It fails only when a session gives no log; the
# original must reach every sample.
# judge: the criterion from the logs: the port's total free memory (fast +
# chip, minus OFFSET) at least the original's after "loaded" and after
# "compiled", and the port's compile finished; a miss names the point and the
# difference in KB.
# Exit 77 (skipped) without the CD, Amiberry or its data; judge: without the
# samples (the run skipped).
cmake_minimum_required(VERSION 4.3)

set(columns port orig)
set(points boot started loaded compiled)

# memory_parse(COLUMN): from SAMPLES/memory-COLUMN.log the variables
# COLUMN_POINT_FIELD (total chip fast largestchip largestfast lowtotal
# lowchip), COLUMN_fail (the FAIL line or empty), COLUMN_done
function(memory_parse col)
	set(log ${SAMPLES}/memory-${col}.log)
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
				set(${col}_${p}_${f} ${CMAKE_MATCH_${i}} PARENT_SCOPE)
				math(EXPR i "${i} + 1")
			endforeach()
		elseif(l MATCHES "^FAIL ")
			set(fail "${l}")
		elseif(l STREQUAL "done")
			set(done 1)
		endif()
	endforeach()
	set(${col}_fail "${fail}" PARENT_SCOPE)
	set(${col}_done ${done} PARENT_SCOPE)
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
	foreach(v AMIGA_RUN MEMDRV PORT_DIR CD SOURCE WORK SAMPLES)
		if(NOT ${v})
			message(FATAL_ERROR "memory: -D${v}=... missing")
		endif()
	endforeach()
	if(NOT TIMEOUT)
		set(TIMEOUT 900)
	endif()
	# no samples of an earlier run stay behind a skipped one
	file(REMOVE ${SAMPLES}/memory-port.log ${SAMPLES}/memory-orig.log ${SAMPLES}/memory.txt)
	foreach(f BLITZ2 TED ACIDLIBS DEFLIBS DEFAULTDBUG)
		if(NOT EXISTS ${CD}/${f})
			message("memory: the CD is missing (${CD}/${f}): skipped")
			cmake_language(EXIT 77)
		endif()
	endforeach()
	string(CONCAT steps "mem boot run \"Run >NIL: Blitz2:blitz2\" req main mem started"
		" menu 0 1 freq memsrc.bb2 TEST: main mem loaded"
		" menu 4 2 freq memexe TEST: cmain mem compiled")
	string(CONCAT script "FailAt 21\nStack 4000\nAssign Blitz2: TEST:blitz2\nCd TEST:\n"
		"TEST:memdrv TEST:mem.log ${steps}\n")
	foreach(col IN LISTS columns)
		set(work ${WORK}/${col})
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
		file(COPY_FILE ${SOURCE} ${test}/memsrc.bb2)
		file(WRITE ${work}/run.script "${script}")
		execute_process(COMMAND ${AMIGA_RUN} --machine a500 --cold --set chipmem_size=1
			--set bogomem_size=2 --timeout ${TIMEOUT} --dir ${work} ${work}/run.script
			RESULT_VARIABLE rc ERROR_VARIABLE run_msg)
		if(rc EQUAL 77)
			message("memory: the emulator cannot start: ${run_msg}")
			cmake_language(EXIT 77)
		endif()
		if(NOT EXISTS ${test}/mem.log)
			message(FATAL_ERROR "memory: the ${col} session wrote no samples (${work}), amiga_run exit ${rc}: ${run_msg}")
		endif()
		file(COPY_FILE ${test}/mem.log ${SAMPLES}/memory-${col}.log)
		if(rc)
			message("memory: the ${col} session did not end (${work}), amiga_run exit ${rc}")
		endif()
	endforeach()

	# the table
	foreach(col IN LISTS columns)
		memory_parse(${col})
	endforeach()
	string(CONCAT table "Free memory in KB on the a500 (512 KB chip + 512 KB slow), memdrv loaded\n"
		"point     column  total   chip   fast  largest chip  largest fast  lowest total\n")
	foreach(p IN LISTS points)
		foreach(col IN LISTS columns)
			if(NOT DEFINED ${col}_${p}_total)
				string(APPEND table "${p}\t${col}\t(not reached)\n")
				continue()
			endif()
			set(row "${p}\t${col}")
			foreach(f total chip fast largestchip largestfast lowtotal)
				memory_kb(kb ${${col}_${p}_${f}})
				string(APPEND row "\t${kb}")
			endforeach()
			string(APPEND table "${row}\n")
		endforeach()
	endforeach()
	foreach(col IN LISTS columns)
		if(${col}_fail)
			string(APPEND table "${col}: ${${col}_fail}\n")
		endif()
	endforeach()
	file(WRITE ${SAMPLES}/memory.txt "${table}")
	message("${table}")
	foreach(p IN LISTS points)
		if(NOT DEFINED orig_${p}_total)
			message(FATAL_ERROR "memory: the original did not reach the sample \"${p}\": ${orig_fail}")
		endif()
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
foreach(col IN LISTS columns)
	memory_parse(${col})
endforeach()
if(EXISTS ${SAMPLES}/memory.txt)
	file(READ ${SAMPLES}/memory.txt table)
	message("${table}")
endif()
set(missed "")
foreach(p loaded compiled)
	if(p STREQUAL "loaded")
		set(what "after the start with the source loaded")
	else()
		set(what "after CREATE EXECUTABLE")
	endif()
	if(NOT DEFINED port_${p}_total)
		string(APPEND missed "${what}: the port did not get there (${port_fail})\n")
		continue()
	endif()
	math(EXPR diff "${port_${p}_total} - ${OFFSET} - ${orig_${p}_total}")
	if(diff LESS 0)
		memory_kb(kb "${diff}")
		string(SUBSTRING "${kb}" 1 -1 kb)
		memory_kb(pkb "${port_${p}_total}")
		memory_kb(okb "${orig_${p}_total}")
		string(APPEND missed "${what}: the port has ${kb} KB less free memory than the original"
			" (port ${pkb}, original ${okb}")
		if(NOT OFFSET EQUAL 0)
			string(APPEND missed ", the port's figure lowered by ${OFFSET} bytes")
		endif()
		string(APPEND missed ")\n")
	endif()
endforeach()
if(missed)
	# the lines as they are (FATAL_ERROR would wrap them)
	message("memory: the criterion is missed:\n${missed}")
	message(FATAL_ERROR "memory: the criterion is missed")
endif()
message("memory: the criterion is met")
