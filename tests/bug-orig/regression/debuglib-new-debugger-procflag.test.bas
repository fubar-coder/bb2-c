; debuglib-new-debugger-procflag - a port regression test of the fix of
; #1266: RUN from the editor on a 68000 with the CD's newer debugger
; module EXTRAS/NEWDEBGGER/DEFAULTDBUG, which passes debuglib's
; dosethandler the address of its procedure flag (d0) and eight handlers.
; Since #1266 debuglib takes the flag and the handlers 6 and 7 only when
; they are non zero, even and in memory; this module's must pass (the
; cases "sethandler flag" of systest_system read what the library took).
; The driver runs from the editor (editor-run, tedstub's COMPILE/RUN) with
; runtime error checking on and calls a Statement and a Function.
; Expected: both run, the case goes on behind them.
DEFTYPE .l
Statement setcount{n}
  SHARED count
  count=n
End Statement

Function.l twice{n}
  Function Return n*2
End Function

!TestCase{proc_call}
  count=0
  setcount{21}
  !CheckEq{twice{count},42,"after"}
!EndTestCase
