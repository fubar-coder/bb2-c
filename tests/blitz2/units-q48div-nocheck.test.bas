; units-q48div-nocheck - the 48.16 divisions by 0 without runtime error
; checking (change compilerlib-routine-linking, task 4.2): the program
; links the unit of the divisions and no error check unit of compilerlib
; (units-q48div-check: with runtime error checking).
; Correct: a divisor 0 gives the largest value of the wanted type with the
; dividend's sign: a Quick +-$7FFFFFFF as 16.16 bits, a Word +-32767.
!TestCase{quick}
  a.q=6.75 : z.q=0
  c.q=a/(z+z)
  !CheckEq{Peek.l(&c),$7FFFFFFF,"positive"}
  a=-6.75
  c=a/(z+z)
  !CheckEq{Peek.l(&c),-$7FFFFFFF,"negative"}
!EndTestCase

!TestCase{word}
  a.q=6.75 : z.q=0
  w.w=a/(z+z)
  !CheckEq{w,32767,"positive"}
!EndTestCase
