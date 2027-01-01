; defer-cdlibs (OpenSpec change scope-cleanup, #1477) - Defer with the
; original libraries: the ends of passes, blocks and calls run the
; statements.  An error that a handler takes drops those of the blocks and
; calls it leaves without running them (a limit); those of the block of the
; handler and further out wait, and the program goes on as without a Defer.
; (At End: defer-end, the end of the source: defer-source-end.)
; Correct: the checks.
DEFTYPE .l
.dz_boom
  Dc.b "Boom",0
  Even
Statement dz_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dz_fail{a$}
  Shared t$
  t$=t$+a$
  MOVE.l #dz_boom,d0:TRAP #0
  t$=t$+"wrong"
End Statement
Statement dz_deep{n.l}
  l$="l"+Str$(n)
  Defer dz_run{l$}
  If n=12
    Defer dz_run{"b"}
    MOVE.l #dz_boom,d0:TRAP #0
  EndIf
  dz_deep{n+1}
End Statement
Statement dz_plain{}
  Shared t$
  Defer dz_run{"p"}
  t$=t$+"."
End Statement

!TestCase{passes_and_calls}
  t$=""
  For i=1 To 2
    Defer dz_run{Str$(i)}
    Gosub pc_sub
  Next
  !CheckStrEq{t$,".S1.S2","order"}
  Goto pc_on
.pc_sub
  Defer dz_run{"S"}
  t$=t$+"."
  Return
.pc_on
!EndTestCase

!TestCase{error_to_handler}
  t$="":MOVE.l a7,d0:PutReg d0,s:PutReg a4,f
  For i=1 To 3
    Defer dz_run{"M"}
    SetErr
      t$=t$+"h"
      Goto eh_on
    End SetErr
    dz_deep{1}
    t$=t$+"wrong"
.eh_on
    t$=t$+"."
  Next
  MOVE.l a7,d0:PutReg d0,v:PutReg a4,g
  !CheckStrEq{t$,"h.Mh.Mh.M","order"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{g-f,0,"a4"}
!EndTestCase

!TestCase{error_in_a_defer}           ; the calls behind it have their own Defers
  t$=""
  For i=1 To 2
    Gosub ed_sub
    t$=t$+"/"
  Next
  !CheckStrEq{t$,"CBh/CBh/","order"}
  Goto ed_on
.ed_sub
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  If 1
    Defer dz_run{"A"}
    Defer dz_fail{"B"}
    Defer dz_run{"C"}
    Return
  EndIf
.ed_on
!EndTestCase

!TestCase{procedures_behind_it}        ; the chain of the procedures is that of the handler
  t$=""
  For i=1 To 2
    SetErr
      t$=t$+"h"
      Goto pb_on
    End SetErr
    dz_deep{12}
    t$=t$+"wrong"
.pb_on
    ClrErr
    dz_plain{}
    t$=t$+"/"
  Next
  !CheckStrEq{t$,"h.p/h.p/","order"}
!EndTestCase
