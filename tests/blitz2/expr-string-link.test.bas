; expr-string-link - which programs contain the string library's routines of
; the work area (change string-direct-paths): direct.bas has only
; assignments of one string read without a call and of two of them joined,
; three.bas the same with a third part in its last line, which needs the
; work area.  newvar.bas contains the library although its first
; concatenation does not call it, and calls it later.
; Correct: direct is smaller by more than the code of that line, by the
; library with the two routines (workstart and copstring).  newvar runs and
; prints its two lines (the library's code is relocated).
!TestCase{work_area}
  d.l=0 : w.l=0
  !Require{ReadFile(0,"@TESTDIR@/direct"),"direct_open"}
  d=Lof(0) : CloseFile 0
  !Require{ReadFile(0,"@TESTDIR@/three"),"three_open"}
  w=Lof(0) : CloseFile 0
  NPrint "direct ",d," three ",w
  !Check{w-d>300,"library_not_linked"}
!EndTestCase

!TestCase{relocated}
  *r.TLRun=!RunProgram{"@TESTDIR@/newvar","newvar"}
  !CheckEq{*r\rc,0,"rc"}
  !CheckStrEq{*r\printed,"text"+Chr$(10)+"yxax"+Chr$(10),"printed"}
!EndTestCase
