; runerrs-setint (#1438) - SetInt routines and RunErrsOff, RunErrsOn: the
; traps of checked statements come in supervisor mode there, so a routine is
; prepared for them on either side of the directives.
DEFTYPE .l

Statement si_count{}
  Shared ticks
  ticks+1
End Statement

!TestCase{ends_unchecked}
  ticks=0
  SetInt 5
    ticks+1
    RunErrsOff
  End SetInt
  RunErrsOn
  VWait 10
  ClrInt 5
  !Check{ticks>0,"ran"}
!EndTestCase

!TestCase{ends_checked}
  ticks=0
  RunErrsOff
  SetInt 5
    RunErrsOn
    ticks+1
  End SetInt
  VWait 10
  ClrInt 5
  !Check{ticks>0,"ran"}
!EndTestCase

!TestCase{calls_checked}           ; an unchecked routine, a checked Statement
  ticks=0
  RunErrsOff
  SetInt 5
    si_count{}
  End SetInt
  RunErrsOn
  VWait 10
  ClrInt 5
  !Check{ticks>0,"ran"}
!EndTestCase
