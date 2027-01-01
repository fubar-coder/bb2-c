; defer-ctrlc (OpenSpec change scope-cleanup, #1477) - Ctrl-C at a Print
; ends the program: the open Defers run first, with the variables of their
; calls and before the libraries end, and the return code is 20.  Ctrl-C in a
; deferred statement ends it, and the older ones run.  A handler does not
; start, but takes an error of a Defer then.
; Correct: the check of dc_last, which the first Defer of a case calls, so
; that it runs last; "***Break" and the return code 20.
DEFTYPE .l
.dc_boom
  Dc.b "Boom",0
  Even
Macro raise
  MOVE.l #dc_`1,d0:TRAP #0
End Macro
Macro break                           ; Ctrl-C to this program, and a Print
  SetSignal_ $1000,$1000
  NPrint "signalled"
  t$=t$+"wrong"
End Macro
Statement dc_run{a$}
  Shared t$
  t$=t$+a$
  NPrint "way ",t$
End Statement
Statement dc_last{want$}
  Shared t$
  !CheckStrEq{t$,want$,"order"}
End Statement
Statement dc_break{a$}
  Shared t$
  t$=t$+a$
  Defer dc_run{"i"}
  !break
End Statement
Statement dc_fail{a$}
  Shared t$
  t$=t$+a$
  !raise{boom}
  t$=t$+"wrong"
End Statement
Statement dc_file{}
  Shared t$
  t$=t$+Str$(Lof(0))
End Statement
Statement dc_inner{n.l}
  Shared t$
  l$="in"+Str$(n)
  Defer dc_run{l$}
  For i=1 To 2
    Select i
      Case 2
        Gosub ci_sub
    End Select
  Next
  Statement Return
.ci_sub
  Defer dc_run{"g"}
  !break
  Return
End Statement
Function$ dc_outer{n.l}
  Defer dc_run{"out"+Str$(n)}
  dc_inner{n+1}
  Function Return "never"
End Function

!TestCase{main_program}
  t$=""
  Defer dc_last{"21"}
  Defer dc_run{"1"}
  Defer dc_run{"2"}
  !break
!EndTestCase

!TestCase{procedures}
  t$=""
  Defer dc_last{"gin4out34"}
  If WriteFile(0,"RAM:defer-ctrlc")
    FileOutput 0
    NPrint "abc"
    DefaultOutput
  EndIf
  Defer dc_file{}
  v$="part"+Str$(7)+dc_outer{3}
  t$=t$+"wrong"
!EndTestCase

!TestCase{in_a_defer}                 ; at the end of a block
  t$=""
  Defer dc_last{"32i1"}
  Repeat
    Defer dc_run{"1"}
    Defer dc_break{"2"}
    Defer dc_run{"3"}
  Until -1
  t$=t$+"wrong"
!EndTestCase

!TestCase{twice}                      ; again while the Defers of the first run
  t$=""
  Defer dc_last{"32i1"}
  Defer dc_run{"1"}
  Defer dc_break{"2"}
  Defer dc_run{"3"}
  !break
!EndTestCase

!TestCase{after_an_error}             ; while the Defers of an error run: no requester
  t$=""
  Defer dc_last{"2i1"}
  Defer dc_run{"1"}
  Defer dc_break{"2"}
  !raise{boom}
!EndTestCase

!TestCase{with_a_handler}             ; it does not start
  t$=""
  Defer dc_last{"21"}
  Defer dc_run{"1"}
  SetErr
    t$=t$+"wrong"
  End SetErr
  If 1
    Defer dc_run{"2"}
    !break
  EndIf
!EndTestCase

!TestCase{in_a_handler}
  t$=""
  Defer dc_last{"3h21"}
  Defer dc_run{"1"}
  SetErr
    t$=t$+"h"
    Defer dc_run{"2"}
    !break
  End SetErr
  If 1
    Defer dc_run{"3"}
    !raise{boom}
  EndIf
!EndTestCase

!TestCase{error_in_a_defer}           ; no handler: the requester, no code 20
  t$=""
  Defer dc_last{"wrong"}
  Defer dc_fail{"1"}
  SetSignal_ $1000,$1000
  !ExpectError{"Boom","reported"}
  NPrint "signalled"
!EndTestCase

!TestCase{error_and_handler}          ; the program goes on in the handler
  t$=""
  Defer dc_last{"1hA"}
  Defer dc_run{"A"}
  SetErr
    t$=t$+"h"
    End
  End SetErr
  If 1
    Defer dc_run{"wrong"}
    Defer dc_fail{"1"}
    !break
  EndIf
!EndTestCase
