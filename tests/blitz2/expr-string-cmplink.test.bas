; expr-string-cmplink - which programs contain the string library's routines
; of the work area (change string-direct-paths): direct.bas has only
; comparisons of strings read without a call, evaluated.bas the same and
; one with a joined string, which needs the work area.
; Correct: direct is smaller by more than the code of that comparison, by
; the library with the two routines (workstart and copstring) and strcomp.
!TestCase{work_area}
  d.l=0 : w.l=0
  !Require{ReadFile(0,"@TESTDIR@/direct"),"direct_open"}
  d=Lof(0) : CloseFile 0
  !Require{ReadFile(0,"@TESTDIR@/evaluated"),"evaluated_open"}
  w=Lof(0) : CloseFile 0
  NPrint "direct ",d," evaluated ",w
  !Check{w-d>150,"library_not_linked"}
!EndTestCase
