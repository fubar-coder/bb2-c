# perf.cmake - measures the prototype on the cycle-exact A500 (prototype.md), after build.cmake:
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DONLY=REGEX] [-DGENERATE=ON] -P openspec/changes/archive/2027-01-01-scope-cleanup/prototype/perf.cmake
#
# Runs: today (the compiler of BUILD, SetErr only: the control of the method), built (the
# same compiler with its statement Defer, task 6.1), R, each -off and -on
# (runtime error checking).  The values: WORK/perf-RUN.txt, in cycles.
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
file(READ "${here}/macros.bas" macros)
file(READ "${here}/perf.bas.in" perf)
file(READ "${here}/perf-defer.bas.in" defer)
file(READ "${here}/perf-built.bas.in" built)
file(READ "${BUILD}/tests/perf/perf_bproc.pass" pass)
string(REGEX REPLACE "(file|source|config|test|work|report)=[^\n]*\n" "" pass "${pass}")
foreach(variant today built R)
foreach(mode off on)
    set(name "perf-${variant}-${mode}")
    if(DEFINED ONLY AND NOT name MATCHES "${ONLY}")
        continue()
    endif()
    set(parts "")
    set(dir "${BUILD}/blitz2")
    if(variant STREQUAL "built")
        set(parts "${built}")
    elseif(NOT variant STREQUAL "today")
        set(parts "${defer}")
        set(dir "${WORK}/${variant}")
    endif()
    if(mode STREQUAL "on")
        set(KFOR 12)
    else()
        set(KFOR 8)
    endif()
    if(variant STREQUAL "R")
        set(text "${macros}${perf}")
    else()
        set(text "${perf}")         # the macros take the name Defer
    endif()
    string(REPLACE "@PARTS@" "${parts}" text "${text}")
    string(REPLACE "@KFOR@" "${KFOR}" text "${text}")
    file(WRITE "${WORK}/${name}.bas" "${text}")
    execute_process(COMMAND "${BUILD}/host/ted-tools/tedsrc/tedsrc" tok "${BUILD}/tests/model-tokens.txt"
        "${WORK}/${name}.bas" "${WORK}/${name}.bb2" COMMAND_ERROR_IS_FATAL ANY)
    if(GENERATE)
        continue()
    endif()
    string(REGEX REPLACE "runtime_errors=[^\n]*" "runtime_errors=${mode}" p "${pass}")
    file(REMOVE_RECURSE "${WORK}/${name}.obs" "${WORK}/${name}.run")
    file(WRITE "${WORK}/${name}.pass" "test=${name}\nwork=${WORK}/${name}.run\nreport=${WORK}/${name}.report\n"
        "config=clib|ref|${dir}/blitz2|${BUILD}/blitz2/deflibs|${BUILD}/blitz2/acidlibs\n"
        "config=none|output|${dir}/blitz2|${BUILD}/blitz2/deflibs|${BUILD}/blitz2/acidlibs\n"
        "${p}source=${WORK}/${name}.bb2\n")
    execute_process(COMMAND "${BUILD}/host/corpus-runner/corpusrun" pass --observe clib
            --to "${WORK}/${name}.obs" "${WORK}/${name}.pass"
        OUTPUT_FILE "${WORK}/${name}.log" ERROR_FILE "${WORK}/${name}.log" RESULT_VARIABLE rc)
    file(GLOB_RECURSE outs "${WORK}/${name}.obs/*")
    set(values "")
    foreach(o IN LISTS outs)
        file(STRINGS "${o}" lines REGEX "^CYCLES ")
        list(APPEND values ${lines})
    endforeach()
    list(JOIN values "\n" values)
    file(WRITE "${WORK}/${name}.txt" "${values}\n")
    message(STATUS "${name}: exit status ${rc}\n${values}")
endforeach()
endforeach()
