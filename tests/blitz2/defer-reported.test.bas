; defer-reported (OpenSpec change scope-cleanup, #1477) - an error without a
; handler in a program with runtime error checking and without the debugger:
; all open Defers run, the newest first, then the error is reported as in a
; program without a Defer, with its message, once.  After "Out of Memory!"
; the program's strings are still there for them.
; Correct: the check of dq_last, which the first Defer of a case calls, so
; that it runs last; the announced requester and no other.
; An error in a Defer is the one reported, of several the last one; the
; others run, those of its block too.
DEFTYPE .l
.dq_boom
  Dc.b "Boom",0
  Even
.dq_second
  Dc.b "Second",0
  Even
Macro raise
  MOVE.l #dq_`1,d0:TRAP #0
End Macro
Statement dq_run{a$}
  Shared t$
  t$=t$+a$
  NPrint "way ",t$
End Statement
Statement dq_fail{a$}
  Shared t$
  t$=t$+a$
  NPrint "way ",t$
  !raise{second}
  t$=t$+"wrong"
End Statement
Statement dq_first{a$}                ; fails with another message
  Shared t$
  t$=t$+a$
  !raise{boom}
  t$=t$+"wrong"
End Statement
Statement dq_last{want$}
  Shared t$
  !CheckStrEq{t$,want$,"order"}
End Statement
Statement dq_inner{n.l}
  l$="in"+Str$(n)
  Defer dq_run{l$}
  For i=1 To 3
    Select i
      Case 2
        Defer dq_run{"s"}
        !raise{boom}
    End Select
  Next
End Statement
Function$ dq_outer{n.l}
  l$="out"+Str$(n)
  Defer dq_run{l$}
  Gosub qo_sub
  Function Return "never"
.qo_sub
  dq_inner{n+1}
  Return
End Function
Statement dq_memory{}
  MOVE.l #$7ffffff0,d0
  TokeJsr $c000
  NPrint "went on"
End Statement
Statement dq_global{}
  Shared g$,t$
  t$=t$+g$
  g$=g$+" kept"
  t$=t$+"-"+g$
End Statement

!TestCase{main_program}
  Dim a(5)
  t$=""
  Defer dq_last{"21"}
  Defer dq_run{"1"}
  Defer dq_run{"2"}
  !ExpectError{"Array Subscript out of Range","reported"}
  a(9)=1
!EndTestCase

!TestCase{exception}                  ; of the CPU, which runerrlib makes an error
  t$=""
  Defer dq_last{"1"}
  Defer dq_run{"1"}
  !ExpectError{"GURU! - Division by Zero","reported"}
  MOVEQ #0,d1
  DIVU d1,d0
!EndTestCase

!TestCase{procedures}
  t$=""
  Defer dq_last{"sin3out2M"}
  Gosub qp_sub
.qp_sub
  Defer dq_run{"M"}
  !ExpectError{"Boom","reported"}
  v$="part"+Str$(7)+dq_outer{2}
!EndTestCase

!TestCase{in_a_defer}
  t$=""
  Defer dq_last{"32"}
  Defer dq_fail{"2"}
  Defer dq_run{"3"}
  !ExpectError{"Second","reported"}
  !raise{boom}
!EndTestCase

!TestCase{at_end}                     ; a Defer that fails at End
  t$=""
  Defer dq_last{"32"}
  Defer dq_fail{"2"}
  Defer dq_run{"3"}
  !ExpectError{"Second","reported"}
  End
!EndTestCase

!TestCase{outer_blocks}               ; the block of the failed one and those around it
  t$=""
  Defer dq_last{"3F21"}
  Defer dq_run{"1"}
  If 1
    Defer dq_run{"2"}
    Defer dq_fail{"F"}
    Defer dq_run{"3"}
    !ExpectError{"Second","reported"}
    End
  EndIf
!EndTestCase

!TestCase{last_error}                 ; C and B fail at the end of a block: that of B
  t$=""
  Defer dq_last{"CBA"}
  If 1
    Defer dq_run{"A"}
    Defer dq_fail{"B"}
    Defer dq_first{"C"}
    !ExpectError{"Second","reported"}
  EndIf
!EndTestCase

!TestCase{out_of_memory}
  t$="":g$="global"+Str$(1)
  Defer dq_last{"global1-global1 kept"}
  Defer dq_global{}
  !ExpectError{"Out of Memory!","reported"}
  dq_memory{}
!EndTestCase

!TestCase{passed_on}                  ; the End SetErr of the only handler
  t$=""
  Defer dq_last{"h21"}
  Defer dq_run{"1"}
  If 1
    Defer dq_run{"2"}
    SetErr
      t$=t$+"h"
      !ExpectError{"Boom","reported"}
    End SetErr
    !raise{boom}
  EndIf
!EndTestCase
