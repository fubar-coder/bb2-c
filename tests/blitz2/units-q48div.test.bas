; units-q48div - compilerlib's unit of the 48.16 divisions and q48mod
; ($D606-$D60A, with their shared helpers; change
; compilerlib-routine-linking, task 4.1): a 48.16 division under a wanted
; Long, Quick, Word and Byte (q48div, q48divq, q48divw, q48divb) and the
; Mod of a 48.16 dividend (q48mod): the program links only their unit.
; Correct: 6.75/1.5 = 4.5 (Long, Word, Byte: 4), -6.75/1.5 = -4.5,
; (6.75+1.5) Mod 1.5 = 0.75.
!TestCase{division}
  a.q=6.75 : b.q=1.5
  r.l=a/b
  !CheckEq{r,4,"long"}
  c.q=a/b
  !CheckQEq{c,4.5,"quick"}
  w.w=a/b
  !CheckEq{w,4,"word"}
  y.b=a/b
  !CheckEq{y,4,"byte"}
  a=-6.75
  c=a/b
  !CheckQEq{c,-4.5,"negative"}
!EndTestCase

!TestCase{modulo}
  a.q=6.75 : b.q=1.5
  c.q=(a+b) Mod b
  !CheckQEq{c,0.75,"mod"}
!EndTestCase
