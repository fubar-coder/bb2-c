; units-q48mull - compilerlib's unit of q48mull ($D610; change
; compilerlib-routine-linking, task 4.1): a Long times a Quick under a
; wanted Quick, the exact product; the program links only its unit.
; Correct: 3*1.5 = 4.5, -3*2.25 = -6.75.
!TestCase{product}
  l.l=3 : a.q=1.5
  c.q=l*a
  !CheckQEq{c,4.5,"product"}
  l=-3 : a=2.25
  c=l*a
  !CheckQEq{c,-6.75,"negative"}
!EndTestCase
