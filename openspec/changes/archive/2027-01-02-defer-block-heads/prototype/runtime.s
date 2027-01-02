| runtime.s - prototype of the runtime for the Defer block: a head and N places for each call.  For
| its size and its cycles (prototype.md); one position independent piece, the entries in a table in front.
| The rules themselves are checked on the model (../model/model.md), not with this code.
|
| At the start of the variable area of a program that has a Defer or a SetErr that counts:
|   GTOPP(a5)  P of the newest block that is not in a frame: that of a call by Gosub or the main one
|   GTOP(a5)   that block
|   PTOP(a5)   the newest block in a frame: its last place + 1 (odd); -1: none
|   INTS(a5)   a byte: the program has a SetInt routine
|   CHK(a5)    a byte: runtime error checking
|   HDL(a5)    a byte: 0: a block has no place for a handler, 1: one, -1: several
|   then the block of the main program and the store for the calls by Gosub.
| Such a block from its base B:
|   B-4N..B-4  the places, place 0 at B-4; further in = lower.  The address of a routine or 0
|   B+0        the block before it, 0: none (the main program's)
|   B+4        P, the stack pointer of its call
|   B+8        the block behind it, 0: none yet
|   B+12       the places for handlers: address, message, a7 (with checking the two list heads)
| Its a4 is that of the next block in a frame further out: a subroutine of a procedure; else the root.
| A block in a frame: the link (odd) at a fixed distance below a4, the places below it.
| In front of the code of a handler: the word -4 * the number of places that are not in a block
| inside its own.
        .equ    GTOPP,-32768
        .equ    GTOP,-32764
        .equ    PTOP,-32760
        .equ    INTS,-32756
        .equ    CHK,-32755
        .equ    HDL,-32754
        .equ    BP,4
        .equ    NEXT,8
        .equ    BH,12

        .text
entries:
        bra.w   recinit                 |  0
        bra.w   recfinit                |  4
        bra.w   recadd                  |  8  Defer, the place known
        bra.w   recfind                 | 12  Defer, the place looked for
        bra.w   recset                  | 16
        bra.w   recone                  | 20  the end of a block with one Defer
        bra.w   recblk                  | 24  with several
        bra.w   recclh                  | 28  the handler of a block goes
        bra.w   recout                  | 32  the end of a block with others in it still open
        bra.w   recend                  | 36  End SetErr, ErrFail
        bra.w   recdrop                 | 40  Return, behind the test
        bra.w   recret                  | 44  with checking
        bra.w   recpop                  | 48
        bra.w   reccall                 | 52
        bra.w   recproc                 | 56  end of a procedure with subroutines of its own
        bra.w   recrun                  | 60  several places at a constant address
        bra.w   recsrch                 | 64  a place looked for at a constant address
        bra.w   recall                  | 68
        bra.w   recctrlc                | 72
        bra.w   choose                  | 76
        bra.w   live                    | 80
        bra.w   reccut                  | 84  debuglib: a line of direct mode has failed

data:
proga5: .long   0
root:   .long   0
last:   .long   0                       | the message of the last error taken
taker:  .long   0                       | the place of the handler that takes the error
takerb: .long   0                       | its block
again:  .long   0
membase: .long  0
sbaseat: .long  0
sbase:  .long   0
ctrlc:  .long   0
pieces: .long   0
nmain:  .word   0                       | bytes of the places of the main program's block
nstore: .word   0                       | of a block of the store
hend:   .word   0                       | behind the last handler, from B
hsize:  .word   0
bsize:  .word   0
mode:   .byte   0
debug:  .byte   0
nomem:  .asciz  "Out of Memory!"
        .even
noret:  .asciz  "Return without Gosub"
        .even

        .macro  unless_system reg,on
        movea.l 4.w,\reg
        cmpa.l  58(\reg),%sp
        bcs.s   \on
        cmpa.l  54(\reg),%sp
        bhi.s   \on
        .endm

| ------------------------------------------------------------------ start and end
| from 28(sp): flags, sethook, the string base, memlib, ctrlcend, as today; A7 of the main program,
| its block, the store (0: none), nmain.nstore, hend.hsize
recinit:
        movem.l %d0-%d1/%a0-%a3,-(%sp)
        lea     data(%pc),%a3
        move.l  %a5,(%a3)
        move.l  %a4,root-data(%a3)
        clr.l   last-data(%a3)
        clr.l   pieces-data(%a3)
        move.l  44(%sp),ctrlc-data(%a3)
        btst    #1,31(%sp)
        sne     debug-data(%a3)
        btst    #2,31(%sp)
        sne     INTS(%a5)
        btst    #0,31(%sp)
        sne     CHK(%a5)
        move.l  60(%sp),nmain-data(%a3)
        move.l  64(%sp),hend-data(%a3)
        move.w  hend(%pc),%d0
        subi.w  #BH,%d0
        sne     %d1
        sub.w   hsize(%pc),%d0
        bgt.s   5f
        neg.b   %d1
5:      move.b  %d1,HDL(%a5)
        movea.l 52(%sp),%a1
        moveq   #-1,%d0
        move.l  %d0,PTOP(%a5)
        move.l  48(%sp),%d0
        move.l  %d0,GTOPP(%a5)
        move.l  %a1,GTOP(%a5)
        clr.l   (%a1)
        move.l  %d0,BP(%a1)
        clr.l   NEXT(%a1)
        move.w  nstore(%pc),%d0
        add.w   hend(%pc),%d0
        move.w  %d0,bsize-data(%a3)
        move.l  56(%sp),%d0
        beq.s   1f
        movea.l %d0,%a0
        bsr.s   chain
1:      move.l  40(%sp),%d0
        move.l  %d0,membase-data(%a3)
        beq.s   2f
        movea.l %d0,%a1
        lea     live(%pc),%a0
        jsr     20(%a1)
2:      move.l  36(%sp),%d0
        move.l  %d0,sbaseat-data(%a3)
        beq.s   3f
        movea.l %d0,%a1
        move.l  (%a1),sbase-data(%a3)
3:      move.l  32(%sp),%d0
        seq     mode-data(%a3)
        beq.s   4f
        movea.l %d0,%a1
        lea     choose(%pc),%a0
        jsr     (%a1)
4:      movem.l (%sp)+,%d0-%d1/%a0-%a3
        rts

| eight empty blocks from a0 on behind the block a1, the last one; changes d1, a0, a1
chain:
        moveq   #7,%d1
        adda.w  nstore(%pc),%a0         | the base of the first
1:      move.l  %a0,NEXT(%a1)
        move.l  %a1,(%a0)
        movea.l %a0,%a1
        adda.w  bsize(%pc),%a0
        dbf     %d1,1b
        clr.l   NEXT(%a1)
        rts

recfinit:
        movem.l %d0-%d1/%a0-%a2/%a6,-(%sp)
        movea.l 4.w,%a6
        move.l  pieces(%pc),%d0
1:      beq.s   2f
        movea.l %d0,%a1
        movea.l (%a1),%a2
        bsr.s   piece
        jsr     -210(%a6)               | FreeMem
        move.l  %a2,%d0
        bra.s   1b
2:      movem.l (%sp)+,%d0-%d1/%a0-%a2/%a6
        rts
| d0 = the bytes of a piece: a link and eight blocks
piece:
        move.w  bsize(%pc),%d0
        ext.l   %d0
        lsl.l   #3,%d0
        addq.l  #4,%d0
        rts

| ------------------------------------------------------- statements a Gosub can run
| Defer: a1 = P, a0 = the routine, d0.w = its place, from B
recadd:
        cmpa.l  GTOPP(%a5),%a1
        bne.s   2f
        movea.l GTOP(%a5),%a1
1:      move.l  %a0,(%a1,%d0.w)
        rts
2:      bcc.s   3f
        tst.b   INTS(%a5)
        bne.s   3f
        move.l  %a2,-(%sp)              | the usual case: the first one of its call
        movea.l GTOP(%a5),%a2
        movea.l NEXT(%a2),%a2
        cmpa.w  #0,%a2
        beq.s   4f
        move.l  %a0,(%a2,%d0.w)
        move.l  %a1,BP(%a2)
        move.l  %a1,GTOPP(%a5)
        move.l  %a2,GTOP(%a5)
        movea.l (%sp)+,%a2
        rts
4:      movea.l (%sp)+,%a2
3:      bsr.w   take
        bne.s   1b
none:
        cmpa.w  #0,%a1
        bne.s   5f                      | the system stack: nothing is registered
        jsr     (%a0)                   | no memory: it runs at once
nomemory:
        move.l  #nomem-entries,%d0      | in the library: move.l #nomem,d0
        trap    #0
5:      rts
| the same, the place looked for: d0.w = the first place of its block, from B
recfind:
        cmpa.l  GTOPP(%a5),%a1
        beq.s   1f
        bsr.s   take
        beq.s   none
1:      movea.l GTOP(%a5),%a1
        lea     4(%a1,%d0.w),%a1
| at a constant address: a0 = the routine, a1 = 4 above the first place of its block, d1.w = how many
| it has - 1.  Reached again it keeps its place.  None free, which only an assembler jump can leave
| behind: it takes the last one
recsrch:
1:      move.l  -(%a1),%d0
        beq.s   2f
        cmp.l   %a0,%d0
        dbeq    %d1,1b
2:      move.l  %a0,(%a1)
        rts

| SetErr: a1 = P, a0 = the handler, d0.w = its place, from B.  A7 of the statement is 4(sp)
recset:
        cmpa.l  GTOPP(%a5),%a1
        bcc.s   3f
        tst.b   INTS(%a5)
        bne.s   4f
        move.l  %a2,-(%sp)              | the first one of its call
        movea.l GTOP(%a5),%a2
        movea.l NEXT(%a2),%a2
        cmpa.w  #0,%a2
        beq.s   5f
        move.l  %a1,BP(%a2)
        move.l  %a1,GTOPP(%a5)
        move.l  %a2,GTOP(%a5)
        movea.l %a2,%a1
        movea.l (%sp)+,%a2
1:      adda.w  %d0,%a1
        move.l  %a0,(%a1)+
        clr.l   (%a1)+
        lea     4(%sp),%a0
        move.l  %a0,(%a1)+
        tst.b   CHK(%a5)
        beq.s   2f
        move.l  -4(%a4),(%a1)+
        move.l  -8(%a4),(%a1)+
2:      rts
3:      bne.s   4f
        movea.l GTOP(%a5),%a1
        bra.s   1b
5:      movea.l (%sp)+,%a2
4:      bsr.s   take
        bne.s   1b
        cmpa.w  #0,%a1
        beq.w   nomemory
        rts

| the block of the call P = a1 that has none: a1 = it, NE; EQ: a1 = 0: no memory, else the system
| stack.  Keeps the others
take:
        tst.b   INTS(%a5)
        bne.s   5f
1:      cmpa.l  GTOPP(%a5),%a1
        bcc.s   8f
2:      move.l  %a2,-(%sp)
        movea.l GTOP(%a5),%a2
        move.l  NEXT(%a2),-(%sp)
        beq.s   6f
3:      movea.l (%sp)+,%a2
        move.l  %a1,BP(%a2)
        move.l  %a1,GTOPP(%a5)
        move.l  %a2,GTOP(%a5)
        movea.l %a2,%a1
        movea.l (%sp)+,%a2
        cmpa.w  #0,%a1
        rts
8:      bsr.s   stale
        cmpa.l  GTOPP(%a5),%a1
        bne.s   2b
        movea.l GTOP(%a5),%a1
        cmpa.w  #0,%a1
        rts
5:      move.l  %a1,-(%sp)
        unless_system %a1,7f
        addq.l  #4,%sp
        cmp.w   %d0,%d0
        rts
7:      movea.l (%sp)+,%a1
        bra.s   1b
6:      bsr.s   grow
        bne.s   3b
        addq.l  #4,%sp
        movea.l (%sp)+,%a2
        suba.l  %a1,%a1
        cmpa.w  #0,%a1
        rts

| a new piece behind the block a2, the last one: 4(sp) = its first block, EQ: no memory
grow:
        movem.l %d0-%d1/%a0-%a1/%a6,-(%sp)
        bsr.w   piece
        move.l  #0x10001,%d1
        movea.l 4.w,%a6
        jsr     -198(%a6)               | AllocMem
        tst.l   %d0
        beq.s   1f
        movea.l %d0,%a0
        move.l  pieces(%pc),(%a0)
        lea     pieces(%pc),%a1
        move.l  %d0,(%a1)
        addq.l  #4,%a0
        movea.l %a2,%a1
        bsr.w   chain
        move.l  NEXT(%a2),24(%sp)
1:      movem.l (%sp)+,%d0-%d1/%a0-%a1/%a6
        tst.l   4(%sp)
        rts

| the blocks with P below a1 go without running: their calls have ended.  Keeps all registers
stale:
        movem.l %a0/%a2,-(%sp)
1:      cmpa.l  GTOPP(%a5),%a1
        bls.s   4f
        movea.l GTOP(%a5),%a2
        tst.l   (%a2)
        beq.s   4f                      | the main program's
        movea.l %a2,%a0
        suba.w  nstore(%pc),%a0
2:      cmpa.l  %a2,%a0
        bcc.s   3f
        clr.l   (%a0)+
        bra.s   2b
3:      bsr.s   give
        bra.s   1b
4:      movem.l (%sp)+,%a0/%a2
        rts
| the newest block a0, whose places are empty, is free again, its handlers go.  Changes a0
give:
        tst.b   HDL(%a5)
        bmi.s   2f
        beq.s   1f
        clr.l   BH(%a0)
1:      movea.l (%a0),%a0
        move.l  BP(%a0),GTOPP(%a5)
        move.l  %a0,GTOP(%a5)
        rts
2:      move.l  %d0,-(%sp)
        move.w  hend(%pc),%d0
3:      sub.w   hsize(%pc),%d0
        clr.l   (%a0,%d0.w)
        cmpi.w  #BH,%d0
        bne.s   3b
        move.l  (%sp)+,%d0
        bra.s   1b

| a1 = P: EQ: the newest block is that of this call; NE: it has none.  Keeps the registers
mine:
        cmpa.l  GTOPP(%a5),%a1
        bls.s   2f                      | EQ: this one; below: none
        tst.b   INTS(%a5)
        beq.s   1f
        move.l  %a1,-(%sp)
        unless_system %a1,3f
        addq.l  #4,%sp
        tst.b   INTS(%a5)               | NE
        rts
3:      movea.l (%sp)+,%a1
1:      bsr.w   stale
        cmpa.l  GTOPP(%a5),%a1
2:      rts

| The end of a block with one Defer: 4(sp) = K.w, its place from B.w
recone:
        movem.l %d0/%a0-%a1,-(%sp)
        lea     20(%sp),%a1
        adda.w  16(%sp),%a1
        cmpa.l  GTOPP(%a5),%a1
        bne.s   3f
1:      movea.l GTOP(%a5),%a1
        adda.w  18(%sp),%a1
        move.l  (%a1),%d0
        beq.s   2f
        clr.l   (%a1)
        movea.l %d0,%a0
        jsr     (%a0)
2:      movem.l (%sp)+,%d0/%a0-%a1
        rts
3:      bsr.s   mine
        beq.s   1b
        bra.s   2b
| the same with several places: 4(sp) = K.w, 6(sp) = the place furthest in, from B.w, 8(sp) = n.w
recblk:
        movem.l %d0-%d1/%a0-%a1,-(%sp)
        lea     26(%sp),%a1
        adda.w  20(%sp),%a1
        bsr.s   mine
        bne.s   1f
        movea.l GTOP(%a5),%a0
        adda.w  22(%sp),%a0
        move.w  24(%sp),%d1
        bsr.s   run
1:      movem.l (%sp)+,%d0-%d1/%a0-%a1
        rts
| what is in the d1.w places from a0 (the one furthest in) upwards runs; changes d0, d1, a0
run:
1:      move.l  (%a0)+,%d0
        beq.s   2f
        clr.l   -4(%a0)
        move.l  %a0,-(%sp)
        move.w  %d1,-(%sp)
        movea.l %d0,%a0
        jsr     (%a0)
        move.w  (%sp)+,%d1
        movea.l (%sp)+,%a0
2:      subq.w  #1,%d1
        bne.s   1b
        rts
| the same at a constant address: 4(sp) = n.w, 6(sp) = the address; keeps all without a Defer
recrun:
        movem.l %d0-%d1/%a0,-(%sp)
        move.w  16(%sp),%d1
        movea.l 18(%sp),%a0
        bsr.s   run
        movem.l (%sp)+,%d0-%d1/%a0
        rts
| the end of a block with a handler that holds others left open: 4(sp) = K.w, 6(sp) = the place furthest
| in, from B.w, 8(sp) = n.w, 10(sp) = the handler's place, from B.w.  Those further in go as well
recout:
        movem.l %d0-%d1/%a0-%a2,-(%sp)
        lea     32(%sp),%a1
        adda.w  24(%sp),%a1
        bsr.w   mine
        bne.s   4f
        move.w  28(%sp),%d1
        beq.s   3f
        movea.l GTOP(%a5),%a0
        adda.w  26(%sp),%a0
1:      tst.l   (%a0)+
        beq.s   2f
        move.l  %a0,-(%sp)
        move.w  %d1,-(%sp)
        subq.l  #4,%a0
        bsr.w   one
        move.w  (%sp)+,%d1
        movea.l (%sp)+,%a0
2:      subq.w  #1,%d1
        bne.s   1b
3:      movea.l GTOP(%a5),%a1
        move.w  hend(%pc),%d0
5:      sub.w   hsize(%pc),%d0
        cmp.w   30(%sp),%d0
        blt.s   4f
        clr.l   (%a1,%d0.w)
        bra.s   5b
4:      movem.l (%sp)+,%d0-%d1/%a0-%a2
        rts

| the handler of the block goes: 4(sp) = K.w, its place from B.w
recclh:
        move.l  %a1,-(%sp)
        lea     12(%sp),%a1
        adda.w  8(%sp),%a1
        bsr.w   mine
        bne.s   1f
        movea.l GTOP(%a5),%a1
        adda.w  10(%sp),%a1
        clr.l   (%a1)
1:      movea.l (%sp)+,%a1
        rts

| End SetErr, ErrFail: 4(sp) = the handler, 8(sp) = K.w, its place from B.w
recend:
        movem.l %d0-%d1/%a0-%a2,-(%sp)
        move.l  last(%pc),-(%sp)        | the handler is at 28, K at 32, the place at 34
        beq.s   8f
        tst.b   INTS(%a5)
        beq.s   1f
        unless_system %a0,1f
        bra.s   9f
1:      lea     36(%sp),%a1
        adda.w  32(%sp),%a1
        bsr.w   mine
        bne.s   9f
        movea.l GTOP(%a5),%a2
        adda.w  34(%sp),%a2
        move.l  (%a2),%d1
        beq.s   9f                      | ClrErr in the handler: the last message
        clr.l   (%a2)
        cmp.l   28(%sp),%d1
        bne.s   9f
        move.l  4(%a2),(%sp)
        bne.s   9f
8:      addq.l  #4,%sp                  | it took no error
        movem.l (%sp)+,%d0-%d1/%a0-%a2
        rts
9:      move.l  (%sp)+,(%sp)
        movem.l (%sp)+,%d0-%d1/%a0-%a2
        trap    #0
        rts

| ------------------------------------------------------------- the end of a call
| Return behind its test, cmpa.l GTOPP(a5),a7 : bcc: EQ: the newest block is that of the call, else
| that of one that has ended
recdrop:
        bne.s   3f
2:      move.l  %a0,-(%sp)
        bsr.s   ends
        movea.l (%sp)+,%a0
        rts
3:      move.l  %a1,-(%sp)
        lea     4(%sp),%a1
        bsr.w   mine
        movea.l (%sp)+,%a1
        beq.s   2b
        rts
| the same in front of the code that ends the call: 4(sp) = K.w
reccall:
        movem.l %a0-%a1,-(%sp)
        lea     14(%sp),%a1
        adda.w  12(%sp),%a1
        bsr.w   mine
        bne.s   1f
        bsr.s   ends
1:      movem.l (%sp)+,%a0-%a1
        rts
| what waits in the newest block runs, the one furthest in first, and it is free again; the main
| program's stays.  Changes all, when nothing waits a0 only
ends:
        movea.l GTOP(%a5),%a0
        suba.w  nstore(%pc),%a0
1:      tst.l   (%a0)+                  | the link behind the places is not 0
        beq.s   1b
        subq.l  #4,%a0
        cmpa.l  GTOP(%a5),%a0
        beq.w   give
        bsr.s   one
        bra.s   ends
| the place a0 of the newest block runs; a handler whose block does not hold it goes first
one:
        tst.b   HDL(%a5)
        bne.s   2f
1:      move.l  (%a0),%d0
        clr.l   (%a0)
        movea.l %d0,%a0
        jmp     (%a0)
2:      movea.l GTOP(%a5),%a1          | keeps the CCR
        bmi.s   4f
        move.l  BH(%a1),%d0
        beq.s   1b
        movea.l %d0,%a2
        movea.w -2(%a2),%a2
        adda.l  %a1,%a2
        cmpa.l  %a2,%a0
        bcs.s   1b
        clr.l   BH(%a1)
        bra.s   1b
4:      move.w  hend(%pc),%d0
3:      sub.w   hsize(%pc),%d0
        cmpi.w  #BH,%d0
        blt.s   1b
        tst.l   (%a1,%d0.w)
        beq.s   3b
        movea.l (%a1,%d0.w),%a2
        movea.w -2(%a2),%a2
        adda.l  %a1,%a2
        cmpa.l  %a2,%a0
        bcs.s   1b
        clr.l   (%a1,%d0.w)
        bra.s   3b

| with runtime error checking: (sp) the own return address, 4(sp) the Gosub's, 8(sp) the list
recpop:
        move.l  %a0,-(%sp)
        bsr.s   check
        move.l  (%a0),-4(%a4)
        move.l  4(%sp),(%a0)
        movea.l (%sp)+,%a0
        addq.l  #8,%sp
        rts
recret:
        move.l  %a0,-(%sp)
        bsr.s   check
        move.l  (%a0),-4(%a4)
        move.l  8(%sp),(%a0)
        move.l  4(%sp),-(%a0)
        movea.l (%sp),%a0
        addq.l  #8,%sp
        rts
check:
        lea     16(%sp),%a0
        cmpa.l  -4(%a4),%a0
        bne.s   2f
        subq.l  #4,%a0
        cmpa.l  GTOPP(%a5),%a0
        bcs.s   1f
        move.l  %a1,-(%sp)
        movea.l %a0,%a1
        bsr.w   mine
        movea.l (%sp)+,%a1
        bne.s   1f
        bsr.w   ends
1:      lea     16(%sp),%a0
        rts
2:      addq.l  #4,%sp
        movea.l (%sp)+,%a0
        move.l  #noret-entries,%d0
        trap    #0

| the end of a procedure, its own subroutines that still run: the blocks with P below a4
recproc:
        movem.l %d0/%a0-%a3,-(%sp)
        cmpa.l  GTOPP(%a5),%a4
        bls.s   3f
        tst.b   INTS(%a5)
        beq.s   1f
        unless_system %a0,1f
        bra.s   3f
1:      movea.l %sp,%a1
        bsr.w   stale
2:      cmpa.l  GTOPP(%a5),%a4
        bls.s   3f
        bsr.w   ends
        bra.s   2b
3:      movem.l (%sp)+,%d0/%a0-%a3
        rts

| ------------------------------------------------------------ errors and the end
| everything further in than the block a3 runs, a3 = 0: everything, the main program's too.
| Changes all but a3, a5
unwind:
        move.l  PTOP(%a5),%d0
        cmp.l   GTOPP(%a5),%d0
        bcs.s   frame
        movea.l GTOP(%a5),%a1
        cmpa.l  %a1,%a3
        beq.s   1f
        bsr.s   outer
        tst.l   (%a1)
        beq.s   mains
        move.l  %a3,-(%sp)
        bsr.w   ends
        movea.l (%sp)+,%a3
        bra.s   unwind
1:      rts
| the main program's block, at the end
mains:
        movea.l GTOP(%a5),%a1
        movea.l %a1,%a0
        suba.w  nmain(%pc),%a0
1:      cmpa.l  %a1,%a0
        bcc.s   2f
        tst.l   (%a0)+
        beq.s   1b
        subq.l  #4,%a0
        bsr.w   one
        bra.s   mains
2:      move.w  hend(%pc),%d0           | and its handlers
3:      subq.w  #4,%d0
        cmpi.w  #BH,%d0
        blt.s   4f
        clr.l   (%a1,%d0.w)
        bra.s   3b
4:      rts
| the newest block is one in a frame, d0 = its last place + 1.  The link lies behind the places, a4
| behind the link
frame:
        movea.l %d0,%a2
        subq.l  #1,%a2
        bsr.s   outer
2:      move.l  (%a2)+,%d0
        beq.s   2b
        btst    #0,%d0
        bne.s   4f
        clr.l   -4(%a2)
        move.l  %a3,-(%sp)
        movea.l %d0,%a0
        jsr     (%a0)
        movea.l (%sp)+,%a3
        bra.s   unwind
4:      move.l  %d0,PTOP(%a5)           | the link: the next one further out
        bra.s   unwind

| a4 of the newest block in a frame, without one the root's.  Changes d0, a0
outer:
        movea.l root(%pc),%a4
        move.l  PTOP(%a5),%d0
        addq.l  #1,%d0
        beq.s   2f
        subq.l  #2,%d0
        movea.l %d0,%a0
1:      move.l  (%a0)+,%d0
        btst    #0,%d0
        beq.s   1b
        movea.l %a0,%a4
        tst.b   CHK(%a5)
        beq.s   2f
        addq.l  #8,%a4
2:      rts

recall:
        tst.b   INTS(%a5)
        beq.s   1f
        unless_system %a0,1f
        rts
1:      movea.l %sp,%a1
        bsr.w   stale
        suba.l  %a3,%a3
        bra.w   unwind
recctrlc:
        bsr.s   recall
        move.l  ctrlc(%pc),-(%sp)
        rts

| a handler for an error with the stack pointer a0: a1 = its block, d1 = its place, NE; EQ: none.
| Changes a1, d1
handler:
        movea.l GTOP(%a5),%a1
1:      cmpa.l  BP(%a1),%a0
        bhi.s   3f
        tst.b   HDL(%a5)
        beq.s   4f
        bmi.s   5f
        tst.l   BH(%a1)
        beq.s   3f
        moveq   #BH,%d1
        add.l   %a1,%d1
4:      rts
5:      move.w  hend(%pc),%d1
2:      sub.w   hsize(%pc),%d1
        cmpi.w  #BH,%d1
        blt.s   3f
        tst.l   (%a1,%d1.w)
        beq.s   2b
        ext.l   %d1
        add.l   %a1,%d1
        rts
3:      move.l  (%a1),%d1
        movea.l %d1,%a1
        bne.s   1b
        rts
| does a Defer wait?  NE: yes.  Changes d1, a1
waits:
        move.l  PTOP(%a5),%d1
1:      addq.l  #1,%d1
        beq.s   3f
        subq.l  #2,%d1
        movea.l %d1,%a1
2:      move.l  (%a1)+,%d1
        beq.s   2b
        btst    #0,%d1
        bne.s   1b
        moveq   #1,%d1                  | NE: a routine
4:      rts
3:      movea.l GTOP(%a5),%a1
5:      move.w  nstore(%pc),%d1
        tst.l   (%a1)
        bne.s   6f
        move.w  nmain(%pc),%d1
6:      neg.w   %d1
        beq.s   8f
7:      tst.l   (%a1,%d1.w)
        bne.s   4b
        addq.w  #4,%d1
        bne.s   7b
8:      move.l  (%a1),%d1
        movea.l %d1,%a1
        bne.s   5b
        rts

| the hook of errtraplib, in supervisor mode: d1 = where the program goes on, 0: as without it
choose:
        movem.l %a0-%a1/%a5,-(%sp)
        movea.l proga5(%pc),%a5
        move    %usp,%a0
        bsr.w   handler
        beq.s   1f
        lea     taker(%pc),%a0
        move.l  %d1,(%a0)+
        move.l  %a1,(%a0)
        lea     start(%pc),%a0
        bra.s   2f
1:      btst    #0,debug(%pc)
        bne.s   3f
        bsr.s   waits
        beq.s   4f
        move.l  18(%sp),%d1
        subq.l  #2,%d1
        lea     again(%pc),%a0
        move.l  %d1,(%a0)
        lea     final(%pc),%a0
2:      move.l  %a0,%d1
4:      movem.l (%sp)+,%a0-%a1/%a5
        rts
3:      moveq   #0,%d1
        bra.s   4b

| memlib: d0 = 0: nobody needs the memory any more
live:
        movem.l %d1/%a0-%a1/%a5,-(%sp)
        movea.l proga5(%pc),%a5
        moveq   #0,%d0
        unless_system %a0,1f
        bra.s   3f
1:      lea     20(%sp),%a0
        bsr.w   handler
        bne.s   2f
        bsr.w   waits
        beq.s   3f
2:      moveq   #1,%d0
3:      movem.l (%sp)+,%d1/%a0-%a1/%a5
        rts

final:
        move.l  %d0,-(%sp)
        movea.l proga5(%pc),%a5
        bsr.w   recall
        move.l  (%sp)+,%d0
        move.l  again(%pc),-(%sp)
        rts
| a handler takes the error with the message d0
start:
        move.l  %d0,-(%sp)
        movea.l proga5(%pc),%a5
        movea.l %sp,%a1
        cmpa.l  GTOPP(%a5),%a1
        bls.s   1f
        bsr.w   stale
1:      movea.l takerb(%pc),%a3
        move.l  PTOP(%a5),%d0           | nothing further in: the usual case
        cmp.l   GTOPP(%a5),%d0
        bcs.s   4f
        cmpa.l  GTOP(%a5),%a3
        beq.s   5f
4:      bsr.w   unwind
5:
        movea.l taker(%pc),%a2
        movea.l (%a2),%a2
        movea.w -2(%a2),%a2
        adda.l  %a3,%a2                 | up to here: the blocks inside its own
        move.w  nstore(%pc),%d0
        tst.l   (%a3)
        bne.s   2f
        move.w  nmain(%pc),%d0
2:      movea.l %a3,%a0
        suba.w  %d0,%a0
        movea.l root(%pc),%a4
3:      cmpa.l  %a2,%a0
        bcc.s   took
        move.l  (%a0)+,%d0
        beq.s   3b
        clr.l   -4(%a0)
        movem.l %a0/%a2,-(%sp)
        movea.l %d0,%a0
        jsr     (%a0)
        movem.l (%sp)+,%a0/%a2
        bra.s   3b
took:
        move.l  (%sp)+,%d0
        lea     data(%pc),%a1
        movea.l taker-data(%a1),%a0
        movea.l 8(%a0),%sp
        move.l  %d0,4(%a0)
        move.l  %d0,last-data(%a1)
        move.l  root-data(%a1),%a4
        tst.b   CHK(%a5)
        beq.s   1f
        move.l  12(%a0),-4(%a4)
        move.l  16(%a0),-8(%a4)
1:      move.l  membase-data(%a1),%d1
        beq.s   3f
        movea.l %d1,%a1
        suba.l  %a0,%a0
        jsr     16(%a1)                 | release
        lea     data(%pc),%a1
        movea.l taker-data(%a1),%a0
3:      movea.l (%a0),%a0
        tst.l   sbaseat-data(%a1)
        beq.s   2f
        move.l  sbase-data(%a1),%a3
        move.l  sbaseat-data(%a1),%a1
        move.l  %a3,(%a1)
2:      jmp     (%a0)
| the same from an errtraplib that does not ask choose: what lies further in goes without running
direct:
        move.l  %d0,-(%sp)
        movea.l proga5(%pc),%a5
        suba.l  %a0,%a0
        bsr.w   handler
        lea     taker(%pc),%a2
        move.l  %d1,(%a2)
        moveq   #-1,%d0
        move.l  %d0,PTOP(%a5)
        movea.l %a1,%a3
        movea.l BP(%a1),%a1
        bsr.w   stale
        movea.l %d1,%a2
        movea.l (%a2),%a2
        movea.w -2(%a2),%a2
        adda.l  %a3,%a2
        move.w  nstore(%pc),%d0
        tst.l   (%a3)
        bne.s   2f
        move.w  nmain(%pc),%d0
2:      movea.l %a3,%a0
        suba.w  %d0,%a0
1:      cmpa.l  %a2,%a0
        bcc.w   took
        clr.l   (%a0)+
        bra.s   1b

| debuglib takes the stack back to a0 behind a line of direct mode that has failed: the blocks
| further in go without running; their frames are still there
reccut:
        movem.l %d0/%a0-%a1,-(%sp)
        movea.l %a0,%a1
        bsr.w   stale
1:      cmpa.l  PTOP(%a5),%a1
        bls.s   3f
        movea.l PTOP(%a5),%a0
        subq.l  #1,%a0
2:      move.l  (%a0)+,%d0
        btst    #0,%d0
        beq.s   2b
        move.l  %d0,PTOP(%a5)
        bra.s   1b
3:      movem.l (%sp)+,%d0/%a0-%a1
        rts
ende:
