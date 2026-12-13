; units-q48mul - compilerlib's unit of q48mulf and q48mul ($D611, $D605;
; change compilerlib-routine-linking, task 4.1): a 48.16 product of a
; 48.16 value and a Quick (q*p*q) calls q48mulf, which runs q48mul's code
; (bsr.s): the program links only their unit.
; Correct: 1.5*2.25*1.5 = 5.0625 (exact), -1.5*2.25*-1.5 = 5.0625,
; -1.5*2.25*2.25 = -7.59375.
!TestCase{product}
  a.q=1.5 : b.q=2.25
  c.q=a*b*a
  !CheckQEq{c,5.0625,"exact"}
  a=-1.5
  c=a*b*a
  !CheckQEq{c,5.0625,"signs"}
  c=a*b*b
  !CheckQEq{c,-7.59375,"negative"}
!EndTestCase
