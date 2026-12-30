; memlib-headers-interrupt (#1474) - memlib's buckets of list headers when an
; interrupt comes in the middle of newmem, freelast, globalloc or globfree,
; and its routine calls a procedure with a local list, as one of a SetInt may.
; The list of that procedure takes the next header of the bucket, or the first
; of the next one, and gives it back.
; The interrupt does not come by chance: the CPU traces the section, and the
; program's trap handler (tc_TrapCode) calls the routine behind the k-th
; instruction outside the ROM.  Every case repeats its section for k = 1, 2 ...
; until there is no such instruction, at four depths: the innermost list is
; the last of the first bucket at one, the first of the second at the next.
; global_alloc: AllocMem; global_free: FreeMem; enter_and_leave: a whole call;
; leave: the end alone, with a third bucket as the spare above the second.
; Correct: as much memory is free after each section as before it, and the
; long behind the first bucket keeps its value (the bucket has 68 bytes, exec
; gives 72).  covered and interrupts: every place was reached.
DEFTYPE .l
Statement mh_tick{n}                  ; has a list, allocates nothing
  SHARED ic
  If n<0 Then u$="x"
  ic+1
End Statement
; TRAP #1 starts the trace, TRAP #2 ends it
Statement mh_calls{n,e,s$}
  u$=s$+"x"
  If n>0
    mh_calls{n-1,e,u$}
    If e=4 AND n=1 Then TRAP #2
  Else
    If e=1 Then TRAP #1:p=AllocMem(100,1):TRAP #2:FreeMem p,100
    If e=2 Then p=AllocMem(100,1):TRAP #1:FreeMem p,100:TRAP #2
    If e=3 Then TRAP #1:mh_calls{0,0,s$}:TRAP #2
    If e=4 Then mh_calls{9,0,s$}:TRAP #1
  EndIf
End Statement
.mh_old                               ; the task's trap handler
  Dc.l 0
.mh_k                                 ; interrupt behind this instruction
  Dc.l 0
.mh_n                                 ; instructions of the section
  Dc.l 0
.mh_a5                                ; the program's, as SetInt gives it
  Dc.l 0

!TestCase{global_alloc}
  Goto mh_go
.mh_newmem                            ; for the address of memlib's code
  TokeJsr $c004
.mh_trap                              ; the trap number on top of the frame
  CMPI.l #33,(a7)
  BEQ mh_on
  CMPI.l #34,(a7)
  BEQ mh_off
  CMPI.l #9,(a7)
  BEQ mh_step
  MOVE.l mh_old,-(a7)
  RTS
.mh_on
  ADDQ.l #4,a7
  CLR.l mh_n
  ORI.w #$8000,(a7)
  RTE
.mh_off
  ADDQ.l #4,a7
  RTE
.mh_step
  ADDQ.l #4,a7
  MOVE.l a0,-(a7)
  MOVEA.l 6(a7),a0
  CMPI.w #$4e42,(a0)                  ; TRAP #2 must not be traced: exec
  MOVEA.l (a7)+,a0                    ; stops at a trace in supervisor mode
  BNE mh_step2
  ANDI.w #$7fff,(a7)
  RTE
.mh_step2
  CMPI.w #$e0,2(a7)                   ; not in the ROM
  BCS mh_count
  CMPI.w #$100,2(a7)
  BCS mh_done
.mh_count
  ADDQ.l #1,mh_n
  MOVEM.l d0-d7/a0-a6,-(a7)
  MOVE.l mh_n,d0
  CMP.l mh_k,d0
  BNE mh_none
  MOVEA.l mh_a5,a5
  JSR mh_int
.mh_none
  MOVEM.l (a7)+,d0-d7/a0-a6
.mh_done
  RTE
.mh_int
  mh_tick{1}
  RTS
.mh_run                               ; every place of the section e
  tc=Peek.l(Peek.l(4)+276)
  Poke.l ?mh_old,Peek.l(tc+50)
  f=Peek.l(?mh_newmem+2)              ; MOVE.l firstdata(pc),a1
  opc=Peek.w(f)&$ffff
  f=Peek.l(f+2+Peek.w(f+2))+64        ; behind the bucket of the global list
  g$="global"
  MOVE.l a5,mh_a5
  Poke.l ?mh_k,0
  mh_calls{12,0,g$}
  pos=0:los=0:ovr=0:ic=0
  For dep=5 To 8
    k=0
    Repeat
      k+1
      Poke.l ?mh_k,k
      a=AvailMem_(0)
      Poke.l f,$a5a51234
      o=Peek.l(f+4)
      Poke.l tc+50,?mh_trap
      mh_calls{dep,e,g$}
      Poke.l tc+50,Peek.l(?mh_old)
      If Peek.l(f)<>$a5a51234 Then ovr+1:Poke.l f+4,o
      If AvailMem_(0)<>a Then los+1
    Until Peek.l(?mh_n)<k
    pos+k-1
  Next
  Return
.mh_go
  e=1
  Gosub mh_run
  !CheckEq{opc,$227a,"firstdata_found"}
  !Check{200<pos,"covered"}
  !CheckEq{ic,pos,"interrupts"}
  !CheckEq{los,0,"memory"}
  !CheckEq{ovr,0,"behind_the_bucket"}
!EndTestCase

!TestCase{global_free}
  e=2
  Gosub mh_run
  !CheckEq{opc,$227a,"firstdata_found"}
  !Check{200<pos,"covered"}
  !CheckEq{ic,pos,"interrupts"}
  !CheckEq{los,0,"memory"}
  !CheckEq{ovr,0,"behind_the_bucket"}
!EndTestCase

!TestCase{enter_and_leave}
  e=3
  Gosub mh_run
  !CheckEq{opc,$227a,"firstdata_found"}
  !Check{200<pos,"covered"}
  !CheckEq{ic,pos,"interrupts"}
  !CheckEq{los,0,"memory"}
  !CheckEq{ovr,0,"behind_the_bucket"}
!EndTestCase

!TestCase{leave}
  e=4
  Gosub mh_run
  !CheckEq{opc,$227a,"firstdata_found"}
  !Check{200<pos,"covered"}
  !CheckEq{ic,pos,"interrupts"}
  !CheckEq{los,0,"memory"}
  !CheckEq{ovr,0,"behind_the_bucket"}
!EndTestCase
