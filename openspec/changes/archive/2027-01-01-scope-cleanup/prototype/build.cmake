# build.cmake - builds the compiler with the runtime of the prototype (prototype.md):
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DVARIANTS=LIST] -P openspec/changes/archive/2027-01-01-scope-cleanup/prototype/build.cmake
#
# The files of the repository are copied to WORK/src-VARIANT, seterrlib.c there replaced by the one
# next to this script, and the compiler built from the copy.  VARIANT: R; on demand the controls,
# each with one rule broken: M1 (recdef writes the address of the head before the record is
# complete) and M2 (the link of the handler comes before that of the Defer below it), which the
# case every_instruction has to find; M3 (an error does not drop the rest of the exit).
# The result: blitz2, blitz2-compiler and tedstub-c in WORK/VARIANT.
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
get_filename_component(top "${here}/../../../../.." ABSOLUTE)
file(READ "${here}/seterrlib.c" runtime)
if(NOT DEFINED VARIANTS)
    set(VARIANTS R)
endif()
foreach(variant IN LISTS VARIANTS)
    set(src "${WORK}/src-${variant}")
    if(NOT EXISTS "${src}/CMakeLists.txt")
        file(MAKE_DIRECTORY "${src}")
        execute_process(COMMAND git -C "${top}" ls-files -z COMMAND tar -C "${top}" --null -T - -cf -
            COMMAND tar -C "${src}" -xf - COMMAND_ERROR_IS_FATAL ANY)
        if(NOT EXISTS "${src}/.cache")
            file(CREATE_LINK "${top}/.cache" "${src}/.cache" SYMBOLIC)
        endif()
    endif()
    set(text "${runtime}")
    if(variant STREQUAL "M1")
        string(REPLACE "DEFERIN(\"a1\")\n\"   move.l  sp,d0" "\"   move.l  a2,-(sp)\\n\"\n\"   lea     data(pc),a2\\n\"\n\"   move.l  a1,4(a2)\\n\"\n\"   movea.l (sp)+,a2\\n\"\nDEFERIN(\"a1\")\n\"   move.l  sp,d0" text "${text}")
    elseif(variant STREQUAL "M2")
        string(REPLACE "\"   move.l  a0,\" PREV \"(a3)\\n\"" "\"   move.l  a3,\" PREV \"(a2)\\n\"\n\"   move.l  a0,\" PREV \"(a3)\\n\"" text "${text}")
    elseif(variant STREQUAL "M3")
        string(REPLACE "move.l  a2,\" ROUTINE \"(a0)" "tst.l   \" ROUTINE \"(a0)" text "${text}")
    endif()
    if(variant MATCHES "^M" AND text STREQUAL runtime)
        message(FATAL_ERROR "${variant}: nothing changed")
    endif()
    file(CONFIGURE OUTPUT "${src}/libs/seterrlib/seterrlib.c" CONTENT "${text}" @ONLY)
    if(NOT EXISTS "${src}/build/amiga/build.ninja")
        execute_process(COMMAND "${CMAKE_COMMAND}" --preset amiga WORKING_DIRECTORY "${src}"
            OUTPUT_FILE "${WORK}/configure-${variant}.log" ERROR_FILE "${WORK}/configure-${variant}.log"
            COMMAND_ERROR_IS_FATAL ANY)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" --build --preset amiga --target blitz2 blitz2-compiler tedstub-c
        WORKING_DIRECTORY "${src}"
        OUTPUT_FILE "${WORK}/build-${variant}.log" ERROR_FILE "${WORK}/build-${variant}.log"
        RESULT_VARIABLE rc)
    if(rc)
        message(FATAL_ERROR "the build of ${variant} failed: ${WORK}/build-${variant}.log")
    endif()
    file(MAKE_DIRECTORY "${WORK}/${variant}")
    foreach(f blitz2 blitz2-compiler tedstub-c)
        file(COPY_FILE "${src}/build/amiga/blitz2/${f}" "${WORK}/${variant}/${f}")
    endforeach()
    file(SIZE "${src}/build/amiga/libs/seterrlib/seterrlib.obj" size)
    file(SIZE "${BUILD}/libs/seterrlib/seterrlib.obj" today)
    message(STATUS "${variant}: seterrlib ${size} bytes as a file, today's ${today}")
endforeach()
