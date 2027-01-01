; defer-editor (OpenSpec change scope-cleanup, #1477) - a run from the editor
; without the debugger's module blitz2:defaultdbug.  debuglib ends the program
; at an error without a handler, without a message and without running the
; open Defers (a limit).  At End and after Ctrl-C they run.
; Correct: the checks; that of de_ran runs in the Defer.
DEFTYPE .l
Statement de_ran{}
  !Check{-1,"ran"}
End Statement

!TestCase{no_module}
  Defer de_ran{}
  !Check{-1,"reached"}
  MOVEQ #1,d0:TRAP #0
!EndTestCase

!TestCase{ctrl_c}
  Defer de_ran{}
  SetSignal_ $1000,$1000
  NPrint "signalled"
!EndTestCase

!TestCase{at_end}
  Defer de_ran{}
  End
!EndTestCase
