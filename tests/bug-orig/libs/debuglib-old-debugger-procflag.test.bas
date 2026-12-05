; debuglib-old-debugger-procflag (#1266) - RUN from the editor with the
; CD's debugger module BLITZ2/DEFAULTDBUG on a 68000: debuglib's
; dosethandler takes d0 as the pointer to the debugger's procedure flag
; word and the table's entries 6 and 7 as handlers.  That module is the
; older debugger (bblibsrc/dhandler.bb2): six handlers, d0 not set
; ($0000FFFF, left by a string assignment).  The TRAP #4 at the start of
; the first Statement tests the word at $FFFF: an address error in
; supervisor mode on a 68000.  The driver runs from the editor
; (editor-run, tedstub's COMPILE/RUN) with runtime error checking on and
; calls a Statement once.
; Correct: a debugger that passes no procedure flag runs without a
; procedure handler; the Statement runs and the case goes on behind it.
DEFTYPE .l
Statement setcount{n}
  SHARED count
  count=n
End Statement

!TestCase{proc_call}
  count=0
  setcount{42}
  !CheckEq{count,42,"after"}
!EndTestCase
