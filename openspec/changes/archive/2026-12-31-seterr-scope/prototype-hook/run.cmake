# run.cmake - runs the prototype of task 1.2 (hook.md) from a build of this
# commit with hook.patch applied:
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DONLY=REGEX] [-DGENERATE=ON]
#         -P openspec/changes/archive/2026-12-31-seterr-scope/prototype-hook/run.cmake
#
# BUILD: the finished build of the preset amiga; WORK: the directory for the
# sources and reports (NAME.log); ONLY: the names of the runs; GENERATE:
# write the sources only.  Names: TEST-SET-MODE-CPU
#   TEST  cases  the cases of ../prototype on the embedded library, then
#                memory.bas.in and port-memlib.bas.in
#         nomem  a program that does not link memlib
#         oom, badfree  an error of memlib with no live handler
#         today  the SetErr of today, where the libraries do not fit together
#   SET   port, cd          the library sets
#         cd+errtrap, cd+memlib       the CD's with one library of the port
#         port+ab3mem, port+cderr     the port's with AmiBlitz 3's memlib,
#                                     with the CD's errtraplib
#   MODE  unchecked, checked, errsoff (behind RunErrsOff)
#   CPU   68000 (a600), 68020 (a1200)
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
set(first "${here}/../prototype")
get_filename_component(top "${here}/../../../../.." ABSOLUTE)
set(cd "${top}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2")
set(ab3 "${top}/archive/bernd/ab3/AmiBlitz3full_beta4/AmiBlitz3/BlitzLibs/AcidLibs")
set(blitzlib "${BUILD}/host/tools/blitzlib/blitzlib")
file(MAKE_DIRECTORY "${WORK}/sets")
file(COPY "${first}/tests.toml" DESTINATION "${WORK}")

function(run)
    execute_process(COMMAND ${ARGN} COMMAND_ERROR_IS_FATAL ANY OUTPUT_QUIET)
endfunction()
# the library sets.  A library of another set goes in front: the compiler
# takes the first library of a number (findlib, looktoke), so the rest of the
# file need not be taken apart
function(library_set name base front from number)
    set(acid "${BUILD}/blitz2/acidlibs")
    set(def "${BUILD}/blitz2/deflibs")
    if(base STREQUAL "cd")
        set(acid "${cd}/ACIDLIBS")
        set(def "${cd}/DEFLIBS")
    endif()
    if(front)
        set(lib "${WORK}/sets/${name}.obj")
        run("${blitzlib}" extract "${from}" ${number} "${lib}")
        run("${blitzlib}" join "${WORK}/sets/${name}.head" "${lib}")
        # a BigLib ends with a long 0: cut it off the first
        file(SIZE "${WORK}/sets/${name}.head" size)
        math(EXPR size "${size}-4")
        execute_process(COMMAND head -c ${size} "${WORK}/sets/${name}.head"
            COMMAND cat - "${acid}" OUTPUT_FILE "${WORK}/sets/${name}.acidlibs"
            COMMAND_ERROR_IS_FATAL ANY)
        set(acid "${WORK}/sets/${name}.acidlibs")
    endif()
    file(READ "${BUILD}/tests/model-env.toml" env)
    string(REGEX REPLACE "\nclib-acidlibs = [^\n]*" "\nclib-acidlibs = \"${acid}\"" env "${env}")
    string(REGEX REPLACE "\nclib-deflibs = [^\n]*" "\nclib-deflibs = \"${def}\"" env "${env}")
    string(REGEX REPLACE "\nwork = [^\n]*" "\nwork = \"${WORK}/runs/${name}\"" env "${env}")
    file(WRITE "${WORK}/sets/${name}.env.toml" "${env}")
endfunction()
library_set(port port OFF "" 0)
library_set(cd cd OFF "" 0)
library_set(cd+errtrap cd ON "${BUILD}/blitz2/acidlibs" 64040)
library_set(cd+memlib cd ON "${BUILD}/blitz2/acidlibs" 65530)
library_set(port+ab3mem port ON "${ab3}" 65530)
library_set(port+cderr port ON "${cd}/ACIDLIBS" 64040)

set(failed "")
# compiles SOURCE with the set and mode of the loop under volamos and looks
# for the code of memlib in the executable: movem.l a0-a1/a6,-(sp), which
# every memlib has in localloc and no other library
function(linked source expected)
    set(vol "${WORK}/link")
    file(REMOVE_RECURSE "${vol}")
    file(MAKE_DIRECTORY "${vol}")
    file(COPY_FILE "${BUILD}/blitz2/blitz2-compiler" "${vol}/blitz2-compiler")
    foreach(lib acidlibs deflibs)
        file(STRINGS "${WORK}/sets/${set}.env.toml" from REGEX "^clib-${lib} = ")
        string(REGEX REPLACE "^[^\"]*\"([^\"]*)\".*" "\\1" from "${from}")
        file(COPY_FILE "${from}" "${vol}/${lib}")
    endforeach()
    file(COPY_FILE "${source}" "${vol}/t.bas")
    set(release -r)
    if(CHK)
        set(release "")
    endif()
    execute_process(
        COMMAND volamos --no-config --volumes-dir "${WORK}/link.sys" -V "WORK:${vol}"
                -a "blitz2:WORK:" --libs-dir "${BUILD}/tools/mathffplib/libs"
                "${vol}/blitz2-compiler" -s WORK:t.bas -e WORK:t ${release}
        OUTPUT_QUIET RESULT_VARIABLE rc)
    set(found "not compiled")
    if(NOT rc AND EXISTS "${vol}/t")
        file(READ "${vol}/t" code HEX)
        string(FIND "${code}" 48e700c2 at)
        set(found OFF)
        if(NOT at EQUAL -1)
            set(found ON)
        endif()
        file(SIZE "${vol}/t" size)
    endif()
    get_filename_component(file "${source}" NAME)
    message(STATUS "${name}, ${file}: ${size} bytes, memlib: ${found}")
    if(NOT found STREQUAL expected)
        set(failed "${failed};link-${name}" PARENT_SCOPE)
    endif()
endfunction()
function(test_run name set)
    if(GENERATE)
        return()
    endif()
    execute_process(
        COMMAND "${BUILD}/host/corpus-runner/corpusrun" case
                --env "${WORK}/sets/${set}.env.toml" --source "${WORK}/${name}.test.bas"
        OUTPUT_FILE "${WORK}/${name}.log" ERROR_FILE "${WORK}/${name}.log"
        RESULT_VARIABLE rc)
    message(STATUS "${name}: exit status ${rc}")
    if(rc)
        set(failed "${failed};${name}" PARENT_SCOPE)
    endif()
endfunction()

foreach(set port cd cd+errtrap cd+memlib port+ab3mem port+cderr)
foreach(mode unchecked checked errsoff)
foreach(cpu 68000 68020)
    if(set MATCHES "[+]" AND (cpu EQUAL 68000 OR mode STREQUAL "errsoff"))
        continue()                      # the mixtures: the A1200 only
    endif()
    # ---- which library is the port's
    set(CDERR 0)
    set(NOTLIVE 1)
    set(NOTLIVEWAY 1A)
    if(set MATCHES "^(cd|cd[+]memlib|port[+]cderr)$")
        set(CDERR -1)
        set(NOTLIVE 2)
        set(NOTLIVEWAY 1B)
    endif()
    set(LISTS -1)
    set(FREED 0)
    set(K_INIT "")
    set(portmem OFF)
    if(set MATCHES "^(port|port[+]cderr|cd[+]memlib)$")
        set(portmem ON)
        set(LISTS 1)
        set(FREED 22)
        # memlib's newmem begins with move.l firstdata(pc),a1
        string(CONCAT K_INIT "  JMP k_init1\n.t_newmem\n  TokeJsr $c004\n.k_init1\n"
            "  MOVEA.l t_newmem+2,a0\n  MOVE.w 2(a0),d0\n  EXT.l d0\n"
            "  LEA 2(a0),a0\n  ADDA.l d0,a0\n  MOVE.l a0,k_fd")
    endif()
    # ---- the mode, as ../prototype/run.cmake
    set(CONTROL 0)
    set(R_RET 0)
    set(RSZ 24)
    string(CONCAT SECTION
        "Function.l clrproc{adr}               ; the first use of the runtime\n"
        "  MOVE.w #0,-(a7)\n  MOVE.w #0,-(a7)\n  TokeJsr $d801\n  ADDQ.l #4,a7\n"
        "  GetReg a0,adr\n  JSR (a0)\n  PutReg d0,n\n  Function Return n\nEnd Function\n")
    if(mode STREQUAL "unchecked")
        set(CHK 0)
        set(H_KEEP "")
        set(H_CMP "")
        set(H_LOAD "")
        set(R_A4 "  MOVEA.l #$A4A4A4A5,a4")
        set(R_CMP4 "  CMP.l #$A4A4A4A5,d2")
        set(RET "  JMP p_drop")
        set(POPGOSUB "  Pop Gosub\n  JSR p_drop")
        set(GOSUBRET "")
    else()
        set(CHK 1)
        set(H_KEEP "  MOVE.l -4(a4),(a0)+\n  MOVE.l -8(a4),(a0)+")
        string(CONCAT H_CMP
            "  MOVEQ #4,d1\n  MOVE.l -4(a4),d0\n  CMP.l (a0)+,d0\n  BNE h_cmp1\n"
            "  MOVEQ #5,d1\n  MOVE.l -8(a4),d0\n  CMP.l (a0)+,d0\n  BNE h_cmp1")
        set(H_LOAD "  MOVE.l (a0)+,-4(a4)\n  MOVE.l (a0)+,-8(a4)")
        set(R_A4 "")
        set(R_CMP4 "  CMP.l r_a4,d2")
        set(GOSUBRET p_gosubretk)
        set(RET "  JSR p_gosubretk\n  RTS")
        set(POPGOSUB "  JSR p_gosubpop")
        if(mode STREQUAL "errsoff")
            string(APPEND SECTION "RunErrsOff")
            set(RET "  MOVE.l 4(a7),-4(a4)\n  MOVE.l (a7)+,(a7)\n  JMP p_drop")
            set(POPGOSUB "  Pop Gosub\n  JSR p_drop")
        endif()
    endif()
    math(EXPR KFOR "8+4*${CHK}")
    if(cpu EQUAL 68000)
        set(ATTN 0)
        set(toml "machine = \"a600\"\n")
    else()
        set(ATTN 3)
        set(toml "")
    endif()
    if(CHK)
        string(APPEND toml "runtime-errors = \"on\"\n")
    endif()
    string(REPLACE "+" "_" sname "${set}")

    # ---- a mixture in which no SetErr works, today's neither
    if(set STREQUAL "cd+errtrap" AND CHK)
        set(name "today-${sname}-${mode}-${cpu}")
        if(NOT DEFINED ONLY OR name MATCHES "${ONLY}")
            file(COPY_FILE "${here}/today.bas.in" "${WORK}/${name}.test.bas")
            file(WRITE "${WORK}/${name}.test.toml" "${toml}")
            test_run(${name} ${set})
        endif()
        continue()
    endif()

    # ---- the cases
    set(name "cases-${sname}-${mode}-${cpu}")
    if(NOT DEFINED ONLY OR name MATCHES "${ONLY}")
        foreach(part REGISTERS MEMORY MIXED)
            set(${part} "")
        endforeach()
        if(portmem)
            file(READ "${here}/port-memlib.bas.in" MEMORY)
            string(CONFIGURE "${MEMORY}" MEMORY @ONLY)
        endif()
        file(READ "${here}/memory.bas.in" memory)
        string(CONFIGURE "${memory}" memory @ONLY)
        file(READ "${first}/registers.bas.in" REGISTERS)
        # the library's own data are not to be seen from the program
        string(REGEX REPLACE "\n[^\n]*(p_allocs|p_top|p_first|blocks_for|\"newest\"|\"empty\")[^\n]*" ""
            REGISTERS "${REGISTERS}")
        string(CONFIGURE "${REGISTERS}" REGISTERS @ONLY)
        if(CHK)
            file(READ "${first}/mixed.bas.in" MIXED)
            string(CONFIGURE "${MIXED}" MIXED @ONLY)
        endif()
        string(APPEND MIXED "\n${memory}")
        file(READ "${here}/library.bas.in" RUNTIME)
        string(CONFIGURE "${RUNTIME}" RUNTIME @ONLY)
        file(READ "${first}/cases.bas.in" cases)
        string(REGEX REPLACE "\n[^\n]*(p_allocs|\"blocks\")[^\n]*" "" cases "${cases}")
        # the old trap handler is in errtraplib's data
        string(REPLACE "  MOVE.l p_old,d0\n" "  MOVEA.l p_oldat,a0\n  MOVE.l (a0),d0\n" cases "${cases}")
        string(REPLACE "  MOVE.l #nh_old,p_old\n" "  MOVE.l #nh_old,(a0)\n" cases "${cases}")
        string(REPLACE "  MOVE.l nh_keep,p_old\n"
            "  MOVEA.l p_oldat,a0\n  MOVE.l nh_keep,(a0)\n" cases "${cases}")
        if(CDERR)                       # the CPU's vector: no trap number
            string(REPLACE "  CMPI.l #32,(a7)\n  BEQ nh_old1\n" "  BRA nh_old1\n" cases "${cases}")
            string(REPLACE "MOVE.l (a7)+,nh_num" "MOVE.l #32,nh_num" cases "${cases}")
        endif()
        string(CONFIGURE "${cases}" cases @ONLY)
        file(WRITE "${WORK}/${name}.test.bas" "${cases}")
        file(WRITE "${WORK}/${name}.test.toml" "${toml}")
        test_run(${name} ${set})
    endif()

    # ---- the program without memlib
    if(CHK)
        set(DROP $d803)
        set(RET "  JSR t_drop1\n  RTS")
    else()
        set(DROP $d802)
        set(RET "  JMP t_drop1")
    endif()
    set(name "nomem-${sname}-${mode}-${cpu}")
    if(NOT mode STREQUAL "errsoff" AND (NOT DEFINED ONLY OR name MATCHES "${ONLY}"))
        file(MAKE_DIRECTORY "${WORK}/${name}.test")
        set(STRING "")
        configure_file("${here}/nomem.bas.in" "${WORK}/${name}.test/child.bas" @ONLY)
        file(COPY_FILE "${here}/nomem.test.bas.in" "${WORK}/${name}.test.bas")
        file(WRITE "${WORK}/${name}.test.toml" "${toml}\n[data]\n\"child.bas\" = \"basic-compile\"\n")
        linked("${WORK}/${name}.test/child.bas" OFF)
        test_run(${name} ${set})
        # the control: a string in a procedure brings memlib in
        string(CONCAT STRING "Statement str{s$}\n  u$=s$\nEnd Statement\n  str{\"x\"}\n")
        configure_file("${here}/nomem.bas.in" "${WORK}/${name}.string.bas" @ONLY)
        linked("${WORK}/${name}.string.bas" ON)
    endif()

    # ---- an error of memlib that no handler takes
    if(CHK AND portmem AND mode STREQUAL "checked")
        foreach(test oom badfree)
            set(name "${test}-${sname}-${mode}-${cpu}")
            if(DEFINED ONLY AND NOT name MATCHES "${ONLY}")
                continue()
            endif()
            set(TOKEN $c000)
            set(MESSAGE "Out of Memory!")
            if(test STREQUAL "badfree")
                set(TOKEN $c003)
                set(MESSAGE "Unable to Free Memory")
            endif()
            configure_file("${here}/oom.bas.in" "${WORK}/${name}.test.bas" @ONLY)
            file(WRITE "${WORK}/${name}.test.toml" "${toml}runwrap = \"@INJECT@|track\"\n\n[asserts]\n"
                "inject = \"contains \\\"inject: track: 0 allocations left, 0 bytes\\\"\"\n")
            test_run(${name} ${set})
        endforeach()
    endif()
endforeach()
endforeach()
endforeach()
if(failed)
    message(FATAL_ERROR "not passed: ${failed}")
endif()
