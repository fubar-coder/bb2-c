; expr-string-link - which programs contain the string library's routines of
; the work area (change string-direct-paths): direct.bas has only
; assignments of one string read without a call, three.bas the same with
; three strings joined in its last line, which needs the work area.
; Correct: direct is smaller by more than the code of that line, by the
; library with the two routines (workstart and copstring).
!TestCase{work_area}
  d.l=0 : w.l=0
  !Require{ReadFile(0,"@TESTDIR@/direct"),"direct_open"}
  d=Lof(0) : CloseFile 0
  !Require{ReadFile(0,"@TESTDIR@/three"),"three_open"}
  w=Lof(0) : CloseFile 0
  NPrint "direct ",d," three ",w
  !Check{w-d>300,"library_not_linked"}
!EndTestCase
