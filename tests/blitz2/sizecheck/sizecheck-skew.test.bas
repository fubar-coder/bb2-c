; sizecheck-skew - the broken input of the size check of "make smallest
; code" (BLITZ2_SIZECHECK, change acidlibs-on-demand, design D15): the
; jobline sizeskew=2 makes tedstub-c give the second pass of CREATE
; EXECUTABLE 2 bytes more object buffer than the first pass measured, so
; the second pass ends with another code size than was measured and the
; job's result is "failed sizecheck: ...".  The test registered for it
; passes when this case fails so (tests/blitz2/CMakeLists.txt).
; Correct: the case fails with the size check's result.
DEFTYPE .l

!TestCase{skew}
  a$="Blitz"
  !CheckStrEq{UCase$(a$),"BLITZ","ucase"}
  !CheckEq{Abs(-7),7,"abs"}
!EndTestCase
