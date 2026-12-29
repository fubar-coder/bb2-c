# Instrument a private copy of the old source. The counters and marker
# are absent from both libraries used for the cycle measurements.
function(insert_before text instructions)
    string(FIND "${port}" "${text}" pos)
    if(pos LESS 0)
        message(FATAL_ERROR "Missing memlib instruction ${text}")
    endif()
    string(REPLACE "${text}" "${instructions}\n${text}" port "${port}")
    set(port "${port}" PARENT_SCOPE)
endfunction()

insert_before("BLITZ_ASM_ROUTINE(newmem," "static ULONG stats[8] __attribute__((used));")
string(REPLACE "BLITZ_ASM_ROUTINE(newmem," [=[BLITZ_ASM_ROUTINE(newmem,
        "   addq.l #1,_stats\n"]=] port "${port}")
string(REPLACE "BLITZ_ASM_ROUTINE(localloc," [=[BLITZ_ASM_ROUTINE(localloc,
        "   addq.l #1,_stats+4\n"
        "   add.l  d0,_stats+28\n"]=] port "${port}")
insert_before([=["   move.l  4(a1),d0\n"]=] [=["   addq.l #1,_stats+8\n"]=])
insert_before([=["   move.l  4(a2),d0\n"]=] [=["   addq.l #1,_stats+8\n"]=])
insert_before([=["   move.l  (a1)+,d0\n"]=] [=["   addq.l #1,_stats+12\n"]=])
insert_before([=["   jsr     -198(a6)\n"]=] [=["   addq.l #1,_stats+16\n"]=])
insert_before([=["   jsr     -210(a6)\n"]=] [=["   addq.l #1,_stats+24\n"]=])
insert_before([=["   move.l  (sp)+,4(a0)\n"]=] [=["   cmpi.l  #529,(sp)\n"
        "   bne.s   8f\n"
        "   move.l  #_stats,20(a0)\n"
        "8:\n"]=])
file(WRITE "${out}/current.c" "${port}")
run("${cc}" ${flags} -c current.c -o current.o)
set(objects current.o)
