; defer-source-end (OpenSpec change scope-cleanup, #1477) - the end of the
; source runs the open Defers, with runtime error checking in front of the
; error "End of Program".  A handler still registered takes an error of a
; Defer there.  (End: defer-end, defer-end-handler; with the debugger:
; debugger_defer.)
; Correct: the lines the children print, their return code, and with runtime
; error checking the requester of ends.bas.
DEFTYPE .l

!TestCase{runs_them}
  *r.TLRun=!RunProgram{"@TESTDIR@/ends","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{Left$(a$,8),"F1F2.21"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{handler}
  *r.TLRun=!RunProgram{"@TESTDIR@/takes","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"DCBh.A"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase
