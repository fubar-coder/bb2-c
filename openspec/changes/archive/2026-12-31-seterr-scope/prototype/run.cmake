# run.cmake - writes the test sources of the prototype from the *.in files
# and runs them with corpusrun, one emulator session at a time (prototype.md):
#
#   cmake -DBUILD=build/amiga -DWORK=DIR [-DONLY=REGEX] [-DGENERATE=ON]
#         -P openspec/changes/archive/2026-12-31-seterr-scope/prototype/run.cmake
#
# BUILD: a finished build of the preset amiga; WORK: the directory for the
# sources and the reports (NAME.log); ONLY: the names of the runs;
# GENERATE: write the sources only.  Names: MODE-CPU, MODE one of
#   unchecked  without runtime error checking
#   checked    with it, Return a literal copy of gosubret: the case
#              registers_return passes if a0 and nothing else is changed
#   checkeda0  the same, but the copy keeps a0 (not in the design)
#   errsoff    with it, everything behind RunErrsOff
#   *control   today's Return and Pop Gosub in place of those of the design;
#              a case passes if the handler of an ended call starts
cmake_minimum_required(VERSION 3.25)
foreach(v BUILD WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "-D${v}= is missing")
    endif()
    get_filename_component(${v} "${${v}}" ABSOLUTE)
endforeach()
set(here "${CMAKE_CURRENT_LIST_DIR}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY "${here}/tests.toml" DESTINATION "${WORK}")

set(failed "")
foreach(mode unchecked checked checkeda0 errsoff
             uncheckedcontrol checkedcontrol errsoffcontrol)
    set(CONTROL 0)
    if(mode MATCHES "control$")
        set(CONTROL 1)
    endif()
    set(SECTION "")
    set(R_RET 0)
    if(mode STREQUAL "checked")
        set(R_RET 256)
    endif()
    if(mode MATCHES "^unchecked")
        set(CHK 0)
        set(RSZ 16)
        set(HEADS_SAVE "")
        set(HEADS_LOAD "")
        set(H_KEEP "")
        set(H_CMP "")
        set(H_LOAD "")
        set(R_A4 "  MOVEA.l #$A4A4A4A5,a4")
        set(R_CMP4 "  CMP.l #$A4A4A4A5,d2")
        set(RET "  JMP p_drop")
        set(POPGOSUB "  Pop Gosub\n  JSR p_drop")
    else()
        set(CHK 1)
        set(RSZ 24)
        set(HEADS_SAVE "  MOVE.l -4(a4),16(a2)\n  MOVE.l -8(a4),20(a2)")
        set(HEADS_LOAD "  MOVE.l 16(a0),-4(a4)\n  MOVE.l 20(a0),-8(a4)")
        set(H_KEEP "  MOVE.l -4(a4),(a0)+\n  MOVE.l -8(a4),(a0)+")
        string(CONCAT H_CMP
            "  MOVEQ #4,d1\n  MOVE.l -4(a4),d0\n  CMP.l (a0)+,d0\n  BNE h_cmp1\n"
            "  MOVEQ #5,d1\n  MOVE.l -8(a4),d0\n  CMP.l (a0)+,d0\n  BNE h_cmp1")
        set(H_LOAD "  MOVE.l (a0)+,-4(a4)\n  MOVE.l (a0)+,-8(a4)")
        set(R_A4 "")
        set(R_CMP4 "  CMP.l r_a4,d2")
        set(GOSUBRET p_gosubret)
        if(mode STREQUAL "checkeda0")
            set(GOSUBRET p_gosubretk)
        endif()
        set(RET "  JSR ${GOSUBRET}\n  RTS")
        set(POPGOSUB "  JSR p_gosubpop")
        if(mode MATCHES "^errsoff")
            set(SECTION "RunErrsOff")
            set(RET "  MOVE.l 4(a7),-4(a4)\n  MOVE.l (a7)+,(a7)\n  JMP p_drop")
            set(POPGOSUB "  Pop Gosub\n  JSR p_drop")
        endif()
    endif()
    if(CONTROL)
        set(RET "  Return")
        set(POPGOSUB "  Pop Gosub")
    endif()
    math(EXPR LAST "8+7*${RSZ}")
    math(EXPR BLOCK "8+8*${RSZ}")
    math(EXPR KFOR "8+4*${CHK}")

    set(CHECKED "")
    set(REGISTERS "")
    set(MIXED "")
    if(CHK)
        file(READ "${here}/checked.bas.in" CHECKED)
        if(NOT CONTROL)
            file(READ "${here}/mixed.bas.in" MIXED)
        endif()
    endif()
    if(NOT CONTROL)
        file(READ "${here}/registers.bas.in" REGISTERS)
    endif()
    foreach(part CHECKED REGISTERS MIXED)
        string(CONFIGURE "${${part}}" ${part} @ONLY)
    endforeach()
    file(READ "${here}/runtime.bas.in" RUNTIME)
    string(CONFIGURE "${RUNTIME}" RUNTIME @ONLY)

    foreach(cpu 68000 68040)
        set(name "${mode}-${cpu}")
        if(DEFINED ONLY AND NOT name MATCHES "${ONLY}")
            continue()
        endif()
        if(cpu EQUAL 68000)
            set(ATTN 0)
            set(toml "machine = \"a600\"\n")
        else()
            set(ATTN 15)
            string(CONCAT toml "uae = [\"cpu_type=68040\", \"cpu_model=68040\", "
                "\"fpu_model=68040\", \"cachesize=0\", \"compfpu=false\"]\n")
        endif()
        if(CHK)
            string(APPEND toml "runtime-errors = \"on\"\n")
        endif()
        file(WRITE "${WORK}/${name}.test.toml" "${toml}")
        configure_file("${here}/cases.bas.in" "${WORK}/${name}.test.bas" @ONLY)
        if(GENERATE)
            continue()
        endif()
        execute_process(
            COMMAND "${BUILD}/host/corpus-runner/corpusrun" case
                    --env "${BUILD}/tests/model-env.toml"
                    --source "${WORK}/${name}.test.bas"
            OUTPUT_FILE "${WORK}/${name}.log" ERROR_FILE "${WORK}/${name}.log"
            RESULT_VARIABLE rc)
        message(STATUS "${name}: exit status ${rc}")
        if(rc)
            list(APPEND failed "${name}")
        endif()
    endforeach()
endforeach()
if(failed)
    message(FATAL_ERROR "not passed: ${failed}")
endif()
