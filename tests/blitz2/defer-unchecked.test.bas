; defer-unchecked (OpenSpec change scope-cleanup, #1477) - an error without a
; handler in a program without runtime error checking: the open Defers run,
; then exec gets the TRAP #0, as in the same program without a Defer.
; Correct: the check of dn_last, which the first Defer calls, so that it runs
; last, and the exception 32 in both cases.
DEFTYPE .l
.dn_boom
  Dc.b "Boom",0
  Even
Statement dn_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dn_last{want$}
  Shared t$
  !CheckStrEq{t$,want$,"order"}
End Statement
Statement dn_raise{}
  Defer dn_run{"2"}
  MOVE.l #dn_boom,d0:TRAP #0
End Statement

!TestCase{defers}
  t$=""
  Defer dn_last{"21"}
  Defer dn_run{"1"}
  dn_raise{}
!EndTestCase

!TestCase{no_defer}
  MOVE.l #dn_boom,d0:TRAP #0
!EndTestCase
