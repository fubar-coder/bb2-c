; errscope-run - Compile & Run of a program with a SetErr (errscope.h, change
; seterr-scope): it has no pass of "make smallest code", so it is compiled
; twice; with an object buffer that is too small (objbuf=) both passes go to
; their end, and the passes with a buffer enlarged by 150% use the data of
; the first one.  The program is the data source child.bas.
; Correct: the same line of events from every pass behind the first, and
; the output of the program.
DEFTYPE .l

!TestCase{run}
  !CheckEq{0,0,"child.bas is run from the editor"}
!EndTestCase
