; units-f2l - compilerlib's unit of f2l ($D613; change
; compilerlib-routine-linking, task 4.1): a Float to a Long, towards zero;
; the program links only its unit.
; Correct: 2.5 gives 2, -2.5 gives -2, 100000.75 gives 100000.
!TestCase{convert}
  f.f=2.5
  r.l=f
  !CheckEq{r,2,"positive"}
  f=-2.5
  r=f
  !CheckEq{r,-2,"negative"}
  f=100000.75
  r=f
  !CheckEq{r,100000,"wide"}
!EndTestCase
