# run.cmake - runs the cases of the prototype (prototype.md), after build.cmake:
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DVARIANT=R] [-DONLY=off|on] [-DCASE=NAME]
#         [-DGENERATE=ON] -P openspec/changes/archive/2027-01-01-scope-cleanup/prototype/run.cmake
#
# Machines: a500 (68000, Kickstart 1.3), a600 (68000, Kickstart 3.1), a1200 (68020, 3.1); each
# without and with runtime error checking.  The report: WORK/cases-MODE.log.
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
if(NOT DEFINED VARIANT)
    set(VARIANT R)
endif()
set(case "")
if(DEFINED CASE)
    set(case --case ${CASE})
endif()
file(WRITE "${WORK}/tests.toml" "root = true\n")
file(READ "${BUILD}/tests/model-env.toml" env)
foreach(f blitz2 blitz2-compiler)
    string(REGEX REPLACE "\n${f} = [^\n]*" "\n${f} = \"${WORK}/${VARIANT}/${f}\"" env "${env}")
endforeach()
string(REGEX REPLACE "\nwork = [^\n]*" "\nwork = \"${WORK}/runs\"" env "${env}")
file(WRITE "${WORK}/env.toml" "${env}")
file(READ "${here}/macros.bas" macros)
file(READ "${here}/cases.bas.in" cases)
# the handler has started as before: checks have to stand in the case itself
string(CONCAT same "  !CheckEq{sp1-sp0,0,\"a7\"}\n  !CheckEq{fp1-fp0,0,\"a4\"}\n"
    "  !CheckEq{gp1-gp0,0,\"a5\"}\n  !CheckEq{sb1-sb0,0,\"string_area\"}\n"
    "  !CheckEq{h,1,\"started_once\"}\n")
string(REPLACE "@SAME@" "${same}" cases "${cases}")
set(failed "")
foreach(mode off on)
    if(DEFINED ONLY AND NOT mode STREQUAL ONLY)
        continue()
    endif()
    set(CHK4 0)
    if(mode STREQUAL "on")
        set(CHK4 4)
    endif()
    math(EXPR kfor "8+${CHK4}")
    string(REPLACE "8+@CHK4@" "${kfor}" text "${cases}")
    file(WRITE "${WORK}/cases-${mode}.test.bas" "${macros}${text}")
    file(WRITE "${WORK}/cases-${mode}.test.toml" "runtime-errors = \"${mode}\"\nhang-after = 40\n[matrix]\n"
        "machine = [\"a500\", \"a600\", \"a1200\"]\n")
    if(GENERATE)
        continue()
    endif()
    execute_process(
        COMMAND "${BUILD}/host/corpus-runner/corpusrun" case --env "${WORK}/env.toml"
                --source "${WORK}/cases-${mode}.test.bas" ${case}
        OUTPUT_FILE "${WORK}/cases-${mode}.log" ERROR_FILE "${WORK}/cases-${mode}.log"
        RESULT_VARIABLE rc)
    message(STATUS "cases, runtime error checking ${mode}: exit status ${rc}")
    if(rc)
        list(APPEND failed ${mode})
    endif()
endforeach()
if(failed)
    message(FATAL_ERROR "not passed: ${failed}")
endif()
