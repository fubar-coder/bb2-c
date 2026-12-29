| Calibration controls for direct.h only. Mirror the two membase
| branches, register thunks and plain Exec calls. No block tracking.
.text
.globl _bridge
_bridge:
    bra.w get
    bra.w put
    bra.w gate
get:
    movem.l a0-a1,-(sp)
    jsr take(pc)
    tst.l d0
    movem.l (sp)+,a0-a1
    rts
put:
    movem.l d1/a0,-(sp)
    jsr give(pc)
    movem.l (sp)+,d1/a0
    rts
gate:
    movem.l d1/a0,-(sp)
    jsr give_gate(pc)
    movem.l (sp)+,d1/a0
    rts
take:
    move.l a6,-(sp)
    move.l 4.w,a6
    jsr -198(a6)
    move.l (sp)+,a6
    rts
give:
    move.l a6,-(sp)
    move.l 4.w,a6
    jsr -210(a6)
    move.l (sp)+,a6
    rts
give_gate:
    move.l a6,-(sp)
    move.l 4.w,a6
    jsr -210(a6)
    move.l 4.w,a6
    jsr -132(a6)
    move.l 4.w,a6
    jsr -138(a6)
    move.l (sp)+,a6
    rts
