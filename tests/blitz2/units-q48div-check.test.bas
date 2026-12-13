; units-q48div-check - the error check of the 48.16 divisions with
; runtime error checking (change compilerlib-routine-linking, task 4.2):
; a Quick divided by a 48.16 divisor 0 calls q48divq behind its error
; check q48divchk, a unit of the error check area that the program links
; only with runtime error checking (units-q48div-nocheck: without it).
; Correct: the division raises "Division by Zero" as before; the check
; behind it does not run.
!TestCase{quick}
  a.q=6.75 : z.q=0
  !ExpectError{"Division by Zero","trap"}
  c.q=a/(z+z)
  !Check{0,"after"}
!EndTestCase

!TestCase{word}
  a.q=6.75 : z.q=0
  !ExpectError{"Division by Zero","trap"}
  w.w=a/(z+z)
  !Check{0,"after"}
!EndTestCase
