; defer-end-handler (OpenSpec change scope-cleanup, #1477) - errors and End
; together.  A Defer that fails at End: a handler still registered takes the
; error and the program goes on in it; the Defers of its block and those
; further out wait for the next end.  An End in a statement that an
; error runs: the handler does not start.  An error first drops what the exits
; that run had still to do, and only then the Defers that are left run.
; (End without an error: defer-end.)
; Correct: the check of dx_last, which the first Defer of each case calls, so
; that it runs last; drops_first: the line "way pQ".
DEFTYPE .l
.dx_boom
  Dc.b "Boom",0
  Even
Statement dx_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dx_last{want$}
  Shared t$
  !CheckStrEq{t$,want$,"order"}
End Statement
Statement dx_fail{a$}
  Shared t$
  t$=t$+a$
  MOVE.l #dx_boom,d0:TRAP #0
  t$=t$+"wrong"
End Statement
Statement dx_ends{a$}
  Shared t$
  t$=t$+a$
  End
End Statement
Statement dx_q{}
  Shared t$
  t$=t$+"Q"
  NPrint "way ",t$
  End
End Statement
Statement dx_p{}
  Shared t$
  t$=t$+"p"
  Defer dx_q{}
  MOVE.l #dx_boom,d0:TRAP #0
  t$=t$+"wrong"
End Statement
Statement dx_down{n.l}
  Defer dx_run{Str$(n)}
  If n=3 Then End
  dx_down{n+1}
End Statement

!TestCase{at_end}                     ; the spec's scenario
  t$=""
  Defer dx_last{"Ch.A"}
  Defer dx_run{"A"}
  SetErr
    t$=t$+"h"
    Goto ae_on
  End SetErr
  If 1
    Defer dx_run{"B"}
    Defer dx_fail{"C"}
    End
  EndIf
.ae_on
  t$=t$+"."
  End
!EndTestCase

!TestCase{in_a_procedure}             ; the calls the End leaves are gone
  t$="":MOVE.l a7,d0:PutReg d0,s
  Defer dx_last{"321Ch.A"}
  Defer dx_run{"A"}
  SetErr
    t$=t$+"h"
    Goto ip_on
  End SetErr
  If 1
    Defer dx_run{"wrong"}
    Defer dx_fail{"C"}
    dx_down{1}
  EndIf
.ip_on
  MOVE.l a7,d0:PutReg d0,v
  If v<>s Then t$=t$+"stack"
  t$=t$+"."
  End
!EndTestCase

!TestCase{handler_ends}               ; the handler leaves with End
  t$=""
  Defer dx_last{"Bh2A"}
  Defer dx_run{"A"}
  SetErr
    Defer dx_run{"2"}
    t$=t$+"h"
    End
  End SetErr
  If 1
    Defer dx_run{"wrong"}
    Defer dx_fail{"B"}
  EndIf
!EndTestCase

!TestCase{end_while_unwinding}        ; the handler does not start
  t$=""
  Defer dx_last{"CEBA"}
  Defer dx_run{"A"}
  SetErr
    t$=t$+"wrong"
  End SetErr
  If 1
    Defer dx_run{"B"}
    Defer dx_ends{"E"}
    Defer dx_run{"C"}
    MOVE.l #dx_boom,d0:TRAP #0
  EndIf
!EndTestCase

!TestCase{drops_first}                ; without a handler: dx_last is dropped too
  t$=""
  Defer dx_last{"wrong"}
  Defer dx_p{}
  End
!EndTestCase

!TestCase{drops_to_the_handler}       ; the same with a handler: Q runs, its End runs A
  t$=""
  Defer dx_last{"pQA"}
  Defer dx_run{"A"}
  SetErr
    t$=t$+"wrong"
  End SetErr
  If 1
    Defer dx_run{"wrong"}
    Defer dx_p{}
    End
  EndIf
!EndTestCase
