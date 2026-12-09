# The coverage of each test as lcov tracefile (tests/README.md "Coverage"), after a
# coverage test run: <build>/coverage/lcov/<test>.info, all tests in
# <build>/coverage/lcov/all.info and the commit in <build>/coverage/commit,
# made by testinfo map (tools/testinfo) from
#   - the host tests' gcov data (HOST_COVERAGE: <build>/host/coverage/<test>/,
#     read with gcov per test, recorded as test host/<test>),
#   - the coverage files the emulator tests left (<dir>/coverage/<test>/
#     <program>.cov anywhere in the build directory) with the program's
#     link map (<program>.map below <build>/programs or <build>/tests),
#     `nm -A` and `objdump --dwarf=decodedline` of its objects (line
#     ranges if they are compiled with -g),
#   - `ninja -t deps` of the build (the source of each object).
# The inputs it hands testinfo map are kept in <build>/coverage/map-inputs/.
#
#   cmake -DBUILD=<build dir> [-DGCOV=gcov] -P cmake/coverage-map.cmake
#   (or the target coverage-map)
cmake_minimum_required(VERSION 4.3)

if(NOT BUILD)
	message(FATAL_ERROR "usage: cmake -DBUILD=<build dir> [-DGCOV=gcov] -P coverage-map.cmake")
endif()
get_filename_component(BUILD ${BUILD} ABSOLUTE)
get_filename_component(SRC ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
if(NOT GCOV)
	set(GCOV gcov)
endif()
set(OUT ${BUILD}/coverage)
set(IN ${OUT}/map-inputs)
set(TESTINFO ${BUILD}/host/tools/testinfo/testinfo)
if(NOT EXISTS ${TESTINFO})
	message(FATAL_ERROR "${TESTINFO} is missing: build the host side first")
endif()
file(REMOVE_RECURSE ${IN})
file(MAKE_DIRECTORY ${IN}/gcov ${IN}/amiga)

# a variable of a build's cache
function(cache_value dir name var)
	file(STRINGS ${dir}/CMakeCache.txt line REGEX "^${name}:[A-Z]+=")
	string(REGEX REPLACE "^[^=]*=" "" line "${line}")
	set(${var} "${line}" PARENT_SCOPE)
endfunction()

execute_process(COMMAND git -C ${SRC} rev-parse HEAD
	OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE r)
if(r)
	message(FATAL_ERROR "git rev-parse HEAD failed in ${SRC}")
endif()
execute_process(COMMAND git -C ${SRC} status --porcelain --untracked-files=no
	OUTPUT_VARIABLE dirty)
if(dirty)
	message(STATUS "The working tree has changes against ${commit}: the selection takes "
		"them as changes since the map")
endif()

set(inputs "")
cache_value(${BUILD} CMAKE_MAKE_PROGRAM ninja)
foreach(dir ${BUILD} ${BUILD}/host)
	if(EXISTS ${dir}/build.ninja)
		string(MD5 tag ${dir})
		execute_process(COMMAND ${ninja} -t deps WORKING_DIRECTORY ${dir}
			OUTPUT_FILE ${IN}/deps-${tag}.txt RESULT_VARIABLE r)
		if(r)
			message(FATAL_ERROR "ninja -t deps failed in ${dir}")
		endif()
		string(APPEND inputs "deps\t${IN}/deps-${tag}.txt\n")
	endif()
endforeach()

# host: one gcov run per test over its .gcda files, each next to a copy of
# its .gcno (gcov finds the notes by the data file's name)
set(nhost 0)
if(IS_DIRECTORY ${BUILD}/host/coverage)
	file(GLOB tests RELATIVE ${BUILD}/host/coverage LIST_DIRECTORIES true ${BUILD}/host/coverage/*)
	foreach(t IN LISTS tests)
		set(prefix ${BUILD}/host/coverage/${t})
		if(NOT IS_DIRECTORY ${prefix})
			continue()
		endif()
		file(GLOB_RECURSE gcdas ${prefix}/*.gcda)
		set(args "")
		foreach(gcda IN LISTS gcdas)
			string(LENGTH ${prefix} n)
			string(SUBSTRING ${gcda} ${n} -1 object)
			string(REGEX REPLACE "\\.gcda$" ".gcno" gcno ${object})
			string(REGEX REPLACE "\\.gcda$" ".gcno" copy ${gcda})
			if(EXISTS ${gcno})
				file(COPY_FILE ${gcno} ${copy} ONLY_IF_DIFFERENT)
				list(APPEND args ${gcda})
			endif()
		endforeach()
		if(NOT args)
			continue()
		endif()
		execute_process(COMMAND ${GCOV} --json-format --branch-probabilities --stdout ${args}
			WORKING_DIRECTORY ${IN}/gcov
			OUTPUT_FILE ${IN}/gcov/${t}.json ERROR_VARIABLE e RESULT_VARIABLE r)
		if(r)
			message(FATAL_ERROR "${GCOV} failed for the host test ${t}: ${e}")
		endif()
		string(APPEND inputs "gcov\thost/${t}\t${IN}/gcov/${t}.json\n")
		math(EXPR nhost "${nhost} + 1")
	endforeach()
endif()

# Amiga: the coverage files, and per program its link map and objects
cache_value(${BUILD} CMAKE_NM nm)
cache_value(${BUILD} CMAKE_OBJDUMP objdump)
file(GLOB_RECURSE covs ${BUILD}/*.cov)
set(programs "")
set(namiga 0)
foreach(cov IN LISTS covs)
	get_filename_component(dir ${cov} DIRECTORY)
	get_filename_component(t ${dir} NAME)
	get_filename_component(parent ${dir} DIRECTORY)
	get_filename_component(parent ${parent} NAME)
	get_filename_component(program ${cov} NAME_WE)
	if(NOT parent STREQUAL "coverage")
		continue()
	endif()
	if(NOT program IN_LIST programs)
		# the programs in programs/, the test programs (tedstub-c) in tests/;
		# not the reference builds' maps (programs/*/ref/) nor those of the
		# prev build (<build>/prev/)
		file(GLOB_RECURSE map ${BUILD}/programs/${program}.map ${BUILD}/tests/${program}.map)
		list(FILTER map EXCLUDE REGEX "/ref/")
		list(LENGTH map n)
		if(NOT n EQUAL 1)
			message(FATAL_ERROR "no single link map ${program}.map below ${BUILD}/programs "
				"and ${BUILD}/tests: ${map}")
		endif()
		# the program's objects of this build (not those of the toolchain)
		file(STRINGS ${map} loads REGEX "^LOAD ")
		set(objects "")
		set(archives "")
		foreach(l IN LISTS loads)
			string(REGEX REPLACE "^LOAD " "" o "${l}")
			if(NOT IS_ABSOLUTE ${o} AND EXISTS ${BUILD}/${o})
				if(o MATCHES "\\.a$")
					list(APPEND archives ${o})
				else()
					list(APPEND objects ${o})
				endif()
			endif()
		endforeach()
		# the members of the build's archives (the compiler's core,
		# libblitz2_core.a): the map names them ARCHIVE(MEMBER), nm -A
		# ARCHIVE:MEMBER and ninja's dependencies their objects; a copy of
		# the map names the objects, which nm and objdump read
		file(READ ${map} maptext)
		foreach(a IN LISTS archives)
			execute_process(COMMAND ${ninja} -t query ${a} WORKING_DIRECTORY ${BUILD}
				OUTPUT_VARIABLE q RESULT_VARIABLE r)
			if(r)
				message(FATAL_ERROR "ninja -t query ${a} failed")
			endif()
			# its objects: the lines below "  input: RULE" up to the order-only
			# ones ("    | X", "    || X") or the next heading ("  outputs:")
			string(REPLACE ";" "\\;" q "${q}")
			string(REPLACE "\n" ";" q "${q}")
			set(objs_a "")
			set(state 0)
			foreach(l IN LISTS q)
				if(state EQUAL 0 AND l MATCHES "^  input: ")
					set(state 1)
				elseif(state EQUAL 1)
					if(NOT l MATCHES "^    [^ |]")
						break()
					endif()
					string(STRIP "${l}" l)
					list(APPEND objs_a ${l})
				endif()
			endforeach()
			# the members the map names
			string(REGEX MATCHALL "[^ \t\n]+\\.a\\([^)\n]+\\)" members "${maptext}")
			list(REMOVE_DUPLICATES members)
			foreach(mem IN LISTS members)
				string(FIND "${mem}" "(" k)
				string(SUBSTRING "${mem}" 0 ${k} archive)
				if(NOT archive STREQUAL a)
					continue()
				endif()
				string(REGEX REPLACE "^.*\\(([^)]+)\\)$" "\\1" member "${mem}")
				set(found "")
				foreach(i IN LISTS objs_a)
					get_filename_component(b "${i}" NAME)
					if(b STREQUAL member)
						list(APPEND found ${i})
					endif()
				endforeach()
				list(LENGTH found n)
				if(NOT n EQUAL 1)
					message(FATAL_ERROR "the member ${member} of ${a} is not one object of its "
						"inputs: ${found}")
				endif()
				string(REPLACE "${mem}" "${found}" maptext "${maptext}")
				list(APPEND objects ${found})
			endforeach()
		endforeach()
		if(archives)
			set(map ${IN}/amiga/${program}.map)
			file(WRITE ${map} "${maptext}")
		endif()
		execute_process(COMMAND ${nm} -A ${objects} WORKING_DIRECTORY ${BUILD}
			OUTPUT_FILE ${IN}/amiga/${program}.syms RESULT_VARIABLE r)
		if(r)
			message(FATAL_ERROR "${nm} failed on the objects of ${program}")
		endif()
		# one object per call: m68k-amigaos-objdump 2.45 crashes on the line
		# tables of several Amiga objects at once
		file(WRITE ${IN}/amiga/${program}.lines "")
		foreach(o IN LISTS objects)
			execute_process(COMMAND ${objdump} --dwarf=decodedline ${o} WORKING_DIRECTORY ${BUILD}
				OUTPUT_VARIABLE lines RESULT_VARIABLE r)
			if(r)
				message(FATAL_ERROR "${objdump} failed on ${o}")
			endif()
			file(APPEND ${IN}/amiga/${program}.lines "${lines}")
		endforeach()
		string(APPEND inputs "linkmap\t${program}\t${map}\n"
			"objsyms\t${program}\t${IN}/amiga/${program}.syms\n"
			"lines\t${program}\t${IN}/amiga/${program}.lines\n")
		list(APPEND programs ${program})
	endif()
	string(APPEND inputs "cov\t${t}\t${program}\t${cov}\n")
	math(EXPR namiga "${namiga} + 1")
endforeach()

file(WRITE ${IN}/inputs.txt "${inputs}")
# the tracefiles of an earlier run go, so that none of a test of then stays
file(REMOVE_RECURSE ${OUT}/lcov ${OUT}/commit)
execute_process(COMMAND ${TESTINFO} map --commit ${commit} --root ${SRC} --drop ${BUILD}
	--inputs ${IN}/inputs.txt -o ${OUT} RESULT_VARIABLE r)
if(r)
	message(FATAL_ERROR "testinfo map failed")
endif()
message(STATUS "${OUT}/lcov/ (commit ${commit}): ${nhost} host tests, "
	"${namiga} coverage files of ${programs}; all tests in ${OUT}/lcov/all.info")
