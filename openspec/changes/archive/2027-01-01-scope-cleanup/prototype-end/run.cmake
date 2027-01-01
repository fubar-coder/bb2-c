# run.cmake - runs the prototype of tasks 1.5 and 1.6 (end.md) from a build of
# this commit with end.patch applied:
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DONLY=REGEX]
#         -P openspec/changes/archive/2027-01-01-scope-cleanup/prototype-end/run.cmake
#
# BUILD: the finished build of the preset amiga; WORK: the directory for the
# sources and reports (NAME.log); ONLY: the names of the runs: place,
# unchecked, reported, setint, editor, ctrlc (corpusrun, NAME.bas.in) and
# debugger (tests/debugger/session.cmake, debugger.bas and debugger.drv)
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
get_filename_component(top "${here}/../../../../.." ABSOLUTE)
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/tests.toml" "root = true\n")
file(READ "${here}/defer.bas.in" DEFER)
set(failed "")
foreach(name place unchecked reported setint editor ctrlc)
    if(DEFINED ONLY AND NOT name MATCHES "${ONLY}")
        continue()
    endif()
    file(READ "${here}/${name}.bas.in" text)
    string(REPLACE "@DEFER@\n" "${DEFER}" text "${text}")
    file(WRITE "${WORK}/${name}.test.bas" "${text}")
    file(COPY_FILE "${here}/${name}.toml" "${WORK}/${name}.test.toml")
    execute_process(COMMAND "${BUILD}/host/corpus-runner/corpusrun" case
            --env "${BUILD}/tests/model-env.toml" --source "${WORK}/${name}.test.bas"
        OUTPUT_FILE "${WORK}/${name}.log" ERROR_FILE "${WORK}/${name}.log" RESULT_VARIABLE rc)
    message(STATUS "${name}: exit status ${rc}")
    if(rc)
        list(APPEND failed ${name})
    endif()
endforeach()
if(NOT DEFINED ONLY OR "debugger" MATCHES "${ONLY}")
    foreach(tool amiga_run tedsrc)
        file(GLOB_RECURSE ${tool} "${BUILD}/host/${tool}")
        list(FILTER ${tool} EXCLUDE REGEX "CMakeFiles")
    endforeach()
    foreach(tool teddrive defaultdbug)
        file(GLOB_RECURSE ${tool} "${BUILD}/programs/${tool}" "${BUILD}/tests/${tool}")
        list(FILTER ${tool} EXCLUDE REGEX "CMakeFiles|/prev|debugger/|/b2/")
        list(GET ${tool} 0 ${tool})
    endforeach()
    execute_process(COMMAND "${tedsrc}" tok "${top}/tests/data/ted-tokens.txt"
        "${here}/debugger.bas" "${WORK}/debugger.bb2" COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DAMIGA_RUN=${amiga_run}" "-DB2DIR=${BUILD}/blitz2"
            "-DDEFAULTDBUG=${defaultdbug}" "-DTEDDRIVE=${teddrive}"
            "-DREQTRAP=${BUILD}/tests/corpus/amiga/reqtrap" "-DSCRIPT=${here}/debugger.drv"
            "-DPROGRAMS=${WORK}/debugger.bb2" -DMAIN=debugger.bb2 "-DWORK=${WORK}/debugger"
            -P "${top}/tests/debugger/session.cmake"
        OUTPUT_FILE "${WORK}/debugger.log" ERROR_FILE "${WORK}/debugger.log" RESULT_VARIABLE rc)
    message(STATUS "debugger: exit status ${rc}")
    # the Defer of the second block has run, that of the last one has not:
    # the debugger ended the program there
    if(rc OR NOT EXISTS "${WORK}/debugger/test/ran2" OR EXISTS "${WORK}/debugger/test/ran4")
        list(APPEND failed debugger)
    endif()
endif()
if(failed)
    message(FATAL_ERROR "not passed: ${failed}")
endif()
